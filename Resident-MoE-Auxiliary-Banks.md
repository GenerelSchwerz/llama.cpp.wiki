# Resident MoE auxiliary banks

A routed expert group can contain small scalar or bias banks in addition to the large expert matrices. Repeatedly admitting and copying a tiny bank can cost more control overhead than permanently retaining it. This feature classifies eligible auxiliaries by role, layout, and byte budget.

> [!IMPORTANT]
> **CUDA REQUIRED:** Auxiliary residency is part of the CUDA MoE cache.

## Policy

Eligible small contiguous F32 expert biases can remain resident under a fixed 32 MiB candidate-table budget. The policy is generic to bank role and bytes, not a model name. Large quantization block scales and any bank whose contents vary by expert remain slot-bound so their slot index stays coherent with the weight bank.

The manifest must prove the bank's role, shape, ownership, and indexing. Original-direct down scales, fused NVFP4 scales, and output bias witnesses therefore have explicit validation rather than being treated as arbitrary small tensors.

Permanent auxiliary residency consumes extra VRAM outside the simple slot-pool estimate, but can reduce prefill control traffic and repeated small copies. If the candidate does not meet the policy, it remains a normal slot-bound or uncached bank.

## Branch implementations

| Branch | Manifest/placement | CUDA use |
| --- | --- | --- |
| `moe-cache` | [`src/llama-model.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/src/llama-model.cpp) | [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache.cu) |
| `moe-cache-drafting` | [`src/llama-model.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/src/llama-model.cpp) | [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/moe-cache.cu) |

Key implementation commit: [`de51ad1c6`](https://github.com/GenerelSchwerz/llama.cpp/commit/de51ad1c6).

[Feature index](Feature-Index) - [MoE candidate manifests](MoE-Candidate-Manifests)
