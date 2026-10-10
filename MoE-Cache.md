# `moe-cache`

`moe-cache` adds a CUDA expert cache, grouped MoE execution, drafting, MTP, overlap, prefetch, and bounded host pinning to [`llama/dev`](Llama-Dev).

> [!IMPORTANT]
> **CUDA REQUIRED:** Build with `-DGGML_CUDA=ON` and use an NVIDIA GPU. Do not enable `--moe-expert-cache-size` on another backend.

> [!IMPORTANT]
> **WINDOWS USERS:** Follow [Windows WDDM setup](Windows-WDDM-Partial-Pinning). Windows can reject full pinning even when ordinary RAM remains available.

Current documented checkpoint: `d50dcda11`.

See [generic CPU/GPU execution](Generic-Hybrid-MoE) for pinned experimental source checkpoints, setup, profile/adaptation, other-model tests and historical comparisons. Its October 10 development notes are explicitly separate from the published launch recipes. Normal GPU execution remains available.

## What it adds

- [GPU expert caching](CUDA-MoE-Expert-Cache)
- Owner-local MiB budgets and layer-selective cache placement
- [Partial host pinning](MoE-Host-Sources-and-Partial-Pinning)
- [Expert prefetch and bounded overflow staging](MoE-Prefetch-and-Overflow-Staging)
- [Cached prefill](Cached-MoE-Prefill)
- [Grouped target decode](Grouped-MoE-Decode)
- [Grouped drafting and integrated MTP](Grouped-MoE-Drafting)
- [CUDA graph reuse](MoE-CUDA-Graph-Reuse)
- [PLE prefetch and decode overlap](PLE-Prefetch-and-Decode-Overlap)
- [Cache and grouped-path diagnostics](MoE-Cache-Diagnostics)

The cache owns routed expert weights only. Shared experts, dense FFNs, and unrelated tensors keep normal placement.

## How it runs

Use `--moe-expert-cache-size` to set one slot count for every owner, or `--moe-expert-cache-mib` to let the loader derive the largest slot count that fits each selected device. `--moe-expert-cache-layers` can limit caching to complete routed expert groups in selected zero-based layers. A cache hit uses the resident slab. A miss copies the selected slab from its host source and may evict another resident slab.

The branch has two CUDA execution paths:

1. The grouped path runs certified target decode graphs when the tensor layout, route count, quantization, batch shape, and CUDA kernels qualify.
2. The established cached `mul_mat_id` path handles supported cache work that does not qualify for grouping.

A grouped-path decline does not disable the cache. Leave both slot and MiB budget modes unset to disable cache placement.

## Limits

- Automatic fit now includes backend-reported expert-cache device allocations and positive host-staging budgets. Use `-fit off` when you need an exact manual placement for a benchmark.
- Slot mode applies per cached tensor on each owner. MiB mode derives an independent slot count for each selected device.
- Keep the full cold expert source in host memory. GPU slots do not replace it.
- Use layer split or one GPU. The fork does not shard one cached expert tensor with row or tensor split.
- Expect mmap page faults and eviction to affect file-backed sources.
- Treat MTP, PLE prefetch, decode overlap, boundary overlap, and staged Flash Next inputs as opt-in experiments.
- Deploy the executable with the matching fork-built llama, ggml, and CUDA libraries.
- Treat internal candidate and backend helper interfaces as private ABI.

## Build

```sh
git clone --branch moe-cache https://github.com/GenerelSchwerz/llama.cpp.git
cd llama.cpp
cmake -B build -DGGML_CUDA=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 20
./build/bin/llama-server --help
```

Start with the [complete flag guide](MoE-Cache-Flags-and-16GB-Setup), then choose a measured configuration from [Notable runs](Notable-Runs).

[Windows setup](Windows-WDDM-Partial-Pinning) - [Hardware guides](Hardware-Setup-Guides) - [Feature index](Feature-Index) - [Home](Home)
