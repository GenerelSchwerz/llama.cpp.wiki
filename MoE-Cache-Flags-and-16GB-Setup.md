# `moe-cache` flags and 16 GB setup

`moe-cache` inherits all options from [`llama/dev`](Llama-Dev-Flags-and-16GB-Setup), which includes the [`llama/main` fork controls](Llama-Main-Flags-and-16GB-Setup), compact causal masks, and `--live-context-workspace`. This page documents the additional MoE-cache surface at audited commit `71bc85d0e`.

> [!IMPORTANT]
> **CUDA REQUIRED:** Every MoE-cache flag on this page is for an NVIDIA CUDA build. Do not use these cache flags with ROCm/HIP, Vulkan, Metal, SYCL, CPU-only, or another non-CUDA backend; they do not provide the documented cache path there.

## MoE-cache flags

| Flag | Default | Meaning and constraints |
| --- | --- | --- |
| [CUDA MoE expert cache](CUDA-MoE-Expert-Cache): `--moe-expert-cache-size N` | `0` | Keep `N` routed expert slabs per cached expert tensor on its owning CUDA device, with LRU eviction. `0` disables the cache; negative values are rejected. This is not a process-wide slot count. |
| [Pinned mmap L2](MoE-Host-Sources-and-Pinned-L2): `--moe-expert-cache-l2-pinned-mb N` | `0` MiB | Set the total pinned-host L2 budget for memory-mapped expert sources. It requires the main cache. The budget is divided among eligible banks and disables itself if pinned allocation fails. |
| [MoE cache diagnostics](MoE-Cache-Diagnostics): `--experimental-logs` | Off | Emit detailed cache, grouped-path, transfer, matrix-dispatch, L2, and page-residency diagnostics. Omit it in ordinary production use. Basic cache summaries remain available. |

<details>
<summary>Environment-variable aliases</summary>

- `--moe-expert-cache-size`: `LLAMA_ARG_MOE_EXPERT_CACHE_SIZE`
- `--moe-expert-cache-l2-pinned-mb`: `LLAMA_ARG_MOE_EXPERT_CACHE_L2_PINNED_MB`
- `--experimental-logs`: no environment-variable alias

</details>

