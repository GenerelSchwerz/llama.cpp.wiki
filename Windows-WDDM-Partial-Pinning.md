# Windows WDDM setup

Use this guide to run `moe-cache` on native Windows when WDDM refuses to pin the complete expert source.

> [!IMPORTANT]
> **WINDOWS USERS:** Set an explicit `--moe-expert-cache-host-pinned-mb` budget when full pinning fails. Tune it to the highest value the machine sustains reliably. Free RAM does not tell you how much memory WDDM will let CUDA pin.

> [!IMPORTANT]
> **CUDA REQUIRED:** Install an NVIDIA driver, a compatible CUDA Toolkit, and Visual Studio 2022 C++ build tools.

> [!WARNING]
> The 24 GB partial-pin benchmarks ran on Linux through the same bounded path. They verify the design and output on that host, not native Windows speed or a universal WDDM limit.

## What the budget controls

`--moe-expert-cache-host-pinned-mb N` sets one model-wide pinned-memory limit. The loader uses it in this order:

1. Reserve mandatory staging.
2. Register complete expert groups while the remaining budget allows it.
3. Keep all other groups pageable and copy them through staging when requested.

The flag does not cap process RAM or VRAM. With `--load-mode none`, the complete cold expert source still occupies normal system RAM.

A larger stable budget can register more complete expert groups directly and reduce pageable packing and staging. Do not select an arbitrarily small budget merely to avoid the failed full-pinning request. Leave enough RAM and commit headroom for Windows, the KV cache, context growth, and transient allocations, then use the largest budget that remains reliable.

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

The help output must list `--moe-expert-cache-size` and `--moe-expert-cache-host-pinned-mb`.

Run `llama-server.exe` beside every DLL from `build\bin\Release`. Never replace individual files with DLLs from upstream, another branch, or another build.

## Start with target-only generation

This Qwen3.8 Flash Next example uses a 22,888 MiB host-pin budget, approximately 24 GB decimal. Treat it as a test point, not a guaranteed Windows limit.

```powershell
$Model = "E:\AI_Models\Qwen3.8-Flash-Next-UD-Q3_K_XL-00001-of-00003.gguf"
$Server = ".\build\bin\Release\llama-server.exe"

& $Server `
  --model $Model `
  --host 127.0.0.1 --port 8080 `
  -ngl all -fit off `
  -c 65536 -b 512 -ub 512 -np 1 -t 12 `
  -fa on -ctk q8_0 -ctv q8_0 -kvo `
  --load-mode none --lazy-mode on `
  --moe-expert-cache-size 56 `
  --moe-expert-cache-host-pinned-mb 22888 `
  --cache-ram 0 --jinja --no-warmup `
  --experimental-logs
```

Do not add MTP, overlap, prefetch, or predictor controls yet. First prove that the base path loads, generates coherent text, and reports clean counters.

## Choose the budget

1. Close other GPU and large-memory applications.
2. Read the `CUDA_MoE_Cached model buffer size` line. This is the complete expert-source allocation, not a value derived from installed RAM.
3. If full pinning fails, start near the complete expert-source size when system headroom permits. A positive budget uses bounded group registration instead of one full pinned allocation.
4. Reduce the budget after CUDA out-of-memory or resource registration failures, or when Windows experiences memory pressure. Test between known working and failing values to find the highest stable setting.
5. Stop the server between changes. The loader fixes source ownership during model load.
6. Compare `direct_groups`, staged work, generation speed, and coherent output. Prefer the highest stable budget that improves direct coverage without starving the rest of the system.

The budget includes mandatory staging as well as directly registered sources. A value equal to the displayed expert-source size can therefore still be too small to pin every group. Conversely, a failed full-size `cudaMallocHost` request does not prove that bounded registration of smaller complete groups will fail at every large budget.

Read failures literally:

- A rejected direct-group registration is safe. That group uses staging instead.
- `reason=source_budget_exhausted` means the configured budget was consumed. Raise the budget if the system has stable headroom and you want more direct groups.
- A budget below mandatory staging cannot work. Raise the budget or reduce the cache or batch requirement that drives staging.
- A mandatory staging allocation failure needs more available pinnable memory. Closing pinned-memory users can help; lowering the source budget does not shrink mandatory staging.
- More pinning is normally faster for this path, but excessive pinning can pressure Windows and other allocations. Treat stability and headroom as part of the benchmark.

Convert decimal GB to binary MiB before passing the value:

```text
MiB = floor(decimal bytes / 1,048,576)
24 GB = 22888 MiB
```

## Verify execution

Send one request and inspect the final logs:

```text
moe-cache-host: limit=... source=... staging_reserved=... direct_groups=... total_groups=...
moe-cache: ... caches  hits=... misses=... evictions=...
moe-grouped-decode: registered=... covered=... calls=... fallback=...
```

Require:

- a nonzero cache count;
- `direct_groups > 0` when you expect direct registration;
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

To test adjacent-group host prepacking, set:

```powershell
$env:GGML_CUDA_MOE_EARLY_ROUTER = "1"
$env:GGML_CUDA_MOE_EARLY_ROUTER_LOOKAHEAD = "1"
```

The predictor needs pageable staged groups and spare optional host budget. Only lookahead `1` works. Clear both variables to disable it:

```powershell
Remove-Item Env:GGML_CUDA_MOE_EARLY_ROUTER -ErrorAction SilentlyContinue
Remove-Item Env:GGML_CUDA_MOE_EARLY_ROUTER_LOOKAHEAD -ErrorAction SilentlyContinue
```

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
