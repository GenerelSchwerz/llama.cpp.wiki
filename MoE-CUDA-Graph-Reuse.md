# MoE CUDA graph reuse

Grouped MoE execution captures and replays CUDA graphs only after the current graph has a complete, stable expert plan. The captured launch topology can then be reused across decode steps while slot admission and mapped expert addresses remain valid.

> [!IMPORTANT]
> **CUDA REQUIRED:** This page describes CUDA graph capture and replay. It does not apply to another backend's graph mechanism.

## Safety boundary

A graph key includes graph identity, execution namespace, row semantics, candidate generation, and relevant shape/capability state. Cache-plan coverage is certified before capture. LoRA changes, manifest replacement, ownership changes, failed admission, phase changes, and graph mutation invalidate or decline reuse.

The cache retains compatible backing across prompt/decode transitions so a prompt does not discard a useful decode graph unnecessarily. It also refreshes graph identity after mutation and orders sibling-prefetch reads before any slot can be repurposed.

Capture is an optimization, not a correctness requirement on stable `moe-cache`: an ineligible graph uses the established cached path. Required grouped speculative work on `moe-cache-drafting` fails closed if its required plan cannot be prepared.

## Branch implementations

| Branch | Capture integration | Plan/resource lifetime |
| --- | --- | --- |
| `moe-cache` | [`ggml-cuda.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/ggml-cuda.cu) | [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache.cu) |
| `moe-cache-drafting` | [`ggml-cuda.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/ggml-cuda.cu) | [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/moe-cache.cu) |

The architecture was reviewed in [PR 56](https://github.com/GenerelSchwerz/llama.cpp/pull/56). Drafting-specific multi-variant retention is documented separately at [Speculative MoE graph variants](Speculative-MoE-Graph-Variants).

[Feature index](Feature-Index)
