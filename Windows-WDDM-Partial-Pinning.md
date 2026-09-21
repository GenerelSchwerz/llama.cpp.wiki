# Windows WDDM setup

Use this guide to run `moe-cache` on native Windows when WDDM refuses to pin the complete expert source.

> [!IMPORTANT]
> **WINDOWS USERS:** Leave `--moe-expert-cache-host-pinned-mb` unset or set it to `0` for automatic allocated-source pinning. The loader first tries full pinning, reserves the staging memory it must keep available, and then retains each complete expert-group registration that CUDA accepts. Free RAM does not tell you how much memory WDDM will let CUDA pin.

> [!IMPORTANT]
> **CUDA REQUIRED:** Install an NVIDIA driver, a compatible CUDA Toolkit, and Visual Studio 2022 C++ build tools.

> [!WARNING]
> The 24 GB partial-pin benchmarks ran on Linux through the same bounded path. They verify the design and output on that host, not native Windows speed or a universal WDDM limit.

## What the budget controls

With `--load-mode none`, the default `--moe-expert-cache-host-pinned-mb 0` first requests full pinned backing. If that request fails, the loader uses pageable backing and then:

1. Reserve mandatory staging.
2. Attempt complete expert groups in model order and retain each registration that CUDA accepts.
3. Keep all other groups pageable and copy them through staging when requested.

This discovers the usable CUDA/WDDM host-registration ceiling for the current load instead of asking the user to guess it. A positive value still sets a deterministic model-wide hard limit: the loader reserves mandatory staging, registers complete groups while that budget allows it, and stages the remainder. Automatic registration does not apply to memory-mapped sources.

The flag does not cap process RAM or VRAM. With `--load-mode none`, the complete cold expert source still occupies normal system RAM.

More directly registered groups can reduce pageable packing and staging. The automatic mode leaves its required staging allocation available before probing group registrations. A positive hard limit remains useful for reproducible comparisons, leaving extra system headroom, or working around a driver-specific stability boundary.

## Build the fork

Install:

- a current NVIDIA driver;
- a matching CUDA Toolkit;
- Visual Studio 2022 or Build Tools 2022 with **Desktop development with C++** and **C++ CMake tools for Windows**;
- Git for Windows.

Open **Developer PowerShell for VS 2022**, then run:

```powershell
git clone --branch moe-cache https://github.com/GenerelSchwerz/llama.cpp.git
Set-Location llama.cpp

cmake -S . -B build -DGGML_CUDA=ON
cmake --build build --config Release --target llama-server -j 20

.\build\bin\Release\llama-server.exe --help | Select-String "moe-expert-cache"
```

The help output must list `--moe-expert-cache-size`, `--moe-expert-cache-mib`, `--moe-expert-cache-layers`, and `--moe-expert-cache-host-pinned-mb`.

Run `llama-server.exe` beside every DLL from `build\bin\Release`. Never replace individual files with DLLs from upstream, another branch, or another build.

## Start with target-only generation

This Qwen3.8 Flash Next example uses automatic allocated-source pinning. It does not derive a pin limit from installed RAM.

The example omits fixed CPU thread and affinity controls. Tune `-t`, `-tb`, CPU masks, polling, priority, and NUMA only for the Windows host and workload. Retune context, batch, ubatch, parallelism, GPU placement, KV types, cache size, and host-pinned budget for the available resources.

```powershell
$Model = "E:\AI_Models\Qwen3.8-Flash-Next-UD-Q3_K_XL-00001-of-00003.gguf"
$Server = ".\build\bin\Release\llama-server.exe"

& $Server `
  --model $Model `
  --host 127.0.0.1 --port 8080 `
  -ngl all -fit off `
  -c 65536 -b 512 -ub 512 -np 1 `
  -fa on -ctk q8_0 -ctv q8_0 -kvo `
  --load-mode none --lazy-mode on `
  --moe-expert-cache-size 56 `
  --cache-ram 0 --jinja --no-warmup `
  --experimental-logs
