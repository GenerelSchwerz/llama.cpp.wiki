# `moe-cache`

[`moe-cache`](https://github.com/GenerelSchwerz/llama.cpp/tree/moe-cache) adds a CUDA expert-weight cache to the [`llama/dev`](Llama-Dev) integration branch. `llama/dev` already contains `llama/main`, compact causal masks, and live-context workspace sizing.

> [!IMPORTANT]
> **CUDA REQUIRED:** The MoE expert cache, sparse expert transfers, cached MoE kernels, and grouped execution require an NVIDIA GPU and a build made with `-DGGML_CUDA=ON`. Do not enable `--moe-expert-cache-size` on a non-CUDA backend. Use `llama/dev` or ordinary model placement instead.

Audited wiki baseline: `0c332d7146` on 2026-09-03.

## What it adds

- A configurable per-tensor GPU LRU for routed MoE expert slabs.
- Pinned-host cold expert storage where allocation permits, with ordinary host memory as the correctness fallback.
- Direct use of memory-mapped expert sources and an optional pinned-host L2 for recently read mmap slabs.
- Same-layer sibling prefetch, protected eviction, bounded overflow staging, and grouped transfers.
- Cached prefill paths that retain the existing shape-selected MMQ or MMVQ consumer rather than forcing one kernel family.
- A certified grouped target-decode path with device-side admission/remapping and CUDA graph capture/replay for supported graphs.
- Parallel independent target rows when the complete routed group fits in the configured slots.
- Generic graph execution certificates, explicit target/draft/MTP namespaces, and dense sampler penalty counts.
- Aggregate cache, transfer, grouped-path, and residency diagnostics.

The cache does not change GGUF tensor layout. Shared experts, dense FFNs, and unrelated tensors retain their normal placement.

## Why it exists

An MoE model can have far more total expert weights than any one token uses. Ordinary CPU MoE offload saves VRAM but computes the routed expert FFN on the CPU. This branch instead keeps a working set of expert slabs on the GPU and transfers only cold routed experts from host memory. The intended win is GPU expert computation without requiring every expert to remain in VRAM.

## Execution paths

The public cache is one feature with two internal execution tiers:

1. The grouped fast path handles certified target-model decode graphs whose tensor roles, quantization, row semantics, route count, and native CUDA kernels are supported.
2. The existing cached `mul_mat_id` path handles valid cache workloads that are not eligible for grouped execution.

An unsupported grouped shape does not mean the model is unsupported. It means the request uses the established cached path. Set the cache size to `0` to disable all fork cache placement and return to baseline placement.

## Expected results

The useful comparison is against the same model and VRAM budget using ordinary CPU MoE execution, not against a configuration that keeps every expert on the GPU.

- Gains are most likely when sparse PCIe expert transfers plus GPU math are cheaper than CPU expert math.
- Larger caches generally improve hit rate but consume VRAM once per cached expert tensor, not once per process.
- A model that already fits all experts in VRAM can be faster on the ordinary full-GPU path.
- Very small caches, high route diversity, many parallel rows, mmap page faults, or slow host memory can make transfers dominant.
- Prefill and decode have different route density and kernel geometry. Tune and report them separately.

No universal speed ratio is claimed here. The branch has been exercised across multiple quantization/layout families, but every published deployment should validate its exact GGUF and workload.

## Compatibility and limits

- CUDA only. A non-CUDA build retains normal model placement.
- Normal layer-split multi-GPU placement can use a device-local cache for each owning CUDA backend. Row/tensor split sharding of one cached expert tensor is not implemented.
- The grouped fast path declines active LoRA, incomplete manifests, unsupported native kernels, mixed prompt/decode batches, insufficient slots, and other uncertified layouts.
- The stable branch restricts grouped execution to the main target context. Draft and MTP contexts use the established cached path.
- Memory mapping is supported by the cache, but page residency and the mmap-only L2 can dominate performance. A fully resident non-mmap source is the preferred performance baseline when system RAM permits.
- Automatic `--fit` does not include expert-cache pools. Use `-fit off` and size the pool explicitly.
- Parallel cache statistics are process-wide at the report/reset boundary, not strict per-request attribution.

See [MoE Cache flags and 16 GB setup](MoE-Cache-Flags-and-16GB-Setup) before enabling the cache.

## Start here

```sh
git clone --branch moe-cache https://github.com/GenerelSchwerz/llama.cpp.git
cd llama.cpp
cmake -B build -DGGML_CUDA=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 20
./build/bin/llama-server --help
```

[Back to Home](Home)
