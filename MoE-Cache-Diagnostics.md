# MoE cache diagnostics

The MoE branches expose aggregate counters for cache residency, expert reuse, transfers, staging, grouped-plan coverage, graph reuse, mmap page residency, and failure paths. They are intended to explain a benchmark, not to change execution.

> [!IMPORTANT]
> **CUDA REQUIRED:** These diagnostics describe the CUDA MoE cache. `--experimental-logs` should be removed from ordinary production runs.

## Controls and reports

`--experimental-logs` enables detailed reports. Basic hit/miss/eviction summaries remain available without it. Important report families include:

- `moe-grouped-decode`: registered/covered groups, plan compiles/reuses, completed calls, host-staged calls, fallbacks, and errors.
- `moe-cache-phase`: prefill/decode operations, staging, route readback, L1/L2 activity, transfer bytes, and timing.
- `moe-cache-experts`: unique experts, reuse distance, and hot tensors.
- `moe-cache-l2` and `moe-cache-mm`: pinned-L2 effectiveness and sampled mmap page residency.

Counters are aggregate and reset at request timing or unload boundaries. Under parallel requests, do not interpret one printed block as exact attribution to the request that happened to trigger the print.

`covered > 0` and `calls > 0` prove grouped execution occurred. `covered=0` means the established cached path was used, not that the expert cache was disabled. Lower H2D bytes are not automatically better if another run did more CPU work or failed to process the same tokens.

## Branch implementations

| Branch | Backend counters | Server reporting |
| --- | --- | --- |
| `moe-cache` | [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache.cu) | [`tools/server/server-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/tools/server/server-context.cpp) |
| `moe-cache-drafting` | [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/ggml/src/ggml-cuda/moe-cache.cu) | [`tools/server/server-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/tools/server/server-context.cpp) |

[Feature index](Feature-Index) - [diagnostic interpretation](MoE-Cache-Flags-and-16GB-Setup#confirm-the-selected-path)
