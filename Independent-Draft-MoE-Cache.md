# Independent draft MoE cache

A separately loaded MoE draft model can use a different expert-cache slot count from the target. This avoids forcing a small draft model to reserve the target's large cache and avoids forcing a large target to use the draft's smaller budget.

> [!IMPORTANT]
> **CUDA REQUIRED:** Both target and draft expert caches are CUDA allocations.

Cached target and separate draft expert sources must use non-mmap loading. Set `--load-mode none` explicitly and follow the [drafting source-mode requirement](MoE-Cache-Drafting-Flags-and-16GB-Setup). Integrated MTP has the same requirement.

## Control

`--spec-draft-moe-expert-cache-size N` sets slots per cached expert tensor for the separate draft model. If omitted, the draft inherits `--moe-expert-cache-size`. An explicit zero disables caching for the draft only. Integrated MTP uses target weights and therefore uses the target cache rather than allocating this independent draft pool.

Target and draft pools are additive with model weights, KV, recurrent state, workspace, staging, and CUDA graph resources. The best default for a small draft model that fits entirely in VRAM is usually a zero draft cache with normal full-GPU placement.

The option does not select a draft model and does not alter target cache slots. Normal draft-model loading options remain documented upstream.

## Implementation

- CLI and environment parsing: [`common/arg.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/common/arg.cpp)
- Separate draft model parameters: [`common/common.h`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/common/common.h)
- Model construction: [`common/speculative.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/common/speculative.cpp)
- Parser coverage: [`tests/test-arg-parser.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/tests/test-arg-parser.cpp)

This feature exists only on `moe-cache-drafting` at the audited tips. Implementation commit: [`e3371bf74`](https://github.com/GenerelSchwerz/llama.cpp/commit/e3371bf74).

[Feature index](Feature-Index) - [drafting flags](MoE-Cache-Drafting-Flags-and-16GB-Setup)
