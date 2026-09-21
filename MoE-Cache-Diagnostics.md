# MoE cache diagnostics

Use the cache reports to prove which path ran and where it spent time.

> [!IMPORTANT]
> **CUDA REQUIRED:** These reports describe the CUDA MoE cache. Remove `--experimental-logs` from normal production runs.

## Controls and reports

Add `--experimental-logs` for detailed reports. Basic hit/miss/eviction summaries print without it.

- `moe-grouped-decode`: registered/covered groups, plan compiles/reuses, completed calls, host-staged calls, fallbacks, and errors.
- `moe-cache-phase`: prefill/decode operations, staging, route readback, cache activity, transfer bytes, and timing.
- `moe-cache-experts`: unique experts, reuse distance, and hot tensors.
- `moe-cache-host`: host budget, directly registered complete groups, and reserved staging.
- `moe-cache-mm`: sampled mmap page residency when mapped sources are used.
- `moe-grouped-owner`: owner, device, execution domain, dispatch, refill, source-byte, reset, occupancy, and allocation counters.
- `moe-grouped-paths`: grouped and legacy dispatch by main, separate-draft, and MTP domain, plus device-planner route, hit, and miss totals.
- `moe-grouped-resources`: payload capacity/allocation, slot and fixed auxiliary storage, planner metadata, and live host staging.
- `moe-grouped-prefetch`: early-router proposed, copied, used, wrong, late, dropped, and demand-materialized bytes.

Counters aggregate across the process and reset at request-timing or unload boundaries. Under parallel load, one block does not belong exclusively to the request that triggered it.

`covered > 0` and `calls > 0` prove grouped execution. `covered=0` means the cache used its established path. Main, separate-draft, and MTP dispatch counts now identify the context owner directly.

Treat refill and source-byte fields as interval counters. Treat populated slots and payload as a point-in-time sample; `0/0` on folded or retired telemetry does not prove that an active cache was empty. `h2d_bytes` counts gathered miss-bank payload and can differ from physical host-to-device traffic. Grouped-host-staged hit, miss, eviction, and transfer totals remain authoritative in `moe-cache-phase`; the grouped route counters describe the device planner. Compare bytes only across runs that process the same tokens and equivalent CPU work.

The extra device counters and invalidation bitmap exist only while `--experimental-logs` is enabled. Remove the flag from normal production runs.

## Branch implementations

| Branch | Backend counters | Server reporting |
| --- | --- | --- |
| `moe-cache` | [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache.cu) | [`tools/server/server-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/tools/server/server-context.cpp) |

[Feature index](Feature-Index) - [diagnostic interpretation](MoE-Cache-Flags-and-16GB-Setup#verify-the-path)
