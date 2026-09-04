# CUDA VMM allocation telemetry

The BeeLlama validation line adds opt-in CUDA virtual-memory telemetry to `llama-bench`. It records live, mapped, and high-water CUDA VMM allocation state together with device, accelerator-host, and ordinary-host allocation classes. Its purpose is to distinguish a smaller logical reservation from memory that the CUDA driver has actually unmapped.

> [!IMPORTANT]
> **CUDA REQUIRED:** These counters describe CUDA VMM behavior. They are not a portable allocator metric and have no meaning for a non-CUDA build.

## Behavior

The telemetry remains dormant unless explicitly requested by the benchmark's `--kv-memory` reporting path. It does not change allocation, trimming, model arithmetic, or server behavior. Measurements should be taken at defined checkpoints because a reusable backend pool can retain mappings after one graph has released its logical allocation.

This is separate from [live-context workspace](Live-Context-Workspace): live-context sizing is a runtime allocation policy, while VMM telemetry is an observation tool used to prove whether physical device mappings followed the logical change.

## Implementation

- Benchmark reporting: [`tools/llama-bench/llama-bench.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/tools/llama-bench/llama-bench.cpp)
- CUDA allocation checkpoints: [`ggml/src/ggml-cuda/common.cuh`](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/ggml/src/ggml-cuda/common.cuh)
- Validation integration: [`scripts/feature_validation/telemetry.py`](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/scripts/feature_validation/telemetry.py)

This fork addition is currently published only on `beellama/main`. Review history: [PR 6](https://github.com/GenerelSchwerz/llama.cpp/pull/6) and the later decoupling work in [PR 19](https://github.com/GenerelSchwerz/llama.cpp/pull/19).

For ordinary CUDA build settings, use the [upstream build guide](https://github.com/ggml-org/llama.cpp/blob/master/docs/build.md#cuda).

[Feature index](Feature-Index)
