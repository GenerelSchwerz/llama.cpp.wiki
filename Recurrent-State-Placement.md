# Independent recurrent-state placement

Hybrid models can contain both an attention KV history and fixed-size recurrent R/S state. This feature allows those two allocations to use different placement policies. A typical low-VRAM setup keeps the growing attention history in host memory while retaining the fixed recurrent state on the accelerator.

## Control

`--recurrent-state-offload` keeps supported recurrent state offloaded even when `--no-kv-offload` places attention KV on the host. The default is off, preserving the coarser inherited placement behavior.

This option does not shrink recurrent state and does not alter its precision. With MTP, rollback planes multiply the recurrent-state allocation; use [capped MTP recurrent planes](Capped-MTP-Recurrent-Planes) only when that separate allocation becomes material.

> [!NOTE]
> **Backend scope:** The policy is backend-capability driven, not CUDA-only. It affects hybrid models with recurrent memory; it has no useful allocation to change for a pure transformer.

## Branch implementations

| Branch | Implementation |
| --- | --- |
| `beellama/main` | [`src/llama-memory-hybrid.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/src/llama-memory-hybrid.cpp), [`src/llama-model.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/src/llama-model.cpp) |
| `llama/main` | [`src/llama-memory-hybrid.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/llama/main/src/llama-memory-hybrid.cpp), [`src/llama-model.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/llama/main/src/llama-model.cpp) |
| `llama/dev` | [`src/llama-memory-hybrid.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/llama/dev/src/llama-memory-hybrid.cpp), [`src/llama-model.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/llama/dev/src/llama-model.cpp) |
| `moe-cache` | [`src/llama-memory-hybrid.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/src/llama-memory-hybrid.cpp), [`src/llama-model.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/src/llama-model.cpp) |
| `moe-cache-drafting` | [`src/llama-memory-hybrid.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/src/llama-memory-hybrid.cpp), [`src/llama-model.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/src/llama-model.cpp) |

Design history: [PR 25](https://github.com/GenerelSchwerz/llama.cpp/pull/25). That PR introduced the placement separation together with pinned host KV because both require storage and execution policy to be resolved independently.

[Feature index](Feature-Index) - [Pinned host KV](Pinned-Host-KV)
