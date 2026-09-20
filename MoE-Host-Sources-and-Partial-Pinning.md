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

The flag requires `--moe-expert-cache-size N` with `N > 0`.

| Value | Result |
| ---: | --- |
| Omitted or `0` | Requests full pinning for the cold expert source. |
| Positive | Reserves mandatory staging, registers complete expert groups while space remains, and stages every other group. |

The budget includes direct expert registration, mandatory staging, and eligible auxiliary or predictor staging. It does not cap process RAM, VRAM, or cache slots.

The loader admits complete groups in model order. It never registers only part of a group. It rejects a budget that cannot reserve mandatory staging.

For performance, use the largest pinned budget the machine sustains reliably. More directly registered groups generally mean less pageable packing and staging. Do not begin with an arbitrary small budget unless the goal is only to diagnose whether bounded mode starts. Start near the complete expert-source size when RAM and commit headroom permit, reduce the value after CUDA out-of-memory or resource registration failures or system pressure, and compare nearby working values. A `source_budget_exhausted` admission means the configured budget was consumed, not that Windows rejected the allocation. Keep enough headroom for the OS, KV cache, context growth, and transient allocations.

The `CUDA_MoE_Cached model buffer size` startup line reports the complete host expert source. It is determined by the model tensors, not installed system RAM. The pinned budget includes mandatory staging in addition to registered sources, so matching that displayed size does not guarantee that every group fits in the budget.

Environment alias:

```text
LLAMA_ARG_MOE_EXPERT_CACHE_HOST_PINNED_MB=N
```

Library users set `llama_model_params::moe_expert_cache_host_pinned_size` in bytes.

## Choose a source mode

### Allocated source

Use `--load-mode none` for the performance baseline. The complete cold expert source occupies system RAM.

- Without a host budget, the loader requests full pinned backing.
- With a positive budget, direct groups use registered source memory and other groups use staging.
- `GGML_CUDA_NO_PINNED` disables pinned resources. Do not set it for partial pinning.

### Mapped source

Use `--load-mode mmap` only when you need file-backed placement. The same host budget can register complete mapped groups and stage the rest, but page faults and eviction can dominate.

### Lazy PLE

`--load-mode none --lazy-mode on` can keep ordinary expert weights allocated while Flash Next PLE remains lazy and file-backed. The host budget covers expert sources and staging, not the complete PLE table.

## Verify it

Add `--experimental-logs` for one request and check:

```text
moe-cache-host: limit=... source=... staging_reserved=... direct_groups=... total_groups=...
moe-cache: ... caches  hits=... misses=... evictions=...
moe-grouped-decode: registered=... covered=... calls=... fallback=...
moe-cache-phase: phase=... staging_tiles=... cpu_pack_mib=... cpu_pack_ms=... upload_errors=...
```

`direct_groups` counts groups that avoid CPU packing. `staging_tiles` and `cpu_pack_ms` show staged work. Require nonzero cache/grouped activity, coherent output, and zero grouped or upload errors before accepting a benchmark.

Source: [`moe-cache-host.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache-host.cu), [`moe-cache.cu`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/ggml/src/ggml-cuda/moe-cache.cu), and [`src/llama.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/src/llama.cpp).

[Flag reference](MoE-Cache-Flags-and-16GB-Setup) - [Windows setup](Windows-WDDM-Partial-Pinning) - [Diagnostics](MoE-Cache-Diagnostics) - [Notable runs](Notable-Runs)
