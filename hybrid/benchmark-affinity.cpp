#include "moe-source-pool.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <dirent.h>
#include <dlfcn.h>
#include <iterator>
#include <pthread.h>
#include <sched.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <utility>
#include <vector>

static void require(bool ok, const char * message) {
    if (!ok) { std::fprintf(stderr, "source-affinity-failed: %s\n", message); std::abort(); }
}
static std::vector<int> tasks() {
    DIR * dir = opendir("/proc/self/task"); require(dir, "task inventory");
    std::vector<int> result;
    while (auto * entry = readdir(dir)) {
        char * end = nullptr; const long tid = std::strtol(entry->d_name, &end, 10);
        if (end && !*end && tid > 0) result.push_back(int(tid));
    }
    closedir(dir); std::sort(result.begin(), result.end()); return result;
}
static std::vector<int> cores() {
    cpu_set_t allowed; CPU_ZERO(&allowed); require(sched_getaffinity(0, sizeof allowed, &allowed) == 0, "affinity inventory");
    std::vector<int> result; std::vector<std::pair<int, int>> seen;
    for (int cpu = 0; cpu < CPU_SETSIZE; ++cpu) {
        if (!CPU_ISSET(cpu, &allowed)) continue;
        int pair[2]; const char * fields[] = {"physical_package_id", "core_id"};
        for (int i = 0; i < 2; ++i) {
            char path[128]; std::snprintf(path, sizeof path, "/sys/devices/system/cpu/cpu%d/topology/%s", cpu, fields[i]);
            auto * file = std::fopen(path, "r"); require(file, "topology open"); require(std::fscanf(file, "%d", &pair[i]) == 1, "topology read"); std::fclose(file);
        }
        const auto key = std::make_pair(pair[0], pair[1]);
        if (std::find(seen.begin(), seen.end(), key) == seen.end()) { seen.push_back(key); result.push_back(cpu); }
    }
    return result;
}
static void pin(int tid, int cpu, const char * role) {
    cpu_set_t one, effective; CPU_ZERO(&one); CPU_SET(cpu, &one);
    require(sched_setaffinity(tid, sizeof one, &one) == 0, "affinity set");
    require(sched_getaffinity(tid, sizeof effective, &effective) == 0 && CPU_EQUAL(&one, &effective), "effective affinity check");
    std::fprintf(stderr, "source-affinity: role=%s tid=%d cpu=%d effective_single_cpu=1\n", role, tid, cpu);
}

ggml_moe_source_pool * ggml_moe_source_pool_create(uint32_t n_threads) {
    static const auto original = reinterpret_cast<decltype(&ggml_moe_source_pool_create)>(dlsym(RTLD_NEXT, "_Z27ggml_moe_source_pool_createj"));
    require(original, "create interposition"); static const auto cpus = cores(); const auto before = tasks();
    require(cpus.size() >= n_threads, "insufficient distinct physical cores");
    auto * pool = original(n_threads); if (!pool) return nullptr;
    const auto after = tasks(); std::vector<int> added;
    std::set_difference(after.begin(), after.end(), before.begin(), before.end(), std::back_inserter(added));
    require(added.size() == n_threads - 1, "unexpected concurrent task creation");
    for (size_t i = 0; i < added.size(); ++i) pin(added[i], cpus[i + 1], "worker");
    return pool;
}
