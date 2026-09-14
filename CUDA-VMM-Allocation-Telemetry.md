# CUDA VMM allocation telemetry

BeeLlama's validation path can report live, mapped, and high-water CUDA VMM allocation from `llama-bench`. Use it to distinguish smaller logical reservations from pages the driver actually unmapped.

> [!IMPORTANT]
> **CUDA REQUIRED:** These counters describe CUDA VMM behavior. They are not a portable allocator metric and have no meaning for a non-CUDA build.

## Behavior

Request it through `llama-bench --kv-memory`. It never changes allocation or arithmetic. Measure at defined checkpoints because backend pools can retain mappings after logical release.

This is separate from [live-context workspace](Live-Context-Workspace): live-context sizing is a runtime allocation policy, while VMM telemetry is an observation tool used to prove whether physical device mappings followed the logical change.

## Implementation

- Benchmark reporting: [`tools/llama-bench/llama-bench.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/tools/llama-bench/llama-bench.cpp)
- CUDA allocation checkpoints: [`ggml/src/ggml-cuda/common.cuh`](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/ggml/src/ggml-cuda/common.cuh)
- Validation integration: [`scripts/feature_validation/telemetry.py`](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/scripts/feature_validation/telemetry.py)

This fork addition is currently published only on `beellama/main`. Review history: [PR 6](https://github.com/GenerelSchwerz/llama.cpp/pull/6) and the later decoupling work in [PR 19](https://github.com/GenerelSchwerz/llama.cpp/pull/19).

For ordinary CUDA build settings, use the [upstream build guide](https://github.com/ggml-org/llama.cpp/blob/master/docs/build.md#cuda).

[Feature index](Feature-Index)
