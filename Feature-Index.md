# Fork feature index

This index covers every shipped runtime feature, public helper, build optimization, and maintained validation tool added by GenerelSchwerz on the documented branch tips. It excludes merge-only maintenance, test-only coverage, reverted experiments, and fixes that only restore the already documented contract. It is a sidecar to the normal [llama.cpp documentation](https://github.com/ggml-org/llama.cpp/tree/master/docs) and [BeeLlama documentation](https://github.com/Anbeeld/beellama.cpp/tree/main/docs); it does not repeat their general usage guides.

Published tips audited for this index:

| Branch | Audited tip |
| --- | --- |
| [`beellama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/beellama/main) | `4b86269fdf` |
| [`llama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/llama/main) | `5903044bc` |
| [`llama/dev`](https://github.com/GenerelSchwerz/llama.cpp/tree/llama/dev) | `4d60222d6` |
| [`moe-cache`](https://github.com/GenerelSchwerz/llama.cpp/tree/moe-cache) | `741cb4854` |

## Memory placement and workspace

| Feature | Branches | Backend scope |
| --- | --- | --- |
| [Pinned host KV](Pinned-Host-KV) | All four | Capability-dependent; CUDA is the best-qualified path |
| [Independent recurrent-state placement](Recurrent-State-Placement) | All four | Capability-dependent |
| [Partial target KV GPU residency](Partial-Target-KV-Residency) | All four | Capability-dependent |
| [Independent draft KV GPU residency](Independent-Draft-KV-Residency) | All four | Capability-dependent |
| [Canonical host-KV quantization](Canonical-Host-KV-Quantization) | All four | Requires a supported accelerator store route |
| [Independent draft ubatch](Independent-Draft-Ubatch) | All four | Backend-generic; MTP deliberately restricts it |
| [Phase-aware workspace](Phase-Aware-Workspace) | All four | Backend-generic allocator contract |
| [Live-context workspace](Live-Context-Workspace) | `beellama/main`, `llama/dev`, and descendants of `llama/dev` | Backend-generic sizing; physical release depends on backend allocation behavior |
| [Compact causal masks](Compact-Causal-Masks) | `llama/dev`, `moe-cache` | CPU and CUDA at the audited tips |
| [Capped MTP recurrent planes](Capped-MTP-Recurrent-Planes) | All four | Requires the sparse snapshot contract below |
| [Sparse recurrent snapshots](Sparse-Recurrent-Snapshots) | All four | Model- and backend-gated; CUDA on the audited BeeLlama tip, CPU/CUDA/Vulkan on current `llama/main` and `llama/dev`, and CPU/CUDA on the audited MoE tip |

## Experimental row prefetch and server overlap

Historical checks used `moe-cache` `9bae00957`, `moe-cache-drafting` `1c26c3c21`, and `qwen4exp-mtp` `5800ba48f`. Their current implementations now coexist on `moe-cache` at `741cb4854`; the old hashes remain provenance for the original checks.

| Feature | Branches | Scope |
| --- | --- | --- |
| [Lazy PLE row prefetch](PLE-Prefetch-and-Decode-Overlap#lazy-ple-row-prefetch): `--ple-prefetch` | `moe-cache` | Generic CPU gather advice; Linux measured, Windows experimental/performance-unvalidated; no CUDA requirement |
| [Decode overlap](PLE-Prefetch-and-Decode-Overlap#decode-overlap): `--decode-overlap` | `moe-cache` | CUDA backend-sampled decode, first MTP draft-step overlap, and eligible Flash Next staged host inputs |
| [Decode boundary overlap](PLE-Prefetch-and-Decode-Overlap#decode-boundary-overlap): `--decode-boundary-overlap` | `moe-cache` | Opt-in CUDA graph updates and eligible boundary preparation overlap; disabled by default |

## Validation and diagnostics added to BeeLlama

| Feature | Branches | Scope |
| --- | --- | --- |
| [Feature/performance validation toolkit](Feature-Performance-Validation) | `beellama/main` | Developer tool, no runtime dependency |
| [CUDA VMM allocation telemetry](CUDA-VMM-Allocation-Telemetry) | `beellama/main` | **CUDA required** |
| [Perplexity full-batch output capacity](Perplexity-Full-Batch-Capacity) | `beellama/main` | Tool correctness fix |

## CUDA MoE cache and generic helpers

> [!IMPORTANT]
> **CUDA REQUIRED:** Every MoE cache execution feature in this section requires an NVIDIA CUDA build. The generic certificate, context-namespace, and sampler helpers are not themselves CUDA kernels, but they currently exist to support these CUDA branches.

| Feature | Branches |
| --- | --- |
| [CUDA MoE expert cache](CUDA-MoE-Expert-Cache) | `moe-cache` |
| [MoE host sources and pinned L2](MoE-Host-Sources-and-Pinned-L2) | `moe-cache` |
| [MoE prefetch and overflow staging](MoE-Prefetch-and-Overflow-Staging) | `moe-cache` |
| [Cached MoE prefill](Cached-MoE-Prefill) | `moe-cache` |
| [Grouped MoE decode](Grouped-MoE-Decode) | `moe-cache` |
| [MoE candidate manifests](MoE-Candidate-Manifests) | `moe-cache` |
| [Graph execution certificates](Graph-Execution-Certificates) | `moe-cache` |
| [Draft context namespace](Draft-Context-Namespace) | `moe-cache` |
| [Dense sampler penalty counts](Dense-Penalty-Counts) | `moe-cache` |
| [MoE CUDA graph reuse](MoE-CUDA-Graph-Reuse) | `moe-cache` |
| [MoE cache ownership and parallelism](MoE-Cache-Ownership-and-Parallelism) | `moe-cache` |
| [MoE cache diagnostics](MoE-Cache-Diagnostics) | `moe-cache` |
| [Parallel mapped-MMQ compilation](Parallel-Mapped-MMQ-Compilation) | `moe-cache` |
| [Resident MoE auxiliary banks](Resident-MoE-Auxiliary-Banks) | `moe-cache` |

## Grouped MoE drafting

> [!IMPORTANT]
> **CUDA REQUIRED:** These pages describe adapting upstream speculative methods to the CUDA MoE cache. The drafting algorithms themselves are inherited from llama.cpp and remain documented upstream.

| Feature | Branches |
| --- | --- |
| [Grouped MoE drafting](Grouped-MoE-Drafting) | `moe-cache` |
| [Independent draft MoE cache](Independent-Draft-MoE-Cache) | `moe-cache` |
| [Atomic speculative verification](Atomic-Speculative-Verification) | `moe-cache` |
| [Per-sequence draft limits](Per-Sequence-Draft-Limits) | `moe-cache` |
| [Retained MTP state](Retained-MTP-State) | `moe-cache` |
| [Speculative MoE graph variants](Speculative-MoE-Graph-Variants) | `moe-cache` |

## Reading the source links

Current source links use `moe-cache`. Links to retired branches or immutable commits are retained only when they document design and benchmark history. The `moe-cache` source at `741cb4854` is authoritative for current behavior.

[Home](Home)
