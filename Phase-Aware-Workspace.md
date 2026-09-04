# Phase-aware workspace

Prompt processing and token generation usually need different compute-buffer shapes. Without phase-aware allocation, target and MTP schedulers can retain reservations sized for their largest observed prompt geometry even while later generation uses much smaller batches. This feature changes the lifetime of transient compute backing so compatible sequential contexts share the maximum active requirement instead of summing independent peaks.

## Control and lifecycle

Enable it with `--phase-aware-workspace`. The default is off. At a phase boundary, each participating scheduler publishes its exact per-buffer-type allocation plan. Growth happens immediately. Shrink waits until every active member has published for the new epoch, preventing one context from releasing storage still referenced by another. Generation changes invalidate captured addresses, and a later prompt regrows the prompt reservation.

The feature does not change model weights, KV capacity, cache precision, recurrent-state size, sampling, or physical ubatch. It can be combined with [live-context workspace](Live-Context-Workspace): phase-aware sizing chooses the active token geometry, while live-context sizing bounds attention by the live KV extent.

> [!NOTE]
> **Backend scope:** The shared/resizable allocator contract is backend-generic. Actual physical memory return depends on the backend allocator. Do not equate a smaller logical reservation with an identical drop in driver-reported VRAM on every backend.

## Branch implementations

| Branch | Implementation |
| --- | --- |
| `beellama/main` | [`src/llama-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/src/llama-context.cpp), [`ggml/src/ggml-alloc.c`](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/ggml/src/ggml-alloc.c) |
| `llama/main` | [`src/llama-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/llama/main/src/llama-context.cpp), [`ggml/src/ggml-alloc.c`](https://github.com/GenerelSchwerz/llama.cpp/blob/llama/main/ggml/src/ggml-alloc.c) |
| `llama/dev` | [`src/llama-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/llama/dev/src/llama-context.cpp), [`ggml/src/ggml-alloc.c`](https://github.com/GenerelSchwerz/llama.cpp/blob/llama/dev/ggml/src/ggml-alloc.c) |
| `moe-cache` | [`src/llama-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/src/llama-context.cpp), [`ggml/src/ggml-alloc.c`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-alloc.c) |
| `moe-cache-drafting` | [`src/llama-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/src/llama-context.cpp), [`ggml/src/ggml-alloc.c`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-alloc.c) |

Design history: [PR 36, share target and MTP phase workspaces](https://github.com/GenerelSchwerz/llama.cpp/pull/36).

[Feature index](Feature-Index) - [16 GB setup](Llama-Main-Flags-and-16GB-Setup)
