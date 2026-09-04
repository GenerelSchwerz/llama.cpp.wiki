# MoE prefetch and overflow staging

The cached `mul_mat_id` path must remain correct when one operation references more unique experts than fit in its GPU slots. This feature divides the operation into bounded staging waves and overlaps eligible expert preparation with useful work.

> [!IMPORTANT]
> **CUDA REQUIRED:** Staging streams, events, mapped expert slabs, and their consumers are CUDA implementations.

## Mechanisms

- Same-layer sibling prefetch prepares related gate/up/down banks when routing is shared.
- Protected eviction prevents a slot still consumed by an in-flight kernel from being reused.
- Overflow staging splits an oversized unique-expert set into waves bounded by slot capacity.
- Cached experts are reused inside overflow work instead of recopied.
- Contiguous staging copies are coalesced where source and destination layout permits it.
- Copy/compute readiness uses CUDA events so the consumer waits for the exact prepared wave.

The wave size is derived from real slot and tensor geometry. It is not a model-name special case and does not change the selected MMQ/MMVQ arithmetic. If stream probes or event ordering fail, execution must fail or decline safely rather than consume partially prepared weights.

## Branch implementations

| Branch | Implementation |
| --- | --- |
| `moe-cache` | [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache.cu), [`mmid.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/mmid.cu), [`ggml-cuda.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/ggml-cuda.cu) |
| `moe-cache-drafting` | [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/moe-cache.cu), [`mmid.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/mmid.cu), [`ggml-cuda.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/ggml-cuda.cu) |

Development history includes [PR 42](https://github.com/GenerelSchwerz/llama.cpp/pull/42), [PR 44](https://github.com/GenerelSchwerz/llama.cpp/pull/44), [PR 45](https://github.com/GenerelSchwerz/llama.cpp/pull/45), [PR 46](https://github.com/GenerelSchwerz/llama.cpp/pull/46), and [PR 47](https://github.com/GenerelSchwerz/llama.cpp/pull/47). Some were stacked development PRs; current branch source is the final contract.

[Feature index](Feature-Index) - [Cached MoE prefill](Cached-MoE-Prefill)
