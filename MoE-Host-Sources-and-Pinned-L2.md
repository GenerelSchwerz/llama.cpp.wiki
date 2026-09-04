# MoE host sources and pinned L2

Cold expert slabs can come from fully loaded host memory or directly from a memory-mapped GGUF. These source modes have different residency and transfer behavior, so the cache treats them explicitly.

> [!IMPORTANT]
> **CUDA REQUIRED:** The destination expert cache and the optional pinned-host L2 are CUDA features.

## Non-mmap and mmap sources

With `--load-mode none`, cold experts are loaded into host memory. The cache requests pinned host allocation where possible and falls back to ordinary CPU memory if pinning fails or `GGML_CUDA_NO_PINNED` is set. This is the preferred performance baseline when the complete source fits system RAM.

With `--load-mode mmap`, misses read from file-backed mappings. The operating system page cache may make those pages resident without counting them as anonymous process memory, and storage faults can dominate even when PCIe transfer time looks small.

`--moe-expert-cache-l2-pinned-mb N` adds a process-wide pinned-host LRU only for mmap expert sources. Its total byte budget is divided among eligible registered banks. It requires the main GPU cache and disables itself if pinned allocation fails. It is not additional GPU slots and cannot make cold storage latency disappear.

The L2/debug settings are latched by an existing CUDA backend context when cache resources are first acquired. Embedders should set them before first inference.

## Branch implementations

| Branch | Implementation |
| --- | --- |
| `moe-cache` | [`ggml/src/ggml-cuda/moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache.cu), [`src/llama-model-loader.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/src/llama-model-loader.cpp) |
| `moe-cache-drafting` | [`ggml/src/ggml-cuda/moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/moe-cache.cu), [`src/llama-model-loader.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/src/llama-model-loader.cpp) |

Use [MoE cache diagnostics](MoE-Cache-Diagnostics) to distinguish GPU-cache misses, L2 hits, page residency, and H2D traffic. Do not infer process residency from a desktop monitor's `used` value alone.

[Feature index](Feature-Index) - [mmap setup](MoE-Cache-Flags-and-16GB-Setup#memory-mapped-source)