Library users can set `llama_model_params::moe_expert_cache_slots` instead of the first flag. Low-level APIs and candidate-manifest details are documented in the branch [feature guide](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/README.md#generelschwerz-fork-feature-guide).

Automatic cache features have individual pages for [prefetch and overflow staging](MoE-Prefetch-and-Overflow-Staging), [cached prefill](Cached-MoE-Prefill), [grouped decode](Grouped-MoE-Decode), [candidate manifests](MoE-Candidate-Manifests), [CUDA graph reuse](MoE-CUDA-Graph-Reuse), [ownership/parallelism](MoE-Cache-Ownership-and-Parallelism), [resident auxiliaries](Resident-MoE-Auxiliary-Banks), and [parallel MMQ compilation](Parallel-Mapped-MMQ-Compilation). The generic helper pages cover [execution certificates](Graph-Execution-Certificates), [draft context namespacing](Draft-Context-Namespace), and [dense penalty counts](Dense-Penalty-Counts).

## Inherited options commonly used with the cache

| Option | Why it matters |
| --- | --- |
| `-fit off` | Required for manual cache sizing because automatic fit does not account for expert-cache pools. |
| `--load-mode none` | Uses non-mmap model loading. Prefer it as the performance baseline when the complete cold expert source fits in system RAM. The older `--no-mmap` spelling is deprecated. |
| `--load-mode mmap` | Keeps file-backed sources. It lowers committed anonymous RAM but can introduce page faults. Use the optional L2 only after measuring mmap misses. |
| [`--live-context-workspace`](Llama-Dev-Flags-and-16GB-Setup) | Inherited from `llama/dev`; grows supported attention workspace with live padded KV extent. It does not resize expert pools. |
| `--phase-aware-workspace` | Inherited from `llama/main`; changes prompt/generation workspace lifetime, not expert cache size. |
| `--cpu-moe`, `--n-cpu-moe` | The cache placement override wins for matching routed expert tensors whenever cache size is nonzero. Do not combine them expecting those same tensors to execute as ordinary CPU MoE. |

`--lazy-mode on` requires mmap and applies only to tensors marked for on-demand disk reads. It is not a substitute for the MoE expert cache and should not be combined with `--load-mode none`.

## How slot sizing works

The number is per cached expert tensor. Approximate GPU pool use is:

```text
slots x expert-slab stride x cached expert tensors on that GPU
```

Metadata, staging, auxiliary banks, KV, and compute workspace are additional. Two models with the same expert count can therefore use very different VRAM at the same slot count.

For grouped one-row target decode, the complete routed group must fit in the slots. If a model routes `K` experts per token, use at least `K`. Parallel target rows can require up to `parallel x K` unique experts in the worst case, although duplicate routes reduce the actual count. Insufficient slots decline grouped execution and retain the established cached path.

## Recommended 16 GB setup

This starting point assumes one NVIDIA GPU, enough system RAM for the non-mmap model, and a quantized MoE whose non-expert GPU-resident portion fits comfortably.

```sh
./build/bin/llama-server \
  --model /path/to/model.gguf \
  --host 127.0.0.1 --port 8080 \
  -ngl all -fit off \
  -c 65536 -b 8192 -ub 512 -np 1 -t 12 \
  -fa on -ctk q8_0 -ctv q8_0 -kvo \
  --load-mode none \
  --moe-expert-cache-size 32 \
  --cache-ram 0 \
  --jinja
```

Start at 32 slots on a 16 GB card. After the model loads, leave at least 1 to 2 GiB of real headroom for prompt workspace, later context growth, driver allocations, and request variation. If headroom is ample, test 40 or 48 slots. If the model routes more than 32 unique experts in the intended decode batch, either raise the cache, lower parallelism, or accept the established cached path.

Do not copy `32` blindly to another model. Stop the server between slot changes; expert pools are fixed during model load.

### Lower-VRAM variant

```text
--moe-expert-cache-size 24
-b 4096
-ub 512
```

This reduces persistent pool size but can lower hit rate and grouped coverage. If the model routes more than 24 unique experts per target batch, grouped decode cannot engage.

### Parallel requests

For `-np 4`, reserve context for all slots and consider a larger cache:

```text
-c 65536 -np 4 -b 8192 -ub 512
--moe-expert-cache-size 48
```

The context is divided among server slots. A 64K total context with four slots is about 16K per slot. Cache 48 is only a starting point; use lower values if the model's tensor strides leave insufficient VRAM.

### Memory-mapped source

Use mmap only when system RAM pressure or load time requires it:

```text
--load-mode mmap
--moe-expert-cache-size 32
--moe-expert-cache-l2-pinned-mb 2048
```

The L2 consumes pinned system memory, not free storage. Compare with L2 disabled first. An SSD benchmark alone cannot predict runtime because page residency, reuse distance, PCIe traffic, and per-bank division all matter.

## Confirm the selected path

For one diagnostic request, add `--experimental-logs`. At request completion, inspect `moe-grouped-decode`:

- `covered > 0` and `calls > 0` show that grouped target decode executed.
- `fallback=0`, `prepare_error=0`, and `finish_error=0` are the clean grouped-path result.
- `covered=0` means the model used the established cached path. It does not mean the cache was disabled.
- `h2d_banks` and `h2d_bytes` report expert traffic; lower is not automatically better if a smaller cache causes more CPU-side or fallback work.

Remove `--experimental-logs` after diagnosis.

## Correctness and performance checks

1. Run cache `0` with deterministic sampling and save the output.
2. Run the intended cache size with the same prompt, seed, sampling, context, batch, and ubatch.
3. Confirm coherent output and investigate token differences before accepting them.
4. Measure prompt processing, decode, loaded VRAM, peak VRAM, and cache traffic separately.
5. Repeat at the intended parallelism. A strong `-np 1` result does not prove `-np 4` or higher.

[Branch overview](MoE-Cache) - [4/8/12/16 GB hardware guides](Hardware-Setup-Guides) - [Owner-verified benchmarks](Owner-Verified-Benchmark-Evidence) - [Feature index](Feature-Index) - [Home](Home)
