# Atomic speculative verification

Target verification for one speculative decision must be observed as one logical span even when scheduler or server microbatch limits would normally split the tokens. This feature keeps that span atomic through request preparation, decode, and rollback accounting.

## Why it exists

Splitting a verification span at an arbitrary microbatch boundary can expose an intermediate recurrent/KV state that the speculative algorithm never defined as a committed boundary. It can also make acceptance, replay, or grouped row semantics disagree about which tokens belong to the same verification step.

The server marks and carries the span as one speculative unit, validates that the target context has sufficient batch/output capacity, and keeps rollback bookkeeping aligned with the complete span. It does not increase the configured draft depth or change acceptance sampling.

For grouped MoE execution, atomic spans also give the CUDA planner a coherent row-semantic certificate. If the complete required shape cannot be represented, the operation fails closed rather than being reinterpreted as independent decode rows.

> [!IMPORTANT]
> The server-side atomicity rule is generic speculative correctness work in this branch. Its grouped expert execution is CUDA-only.

## Implementation

- Speculative capacity resolution: [`common/speculative.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/common/speculative.cpp)
- Server batching and verification: [`tools/server/server-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/tools/server/server-context.cpp)
- Replay boundary: [`tools/server/server-speculative-replay.h`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/tools/server/server-speculative-replay.h)
- Tests: [`tools/server/tests/unit/test_speculative.py`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/tools/server/tests/unit/test_speculative.py)

Implementation commit: [`778633b38`](https://github.com/GenerelSchwerz/llama.cpp/commit/778633b38).

[Feature index](Feature-Index) - [Grouped MoE drafting](Grouped-MoE-Drafting)
