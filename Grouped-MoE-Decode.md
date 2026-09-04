# Grouped MoE decode

Grouped decode gives one routed FFN group a shared logical admission map across all of its physical expert banks. Instead of running independent cache decisions for gate, up, down, scales, and auxiliary tensors, the planner admits an expert slot once and prepares every slot-bound bank coherently.

> [!IMPORTANT]
> **CUDA REQUIRED:** Planning, device admission/remapping, mapped MMQ/MMVQ dispatch, and graph capture are CUDA-only.

## Eligibility

The fast path accepts certified target decode graphs with known row semantics, complete [candidate manifests](MoE-Candidate-Manifests), supported native CUDA kernels, and enough slots for the full set of routed experts in the group. It supports single-row decode and independent parallel one-token rows when the combined unique expert set fits.

The planner is layout-driven rather than model-name driven. Separate gate/up/down, fused gate-up/down, and ungated up/down layouts can publish a variable bank list; NVFP4 scale banks remain slot-bound; eligible small scalar banks can be permanently resident. Unsupported types, missing banks, mixed prompt/decode batches, active LoRA, stale manifests, tensor overrides, or insufficient slots decline to the established cached path on `moe-cache`.

The ungated two-bank path has exact legacy-vs-grouped direct, capture, replay, and dynamic-route coverage. See the [Nemotron NP1 result](Benchmark-Nemotron-3.5-Lightning-30B-A3B-Q4_K_M) for a profiled real-model run.

`moe-cache-drafting` can mark speculative work as required-grouped, in which case an unsupported plan fails closed rather than silently changing execution tier.

## Branch implementations

| Branch | Planning and resources | Dispatch |
| --- | --- | --- |
| `moe-cache` | [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache.cu), [`moe-cache.cuh`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache.cuh) | [`ggml-cuda.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/ggml-cuda.cu), [`mmq.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/mmq.cu) |
| `moe-cache-drafting` | [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/moe-cache.cu), [`moe-cache.cuh`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/moe-cache.cuh) | [`ggml-cuda.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/ggml-cuda.cu), [`mmq.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/mmq.cu) |

Design/review history: [PR 56](https://github.com/GenerelSchwerz/llama.cpp/pull/56).

[Feature index](Feature-Index) - [confirm the selected path](MoE-Cache-Flags-and-16GB-Setup#confirm-the-selected-path)
