# `beellama/main`

[`beellama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/beellama/main) is the feature-rich BeeLlama lineage maintained in this fork. It is separate from `llama/main`; it is not simply `llama/main` with more flags.

Audited wiki baseline: `4b86269fdf` on 2026-09-03. Its BeeLlama ancestry currently diverges from newer upstream BeeLlama development after base `ba27edad2a`, so check the branch rather than assuming parity with the latest Anbeeld release.

## What it adds

- KVarN variance-normalized target KV quantization at 2, 3, 4, 5, 6, and 8 bits.
- Additional standard low-bit KV cache types.
- Independent K and V precision plus optional KVarN precision overrides for sliding-window attention.
- A compact exact F16/BF16 precision tail over quantized target KV.
- Pinned CPU KV, partial target/draft KV residency, recurrent-state placement, phase-aware workspace, and live-context workspace.
- MTP recurrent-plane caps and independent draft ubatch sizing.
- Upstream-format DFlash with an adaptive profit controller.
- Reasoning-loop protection and request-scoped realtime reasoning control.
- INI model presets for router-server mode.
- KLD comparison and opt-in KV/VMM memory instrumentation.
- A manifest-driven developer validation workflow for output, performance, memory, and profiler evidence.

The complete maintained source references are the branch's [feature guide](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/docs/beellama-features.md) and [argument reference](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/docs/beellama-args.md).

## Why it exists

At long context, KV storage can use more memory than the model's active compute. Standard low-bit caches reduce that allocation but can lose quality. KVarN uses variance normalization, per-head transforms, structured records, and an exact suffix to target a better quality/memory tradeoff. Precision tails extend the same recent-token idea to standard quantized caches.

The other controls address adjacent deployment costs: where KV and recurrent state live, how much workspace remains resident, whether speculative depth is profitable, and how a server handles repeated hidden reasoning.

## Expected results

The branch README contains a Qwen 3.6 27B, RTX 3090, 64K-context measurement ladder. In that one matrix:

- `kvarn5 / kvarn4` with a 1024-token tail used about 33.2 percent of the BF16 KV size and was the stated balanced default.
- `kvarn4 / kvarn3` with a 1024-token tail used about 27.0 percent of the BF16 KV size and was the smallest recommended tier.
- KVarN4 at 64K measured 1.176x the matched BF16 decode throughput with its intrinsic 128-token suffix and 1.168x with a 1024-token suffix.

Those are historical results for one model, GPU, build, and workload. Gemma 4 behaved differently because its sliding-window layers interact strongly with tail length. Use the tables as starting points, not promises.

Pinned CPU KV and capped MTP state primarily save memory. They can reduce speed by adding transfer or replay work. Phase-aware and live-context workspace reduce transient residency; they do not compress model weights.

## Compatibility and limits

- KVarN is target-context-only. Draft and auxiliary contexts use standard cache types.
- CUDA, HIP/ROCm, Vulkan, and CPU have native or bounded fallback coverage, but supported shapes and qualification differ by backend.
- Current CUDA KVarN builds require `GGML_CUDA_KVARN=ON`. Older NVIDIA architectures require the appropriate CUDA toolkit target and still need real-device qualification.
- Tensor-split KVarN/tail placement has explicit head-alignment requirements and fails closed when a component cannot be split safely.
- KVarN's exact suffix has a 128-token minimum. `--kv-tail-tokens 0` does not remove that intrinsic suffix.
- DFlash speed depends on acceptance and target/draft cost. The profit controller can reduce or disable unprofitable depth.

## Start here

```sh
git clone --branch beellama/main https://github.com/GenerelSchwerz/llama.cpp.git
cd llama.cpp
cmake -B build \
  -DGGML_CUDA=ON \
  -DGGML_CUDA_KVARN=ON \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 20
./build/bin/llama-server --help
```

Continue with [BeeLlama flags and 16 GB setup](BeeLlama-Main-Flags-and-16GB-Setup).

[Back to Home](Home)
