# MoE host sources and partial pinning

The CUDA expert cache copies cold expert slabs from host memory into GPU slots. Use one model-wide budget to control direct host registration and pinned staging.

> [!IMPORTANT]
> **CUDA REQUIRED:** Direct registration and staged expert transfers require an NVIDIA CUDA build.

> [!IMPORTANT]
> **WINDOWS USERS:** Follow [Windows WDDM setup](Windows-WDDM-Partial-Pinning). WDDM can reject full pinning even when ordinary RAM remains free.

## Set the budget

Use:

```text
--moe-expert-cache-host-pinned-mb N
```

The flag requires an enabled expert cache through either a positive slot count or `--moe-expert-cache-mib`.

| Value | Result |
| ---: | --- |
| Omitted or `0` | Requests full pinning for an allocated cold expert source. If that fails, reserves mandatory staging and automatically retains each complete expert-group registration that CUDA accepts. |
| Positive | Reserves mandatory staging, registers complete expert groups while space remains, and stages every other group. |

The budget includes direct expert registration, mandatory staging, and eligible auxiliary or predictor staging. It does not cap process RAM, VRAM, or cache slots.

The loader admits complete groups in model order. It never keeps only part of a group registered. In automatic mode, it holds the mandatory staging allocation while it probes source registration so direct groups cannot consume the memory needed for fallback. A CUDA rejection stops that group from becoming direct, but does not make the load fail; the group remains pageable and uses staging. A positive budget that cannot reserve mandatory staging is rejected.

For allocated sources, start with the default automatic mode. It discovers the usable CUDA host-registration ceiling for that load without estimating it from installed RAM. More directly registered groups generally mean less pageable packing and staging. Use a positive value when you need a deterministic hard cap, extra headroom, or a workaround for a driver-specific stability boundary. A `source_budget_exhausted` admission applies to a configured positive budget and means that budget was consumed, not that Windows rejected the allocation. Keep enough headroom for the OS, KV cache, context growth, and transient allocations.

The `CUDA_MoE_Cached model buffer size` startup line reports the complete host expert source. It is determined by the model tensors, not installed system RAM. The pinned budget includes mandatory staging in addition to registered sources, so matching that displayed size does not guarantee that every group fits in the budget.

Environment alias:

```text
LLAMA_ARG_MOE_EXPERT_CACHE_HOST_PINNED_MB=N
```

Library users set `llama_model_params::moe_expert_cache_host_pinned_size` in bytes.

A positive CLI budget now prints its MiB and byte values at info level during startup. Use that line to catch unit or wrapper mistakes before model loading proceeds.

## Choose a source mode

### Allocated source

Use `--load-mode none` for the performance baseline. The complete cold expert source occupies system RAM.

- Without a host budget, the loader requests full pinned backing.
- If full pinning fails, it uses pageable backing, reserves staging, and attempts complete expert groups in model order, retaining each registration that CUDA accepts.
- With a positive budget, direct groups use registered source memory and other groups use staging.
- `GGML_CUDA_NO_PINNED` disables full pinning, automatic registration, and pinned staging. Do not set it for partial pinning.

### Mapped source

Use `--load-mode mmap` only when you need file-backed placement. Automatic maximization does not register mapped source groups. A positive host budget can register complete mapped groups and stage the rest, but page faults and eviction can dominate.

### Lazy PLE

`--load-mode none --lazy-mode on` can keep ordinary expert weights allocated while Flash Next PLE remains lazy and file-backed. The host budget covers expert sources and staging, not the complete PLE table.

## Verify it

Add `--experimental-logs` for one request and check:

```text
moe-cache-host: device=... pageable_sources=... staging_reserved=... limit=... auto_direct_groups=... auto_total_groups=...
moe-cache-host: limit=... source=... staging_reserved=... direct_groups=... total_groups=...
moe-cache: ... caches  hits=... misses=... evictions=...
moe-grouped-decode: registered=... covered=... calls=... fallback=...
moe-cache-phase: phase=... staging_tiles=... cpu_pack_mib=... cpu_pack_ms=... upload_errors=...
```

`auto_direct_groups` reports direct coverage after automatic allocated-source fallback. `direct_groups` reports direct coverage for a positive budget. `staging_tiles` and `cpu_pack_ms` show staged work. Require nonzero cache/grouped activity, coherent output, and zero grouped or upload errors before accepting a benchmark.

The automatic fallback has focused Linux CUDA coverage for exact output, graph capture, replay, and source-registration reuse. Native Windows/WDDM behavior still needs validation on affected systems.

Source: [`moe-cache-host.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache-host.cu), [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache.cu), and [`src/llama.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/src/llama.cpp).

[Flag reference](MoE-Cache-Flags-and-16GB-Setup) - [Windows setup](Windows-WDDM-Partial-Pinning) - [Diagnostics](MoE-Cache-Diagnostics) - [Notable runs](Notable-Runs)
