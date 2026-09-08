# Grouped MoE drafting

`moe-cache-drafting` adapts llama.cpp's existing speculative methods so MoE draft, MTP, and target-verification graphs can use certified grouped expert-cache execution. It does not introduce a new drafting algorithm.

> [!IMPORTANT]
> **CUDA REQUIRED:** The grouped MoE adaptation requires the CUDA expert cache. Ordinary MTP, model-backed drafting, and n-gram drafting remain upstream features and can be used without this branch where their normal backend support allows it.

> [!IMPORTANT]
> **NON-MMAP LOADING REQUIRED FOR MOE-CACHE DRAFTING:** Speculative decoding with an enabled expert cache only works with a load mode that does not use mmap for the expert source. Set `--load-mode none` explicitly. Do not use `mmap`, `mmap+mlock`, or leave `auto` to select mmap. This applies to MTP, separate-model drafting, and n-gram target verification. Pinned L2 does not make mmap compatible with required grouped execution.

## Covered work

- Integrated `draft-mtp` can execute MTP rows and target verification through grouped cached MoE plans.
- Model-backed `draft-simple`, `draft-eagle3`, `draft-dflash`, and `draft-dspark` can group target verification. A separate MoE draft model can use its own cache size.
- N-gram modes keep their normal lookup algorithm; only the resulting target verification batch is adapted.
- Speculative batches wider than direct slot capacity can use a host-staged grouped strategy instead of silently changing arithmetic.

The runtime uses [graph execution certificates](Graph-Execution-Certificates) and separate target/draft/MTP namespaces. When caching is enabled for a speculative MoE context, certified grouped work is required: incomplete manifests, invalid row structure, unsupported kernels, stale ownership, or failed resource preparation stop the decode instead of silently falling back.

## Implementation

- Speculative setup and row semantics: [`common/speculative.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/common/speculative.cpp)
- Runtime certificate production: [`src/llama-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/src/llama-context.cpp)
- Server verification lifecycle: [`tools/server/server-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/tools/server/server-context.cpp)
- CUDA required-grouped planning: [`ggml/src/ggml-cuda/moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/moe-cache.cu)

Primary implementation commit: [`d659bcefa`](https://github.com/GenerelSchwerz/llama.cpp/commit/d659bcefa). Use the [upstream speculative guide](https://github.com/ggml-org/llama.cpp/blob/master/docs/speculative.md) for the algorithms themselves.

[Feature index](Feature-Index) - [drafting branch overview](MoE-Cache-Drafting)
