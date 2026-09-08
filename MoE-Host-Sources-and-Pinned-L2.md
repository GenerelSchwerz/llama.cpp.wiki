# MoE host sources and pinned L2

Cold expert slabs can come from fully loaded host memory or directly from a memory-mapped GGUF. These source modes have different residency and transfer behavior, so the cache treats them explicitly.

> [!IMPORTANT]
> **CUDA REQUIRED:** The destination expert cache and the optional pinned-host L2 are CUDA features.

> [!IMPORTANT]
> **KEEP `--load-mode none` UNLESS MMAP IS REQUIRED:** Non-mmap sources keep grouped decode available. mmap sources use the slower established cached decode implementation. The pinned L2 is an mmap-only mitigation for repeated source misses; it does not restore grouped decode.

> [!IMPORTANT]
> **MOE-CACHE DRAFTING REQUIRES NON-MMAP SOURCES:** Set `--load-mode none` explicitly when using an expert cache with speculative decoding. The mmap fallback described here applies only with speculation disabled (`--spec-type none`). MTP, separate-model drafting, and n-gram target verification require grouped execution and cannot use that fallback. Pinned L2 does not change this requirement.

## Non-mmap and mmap sources

With `--load-mode none`, cold experts are loaded into host memory. The cache requests pinned host allocation where possible and falls back to ordinary CPU memory if pinning fails or `GGML_CUDA_NO_PINNED` is set. This is the recommended setup when the complete source fits system RAM because grouped decode remains available when the graph and cache geometry qualify.

With `--load-mode mmap`, misses read from file-backed mappings. This source mode cannot use grouped decode and falls back to the slower established cached decode implementation. The operating system page cache may make those pages resident without counting them as anonymous process memory, and storage faults can dominate even when PCIe transfer time looks small. Use mmap only when the complete source cannot fit in system RAM.

`--moe-expert-cache-l2-pinned-mb N` adds a process-wide pinned-host LRU only for mmap expert sources. Its total byte budget is divided among eligible registered banks. It requires the main GPU cache and disables itself if pinned allocation fails. It is not additional GPU slots, cannot make cold storage latency disappear, and cannot restore grouped decode. Leave it disabled with `--load-mode none`; consider it only after mmap miss diagnostics show repeat access that the L2 can help.

The L2/debug settings are latched by an existing CUDA backend context when cache resources are first acquired. Embedders should set them before first inference.

## Lazy PLE is not whole-model mmap

The current loader supports `--load-mode none --lazy-mode on`. It creates file mappings for lazy reads while loading the ordinary model tensors through their normal non-mmap path. Flash Next can therefore keep cold experts in host memory, run grouped expert decode, and read its large PLE/ngram table on demand. A virtual file mapping does not make every mapped page resident. The pinned expert L2 does not cache that separate PLE table.

See the [public Flash Next result](Notable-Runs) for the exact source revision, model, launch, and measured memory. Use [upstream llama.cpp documentation](https://github.com/ggml-org/llama.cpp) for general lazy-loading usage; do not assume that an arbitrary expert tensor can use the lazy-table mechanism.

## Branch implementations

| Branch | Implementation |
| --- | --- |
| `moe-cache` | [`ggml/src/ggml-cuda/moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache.cu), [`src/llama-model-loader.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/src/llama-model-loader.cpp) |
| `moe-cache-drafting` | [`ggml/src/ggml-cuda/moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/moe-cache.cu), [`src/llama-model-loader.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/src/llama-model-loader.cpp) |

Use [MoE cache diagnostics](MoE-Cache-Diagnostics) to distinguish GPU-cache misses, L2 hits, page residency, and H2D traffic. Do not infer process residency from a desktop monitor's `used` value alone.

[Feature index](Feature-Index) - [mmap setup](MoE-Cache-Flags-and-16GB-Setup#memory-mapped-source)
