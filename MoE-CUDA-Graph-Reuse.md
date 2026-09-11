# MoE CUDA graph reuse

Grouped MoE execution captures and replays CUDA graphs only after the current graph has a complete, stable expert plan. The captured launch topology can then be reused across decode steps while slot admission and mapped expert addresses remain valid.

> [!IMPORTANT]
> **CUDA REQUIRED:** This page describes CUDA graph capture and replay. It does not apply to another backend's graph mechanism.

## Safety boundary

A graph key includes graph identity, execution namespace, row semantics, candidate generation, and relevant shape/capability state. Cache-plan coverage is certified before capture. LoRA changes, manifest replacement, ownership changes, failed admission, phase changes, and incompatible graph mutation invalidate or decline reuse.

The cache retains compatible backing across prompt/decode transitions so a prompt does not discard a useful decode graph unnecessarily. It also refreshes graph identity after mutation and orders sibling-prefetch reads before any slot can be repurposed.

Capture is an optimization, not a correctness requirement on stable `moe-cache`: an ineligible graph uses the established cached path. Required grouped speculative work on `moe-cache-drafting` fails closed if its required plan cannot be prepared.

## Opt-in decode boundary updates

`--decode-boundary-overlap`, disabled by default, permits compatible grouped graph changes to update the existing executable when capture coverage is complete and resource fingerprints and ownership still match. Captured F32 strided copies use the existing copy kernel so changing row counts can be updated. An update failure re-instantiates the executable; an invalid resource or execution contract takes the established fallback.

Use it with `--decode-overlap` to also overlap eligible CPU graph preparation with the preceding decode. The old graph description is destroyed after launching the new executable. Buffer growth still synchronizes. Without this option, the previous boundary behavior remains active.

Available on `moe-cache`, `moe-cache-drafting`, and `qwen4exp-mtp` through [9bae00957](https://github.com/GenerelSchwerz/llama.cpp/commit/9bae00957e34e6dc90b2185ff4e7805b7e62706c). See [decode boundary overlap](PLE-Prefetch-and-Decode-Overlap#decode-boundary-overlap) for enable/disable instructions, profiling limits, and the unresolved long-output parity difference.

## Branch implementations

| Branch | Capture integration | Plan/resource lifetime |
| --- | --- | --- |
| `moe-cache` | [`ggml-cuda.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/ggml-cuda.cu) | [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache.cu) |
| `moe-cache-drafting` | [`ggml-cuda.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/ggml-cuda.cu) | [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/moe-cache.cu) |

The architecture was reviewed in [PR 56](https://github.com/GenerelSchwerz/llama.cpp/pull/56). Drafting-specific multi-variant retention is documented separately at [Speculative MoE graph variants](Speculative-MoE-Graph-Variants).

[Feature index](Feature-Index)