```

Do not add MTP, overlap, prefetch, or predictor controls yet. First prove that the base path loads, generates coherent text, and reports clean counters.

## Choose automatic or bounded pinning

1. Close other GPU and large-memory applications.
2. Read the `CUDA_MoE_Cached model buffer size` line. This is the complete expert-source allocation, not a value derived from installed RAM.
3. Start with the default `0`. If full pinning fails, automatic mode keeps the complete groups CUDA accepts and safely stages the rest.
4. Set a positive budget only when you need a repeatable hard cap or automatic mode causes system pressure. Reduce that cap after CUDA out-of-memory or resource registration failures, or when Windows experiences memory pressure.
5. Stop the server between changes. The loader fixes source ownership during model load.
6. Compare direct groups, staged work, generation speed, and coherent output. Prefer the highest stable direct coverage that does not starve the rest of the system.

The budget includes mandatory staging as well as directly registered sources. A value equal to the displayed expert-source size can therefore still be too small to pin every group. Conversely, a failed full-size `cudaMallocHost` request does not prove that bounded registration of smaller complete groups will fail at every large budget.

Read automatic and bounded results literally:

- A rejected automatic direct-group registration is safe. That group uses staging instead.
- `reason=source_budget_exhausted` means the configured budget was consumed. Raise the budget if the system has stable headroom and you want more direct groups.
- A budget below mandatory staging cannot work. Raise the budget or reduce the cache or batch requirement that drives staging.
- A mandatory staging allocation failure needs more available pinnable memory. Closing pinned-memory users can help; lowering the source budget does not shrink mandatory staging.
- More pinning is normally faster for this path, but excessive pinning can pressure Windows and other allocations. Treat stability and headroom as part of the benchmark.

When using a positive hard limit, convert decimal GB to binary MiB before passing the value:

```text
MiB = floor(decimal bytes / 1,048,576)
24 GB = 22888 MiB
```

## Verify execution

Send one request and inspect the final logs:

```text
moe-cache-host: device=... pageable_sources=... staging_reserved=... limit=... auto_direct_groups=... auto_total_groups=...
moe-cache-host: limit=... source=... staging_reserved=... direct_groups=... total_groups=...
moe-cache: ... caches  hits=... misses=... evictions=...
moe-grouped-decode: registered=... covered=... calls=... fallback=...
```

Require:

- a nonzero cache count;
- `auto_direct_groups > 0` in automatic fallback mode, or `direct_groups > 0` with a positive hard limit, when you expect direct registration;
- `covered > 0` and `calls > 0` for an eligible grouped request;
- zero fallback, rollback, preparation, finish, and upload errors;
- coherent generated text;
- enough VRAM headroom for the intended prompt and context growth.

`offloaded N/N layers` only describes layer placement. It does not prove cache or grouped execution.

## Add optional features

After the base run passes, test one addition at a time:

```text
--backend-sampling
--decode-overlap
--decode-boundary-overlap
--ple-prefetch
--phase-aware-workspace
--live-context-workspace
```

Use `--decode-boundary-overlap` with `--decode-overlap`. Native Windows PLE-prefetch performance remains unverified. See [PLE prefetch and decode overlap](PLE-Prefetch-and-Decode-Overlap).

To test adjacent-group host prepacking, add:

```text
--moe-early-router
```

The predictor needs pageable staged groups and spare optional host budget. Its fixed lookahead is one layer. Omit the flag to disable it.

## Add MTP last

After target-only generation passes, add a sidecar built for the exact base model:

```text
-md E:\AI_Models\mtp-Qwen3.8-Flash-Next-Q4_K_M.gguf
--spec-type draft-mtp
--spec-draft-n-max 2
```

Integrated MTP uses the target cache. `--spec-draft-moe-expert-cache-size` applies only to a separately loaded draft model.

## Report a Windows problem

Include the commit, Windows version, NVIDIA driver, CUDA Toolkit, GPU, system RAM, model and quant, full command, startup `moe-cache-host` line, final cache and grouped counters, prefill and decode rates, and loaded and peak VRAM.

[Flag reference](MoE-Cache-Flags-and-16GB-Setup) - [Host-source design](MoE-Host-Sources-and-Partial-Pinning) - [Diagnostics](MoE-Cache-Diagnostics) - [Notable runs](Notable-Runs)
