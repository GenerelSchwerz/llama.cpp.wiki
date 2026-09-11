# Fork feature index

This index covers every shipped runtime feature, public helper, build optimization, and maintained validation tool added by GenerelSchwerz on the documented branch tips. It excludes merge-only maintenance, test-only coverage, reverted experiments, and fixes that only restore the already documented contract. It is a sidecar to the normal [llama.cpp documentation](https://github.com/ggml-org/llama.cpp/tree/master/docs) and [BeeLlama documentation](https://github.com/Anbeeld/beellama.cpp/tree/main/docs); it does not repeat their general usage guides.

Published tips audited for this index:

| Branch | Audited tip |
| --- | --- |
| [`beellama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/beellama/main) | `4b86269fdf` |
| [`llama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/llama/main) | `5903044bc` |
| [`llama/dev`](https://github.com/GenerelSchwerz/llama.cpp/tree/llama/dev) | `4d60222d6` |
| [`moe-cache`](https://github.com/GenerelSchwerz/llama.cpp/tree/moe-cache) | `71bc85d0e` |
| [`moe-cache-drafting`](https://github.com/GenerelSchwerz/llama.cpp/tree/moe-cache-drafting) | `a9ab8bdff` |

## Memory placement and workspace

| Feature | Branches | Backend scope |
| --- | --- | --- |
| [Pinned host KV](Pinned-Host-KV) | All five | Capability-dependent; CUDA is the best-qualified path |
| [Independent recurrent-state placement](Recurrent-State-Placement) | All five | Capability-dependent |
| [Partial target KV GPU residency](Partial-Target-KV-Residency) | All five | Capability-dependent |
| [Independent draft KV GPU residency](Independent-Draft-KV-Residency) | All five | Capability-dependent |
| [Canonical host-KV quantization](Canonical-Host-KV-Quantization) | All five | Requires a supported accelerator store route |
| [Independent draft ubatch](Independent-Draft-Ubatch) | All five | Backend-generic; MTP deliberately restricts it |
| [Phase-aware workspace](Phase-Aware-Workspace) | All five | Backend-generic allocator contract |
| [Live-context workspace](Live-Context-Workspace) | `beellama/main`, `llama/dev`, and descendants of `llama/dev` | Backend-generic sizing; physical release depends on backend allocation behavior |
| [Compact causal masks](Compact-Causal-Masks) | `llama/dev`, `moe-cache`, `moe-cache-drafting` | CPU and CUDA at the audited tips |
| [Capped MTP recurrent planes](Capped-MTP-Recurrent-Planes) | All five | Requires the sparse snapshot contract below |
| [Sparse recurrent snapshots](Sparse-Recurrent-Snapshots) | All five | Model- and backend-gated; CUDA on the audited BeeLlama tip, CPU/CUDA/Vulkan on current `llama/main` and `llama/dev`, and CPU/CUDA on the audited MoE tips |

## Experimental row prefetch and server overlap

This section was checked separately at `moe-cache` `9bae00957`, `moe-cache-drafting` `1c26c3c21`, and `qwen4exp-mtp` `5800ba48f`; it does not extend the older whole-index audit above.

| Feature | Branches | Scope |
| --- | --- | --- |
| [Lazy PLE row prefetch](PLE-Prefetch-and-Decode-Overlap#lazy-ple-row-prefetch): `--ple-prefetch` | All three named branches | Generic CPU gather advice; Linux measured, Windows experimental/performance-unvalidated; no CUDA requirement |
| [Decode overlap](PLE-Prefetch-and-Decode-Overlap#decode-overlap): `--decode-overlap` | All three named branches | CUDA backend-sampled decode; first MTP draft-step overlap on drafting branches; Flash Next staged host inputs on `qwen4exp-mtp` |
| [Decode boundary overlap](PLE-Prefetch-and-Decode-Overlap#decode-boundary-overlap): `--decode-boundary-overlap` | All three named branches | Opt-in CUDA graph updates and eligible boundary preparation overlap; disabled by default |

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
| [CUDA MoE expert cache](CUDA-MoE-Expert-Cache) | `moe-cache`, `moe-cache-drafting` |
| [MoE host sources and pinned L2](MoE-Host-Sources-and-Pinned-L2) | `moe-cache`, `moe-cache-drafting` |
| [MoE prefetch and overflow staging](MoE-Prefetch-and-Overflow-Staging) | `moe-cache`, `moe-cache-drafting` |
| [Cached MoE prefill](Cached-MoE-Prefill) | `moe-cache`, `moe-cache-drafting` |
| [Grouped MoE decode](Grouped-MoE-Decode) | `moe-cache`, `moe-cache-drafting` |
| [MoE candidate manifests](MoE-Candidate-Manifests) | `moe-cache`, `moe-cache-drafting` |
| [Graph execution certificates](Graph-Execution-Certificates) | `moe-cache`, `moe-cache-drafting` |
| [Draft context namespace](Draft-Context-Namespace) | `moe-cache`, `moe-cache-drafting` |
| [Dense sampler penalty counts](Dense-Penalty-Counts) | `moe-cache`, `moe-cache-drafting` |
| [MoE CUDA graph reuse](MoE-CUDA-Graph-Reuse) | `moe-cache`, `moe-cache-drafting` |
| [MoE cache ownership and parallelism](MoE-Cache-Ownership-and-Parallelism) | `moe-cache`, `moe-cache-drafting` |
| [MoE cache diagnostics](MoE-Cache-Diagnostics) | `moe-cache`, `moe-cache-drafting` |
| [Parallel mapped-MMQ compilation](Parallel-Mapped-MMQ-Compilation) | `moe-cache`, `moe-cache-drafting` |
| [Resident MoE auxiliary banks](Resident-MoE-Auxiliary-Banks) | `moe-cache`, `moe-cache-drafting` |

## Grouped MoE drafting

> [!IMPORTANT]
> **CUDA REQUIRED:** These pages describe adapting upstream speculative methods to the CUDA MoE cache. The drafting algorithms themselves are inherited from llama.cpp and remain documented upstream.

| Feature | Branches |
| --- | --- |
| [Grouped MoE drafting](Grouped-MoE-Drafting) | `moe-cache-drafting` |
| [Independent draft MoE cache](Independent-Draft-MoE-Cache) | `moe-cache-drafting` |
| [Atomic speculative verification](Atomic-Speculative-Verification) | `moe-cache-drafting` |
| [Per-sequence draft limits](Per-Sequence-Draft-Limits) | `moe-cache-drafting` |
| [Retained MTP state](Retained-MTP-State) | `moe-cache-drafting` |
| [Speculative MoE graph variants](Speculative-MoE-Graph-Variants) | `moe-cache-drafting` |

## Reading the source links

Each feature page links the implementation on every documented branch that carries it. An inherited feature therefore has links on each descendant branch, even when the original design PR targeted an earlier branch. PR links are design and review history; the branch source link is authoritative for current behavior.

[Home](Home)
