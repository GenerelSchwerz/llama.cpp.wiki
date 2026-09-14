# `moe-cache`

[`moe-cache`](https://github.com/GenerelSchwerz/llama.cpp/tree/moe-cache) is the unified CUDA MoE development branch based on [`llama/dev`](Llama-Dev). It contains the expert cache, grouped target and speculative execution, integrated MTP, and the Qwen4Exp-specific overlap and prefetch paths that previously lived on descendant branches.

> [!IMPORTANT]
> **CUDA REQUIRED:** The MoE expert cache, sparse expert transfers, cached MoE kernels, and grouped execution require an NVIDIA GPU and a build made with `-DGGML_CUDA=ON`. Do not enable `--moe-expert-cache-size` on a non-CUDA backend. Use `llama/dev` or ordinary model placement instead.

Unified branch checkpoint: `741cb4854`. Older audited commits remain linked on feature and evidence pages as historical provenance.

## What it adds

- A configurable [CUDA GPU LRU](CUDA-MoE-Expert-Cache) for routed expert slabs.
- [Loaded or mmap host sources with an optional pinned L2](MoE-Host-Sources-and-Pinned-L2).
- [Sibling prefetch, protected eviction, and bounded overflow staging](MoE-Prefetch-and-Overflow-Staging).
- [Cached prefill](Cached-MoE-Prefill) that preserves shape-selected MMQ/MMVQ behavior.
- [Certified grouped target decode](Grouped-MoE-Decode) with [CUDA graph reuse](MoE-CUDA-Graph-Reuse).
- Layout-driven grouped support for separate gate/up/down, fused gate-up/down, and ungated up/down routed FFNs.
- [Typed candidate manifests](MoE-Candidate-Manifests), [graph execution certificates](Graph-Execution-Certificates), and a [draft context namespace](Draft-Context-Namespace).
- [Backend-owned cache lifetime, parallel rows, and layer-split multi-GPU ownership](MoE-Cache-Ownership-and-Parallelism).
- [Resident small auxiliary-bank policy](Resident-MoE-Auxiliary-Banks) and [parallel mapped-MMQ compilation](Parallel-Mapped-MMQ-Compilation).
- [Dense sampler penalty counts](Dense-Penalty-Counts) and [aggregate diagnostics](MoE-Cache-Diagnostics).
- [Grouped speculative execution](Grouped-MoE-Drafting), separate draft caches, integrated MTP, retained state, and speculative graph variants.
- Optional [PLE prefetch, decode overlap, decode-boundary overlap, and Qwen4Exp staged host inputs](PLE-Prefetch-and-Decode-Overlap).

The cache does not change GGUF tensor layout. Shared experts, dense FFNs, and unrelated tensors retain their normal placement.

## Why it exists

An MoE model can have far more total expert weights than any one token uses. Ordinary CPU MoE offload saves VRAM but computes the routed expert FFN on the CPU. This branch instead keeps a working set of expert slabs on the GPU and transfers only cold routed experts from host memory. The intended win is GPU expert computation without requiring every expert to remain in VRAM.

## Execution paths

The public cache is one feature with two internal execution tiers:

1. The [grouped fast path](Grouped-MoE-Decode) handles certified target-model decode graphs whose tensor roles, quantization, row semantics, route count, and native CUDA kernels are supported.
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
- Draft and MTP paths require their own eligibility checks and memory budget. Unsupported required-grouped speculative work fails closed instead of silently changing execution tier.
- Memory mapping is supported by the cache, but page residency and the mmap-only L2 can dominate performance. A fully resident non-mmap source is the preferred performance baseline when system RAM permits.
- Automatic `--fit` does not include expert-cache pools. Use `-fit off` and size the pool explicitly.
- Parallel cache statistics are process-wide at the report/reset boundary, not strict per-request attribution.
- MTP, PLE prefetch, decode overlap, decode-boundary overlap, and Qwen4Exp staged inputs remain experimental and opt-in.
- On Windows, distribute a matched executable with the matched fork DLLs. Do not replace individual DLLs with files from upstream or another branch.
- The mapped-host staging overlap is disabled or degraded to the event path under WDDM pending native Windows certification. This is a performance qualification limit, not permission to bypass the fallback.
- MoE candidate metadata and direct CUDA cache helpers are private implementation interfaces. They are not a public ABI for external applications or drop-in backend DLLs.

See [MoE Cache flags and 16 GB setup](MoE-Cache-Flags-and-16GB-Setup) before enabling the cache, or browse the [complete feature index](Feature-Index#cuda-moe-cache-and-generic-helpers) for implementation-level details.

## Start here

```sh
git clone --branch moe-cache https://github.com/GenerelSchwerz/llama.cpp.git
cd llama.cpp
cmake -B build -DGGML_CUDA=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 20
./build/bin/llama-server --help
```

[4/8/12/16 GB hardware guides](Hardware-Setup-Guides) - [Owner-verified benchmarks](Owner-Verified-Benchmark-Evidence) - [Feature index](Feature-Index) - [Back to Home](Home)
