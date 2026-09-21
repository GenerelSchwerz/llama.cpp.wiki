# CUDA MoE expert cache

The CUDA MoE expert cache keeps a configurable working set of routed expert-weight slabs in GPU memory and transfers cold experts from host memory on demand. It targets models whose complete expert weights exceed VRAM but whose routed working set is much smaller.

> [!IMPORTANT]
> **CUDA REQUIRED:** The NVIDIA CUDA backend implements this cache. Use normal llama.cpp placement on other backends.

> [!IMPORTANT]
> **WINDOWS USERS:** Read [Windows WDDM partial-pinning setup](Windows-WDDM-Partial-Pinning) before choosing a cache or host budget. WDDM can reject full pinning even when the model fits ordinary system RAM.

## Control and placement

`--moe-expert-cache-size N` allocates `N` slots per cached expert tensor on its owning CUDA device. `--moe-expert-cache-mib MiB[,MiB,...]` instead derives the largest owner-local slot count that fits one broadcast budget or one budget per selected device. The two modes are mutually exclusive. Zero slots with no byte budget disables the cache and restores normal placement.

The loader recognizes routed `ffn_up`, `ffn_down`, `ffn_gate`, fused `ffn_gate_up`, and chunk-expert weights. Shared experts, dense FFNs, and unrelated tensors keep normal placement. Without a layer selector, cache placement keeps its legacy precedence over matching CPU-MoE and tensor-buffer controls. With `--moe-expert-cache-layers N[,N-M,...]`, explicit tensor and CPU placement runs first, then the cache claims complete routed groups in the selected zero-based layers. A partial selected group or a selected layer without a routed group fails loading.

VRAM scales with each owner's slot count, expert slab strides, selected groups, planner state, debug counters, early-router workspace, and auxiliary storage. The loader queries the CUDA backend for fixed and per-slot sizes. Automatic fit uses that breakdown and a positive host-pinned budget's mandatory staging. Runtime aliasing can make auxiliary use lower than the conservative estimate.

Library users set `llama_model_params::moe_expert_cache_slots`, or provide `moe_expert_cache_byte_budgets` in bytes. They can also provide inclusive `moe_expert_cache_layer_ranges`. The model copies both borrowed arrays during construction.

The cache has two execution tiers: certified graphs may use [grouped MoE decode](Grouped-MoE-Decode), while other valid cache workloads use the established cached `mul_mat_id` path. A grouped decline does not mean the cache is disabled.

## Branch implementations

| Branch | Loader/API | CUDA implementation |
| --- | --- | --- |
| `moe-cache` | [`src/llama-model.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/src/llama-model.cpp), [`include/llama.h`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/include/llama.h) | [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache.cu), [`ggml-cuda.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/ggml-cuda.cu) |

The broad grouped architecture was reviewed in [PR 56](https://github.com/GenerelSchwerz/llama.cpp/pull/56). The direct source above is authoritative for the promoted `moe-cache` branch.

[Feature index](Feature-Index) - [flags and 16 GB setup](MoE-Cache-Flags-and-16GB-Setup)
