# `moe-cache` flags and setup

Find the public CLI flags on the current `moe-cache` branch below. The branch also inherits the [`llama/dev` flags](Llama-Dev-Flags-and-16GB-Setup) and [`llama/main` flags](Llama-Main-Flags-and-16GB-Setup).

> [!IMPORTANT]
> **CUDA REQUIRED:** The expert cache requires an NVIDIA GPU and a build made with `-DGGML_CUDA=ON`.

> [!IMPORTANT]
> **WINDOWS USERS:** Follow [Windows WDDM partial-pinning setup](Windows-WDDM-Partial-Pinning). Build the fork yourself or use a matched fork executable and DLL set. Do not mix these DLLs with upstream binaries.

## Public flags

| Flag | Default | What it does | How to disable it |
| --- | --- | --- | --- |
| `--moe-expert-cache-size N` | `0` | Allocates `N` GPU slots for each cached expert tensor. Without a layer selector, the cache keeps legacy precedence over matching CPU-MoE and tensor overrides. Use at least as many slots as one routed group needs. | Set `0` or omit it. |
| `--moe-expert-cache-mib MiB[,MiB,...]` | Absent | Derives the largest cache slot count that fits each selected CUDA device. One value broadcasts; otherwise provide one value per selected device in device order. It conflicts with a positive cache size. | Omit it and leave cache size at `0`. |
| `--moe-expert-cache-layers N[,N-M,...]` | Absent | Limits caching to complete routed expert groups in selected zero-based layers. Explicit tensor and CPU placement keeps precedence in this mode. | Omit it to cache all matching routed groups. |
| `--moe-expert-cache-host-pinned-mb N` | `0` MiB | Limits pinned expert-source memory and staging across the model. A positive budget reserves staging first, registers complete expert groups while space remains, and stages every other group. It requires an enabled expert cache. This flag does not limit total RAM or VRAM. | Set `0` or omit it to try full pinning, then automatic complete-group registration after pageable fallback. |
| `--moe-early-router` | Off | Predicts the next layer's routed experts and prepacks eligible adjacent pageable groups when host budget remains. The lookahead is fixed at one layer. | Omit it. |
| `--spec-draft-moe-expert-cache-size N` | `0` | Sets a separate cache size for a separately loaded draft model. Integrated MTP uses the target cache. | Set `0` or omit it. |
| `--spec-draft-moe-expert-cache-mib MiB[,MiB,...]` | Absent | Separate-draft equivalent of the target per-device MiB budget. It conflicts with a positive draft cache size. | Omit it and leave draft cache size at `0`. |
| `--spec-draft-moe-expert-cache-layers N[,N-M,...]` | Absent | Limits a separately loaded draft model's cache to selected zero-based layers. | Omit it to select all matching draft groups. |
| `--experimental-logs` | Off | Prints detailed cache, host-source, staging, grouped-execution, transfer, graph, and page-residency counters. | Omit it. |
| `--ple-prefetch` | Off | Advises lazy-backed CPU row pages before `GET_ROWS`. It works only for supported lazy tensors. Linux has measurements; native Windows performance remains unverified. It does not require the expert cache or CUDA. | Omit it or set its environment variable to `0`. |
| `--decode-overlap` | Off | Queues eligible CUDA decode work while the CPU processes the previous result. Target-only decode needs compatible backend sampling. The flag also covers the first eligible MTP draft step and supported Flash Next staged inputs. | Omit it or set its environment variable to `0`. |
| `--decode-boundary-overlap` | Off | Lets eligible CUDA contexts prepare the next decode boundary and update reusable graphs while prior GPU work runs. Use it with `--decode-overlap`. Unsupported cases keep the synchronized path. | Omit it or set its environment variable to `0`. |

Environment aliases:

| CLI flag | Environment variable |
| --- | --- |
| `--moe-expert-cache-size` | `LLAMA_ARG_MOE_EXPERT_CACHE_SIZE` |
| `--moe-expert-cache-mib` | `LLAMA_ARG_MOE_EXPERT_CACHE_MIB` |
| `--moe-expert-cache-layers` | `LLAMA_ARG_MOE_EXPERT_CACHE_LAYERS` |
| `--moe-expert-cache-host-pinned-mb` | `LLAMA_ARG_MOE_EXPERT_CACHE_HOST_PINNED_MB` |
| `--moe-early-router` | `LLAMA_ARG_MOE_EARLY_ROUTER` |
| `--spec-draft-moe-expert-cache-size` | `LLAMA_ARG_SPEC_DRAFT_MOE_EXPERT_CACHE_SIZE` |
| `--spec-draft-moe-expert-cache-mib` | `LLAMA_ARG_SPEC_DRAFT_MOE_EXPERT_CACHE_MIB` |
| `--spec-draft-moe-expert-cache-layers` | `LLAMA_ARG_SPEC_DRAFT_MOE_EXPERT_CACHE_LAYERS` |
| `--ple-prefetch` | `LLAMA_ARG_PLE_PREFETCH` |
| `--decode-overlap` | `LLAMA_ARG_DECODE_OVERLAP` |
| `--decode-boundary-overlap` | `LLAMA_ARG_DECODE_BOUNDARY_OVERLAP` |
| `--experimental-logs` | None |

Read [PLE prefetch and decode overlap](PLE-Prefetch-and-Decode-Overlap) before enabling the three overlap and prefetch flags.

## Expert policy environment variables

These process-wide controls do not have a public CLI equivalent:

| Variable | Default | What it does |
| --- | --- | --- |
| `GGML_CUDA_MOE_FREQUENCY` | `1` | Uses decaying-frequency eviction with LRU tie-breaking. Set `0` to use LRU. Restart the server after changing it. |

The legacy `GGML_CUDA_MOE_EARLY_ROUTER=1` setting remains accepted for compatibility. New launches should use `--moe-early-router`. Clear obsolete `GGML_CUDA_MOE_EARLY_ROUTER_*` variables before testing.

## Loading and memory flags

These inherited flags matter when you size the cache:

| Flag | Use |
| --- | --- |
| `-fit off` | Keeps manual placement fixed for reproducible tuning. Automatic fit now includes backend-reported cache device allocations and positive host-budget staging. |
| `--load-mode none` | Recommended performance baseline. Loads the ordinary cold expert source into allocated RAM. Use either full pinning or a positive host-pinning budget. |
| `--load-mode mmap` | Keeps the source file-backed. Page faults and page eviction can dominate. Use it only when you need a mapped source. |
| `--lazy-mode on` | Leaves model-marked tensors such as Flash Next PLE lazy. It does not make the entire model mmap-backed. |
| `--phase-aware-workspace` | Releases eligible prompt-only workspace before decode. |
| `--live-context-workspace` | Sizes supported attention workspace from the live padded KV extent instead of the full allocation. |
| `--backend-sampling` | Enables the compatible target-only path used by `--decode-overlap`. Do not combine it with a finite reasoning-budget sampler. |

## Start on a 16 GB GPU

Use this target-only baseline first:

The baseline omits fixed CPU thread and affinity controls. Tune `-t`, `-tb`, CPU masks, polling, priority, and NUMA for your host. Retune `-c`, `-b`, `-ub`, `-np`, GPU placement, KV types, cache size, and host-pinned budget for the actual model and memory limits.

```sh
./build/bin/llama-server \
  --model /path/to/model.gguf \
  --host 127.0.0.1 --port 8080 \
  -ngl all -fit off \
  -c 65536 -b 8192 -ub 512 -np 1 \
  -fa on -ctk q8_0 -ctv q8_0 -kvo \
  --load-mode none \
  --moe-expert-cache-size 32 \
  --cache-ram 0 --jinja
```

Then:

1. Confirm coherent output and inspect loaded and peak VRAM.
2. Keep 1 to 2 GiB of VRAM free for workspace and request variation.
3. Raise the cache in small steps when decode misses dominate.
4. Raise `-ub` only when prefill needs it and the larger workspace fits.
5. Add overlap, prefetch, or drafting one feature at a time.

For `-np 4`, start with `--moe-expert-cache-size 48` only if it leaves enough VRAM. Parallel rows can route more unique experts than NP1.

## Use bounded host pinning

Add a positive budget when the platform cannot pin the complete expert source:

```text
--moe-expert-cache-host-pinned-mb 22888
```

`22888` MiB equals approximately 24 GB decimal. It reproduces one published Flash Next test; it is not a universal Windows value. The budget must cover mandatory staging. [Choose a Windows budget with the WDDM guide](Windows-WDDM-Partial-Pinning).

## Verify the path

Add `--experimental-logs` for one request. Check:

- `moe-cache-host`: confirms the budget, staging reserve, and direct-group count;
- `moe-cache`: confirms nonzero cache pools and reports hits, misses, and evictions;
- `moe-grouped-decode`: `covered > 0` and `calls > 0` confirm grouped execution;
- `fallback`, `rollback`, `prepare_error`, `finish_error`, and `upload_errors`: keep them at zero for a clean grouped run;
- generated output: require coherent text before accepting any speed result.

`offloaded N/N layers` does not prove that the expert cache ran. Remove `--experimental-logs` after diagnosis.

Library users can set `llama_model_params::moe_expert_cache_slots`, `moe_expert_cache_host_pinned_size`, `moe_expert_cache_byte_budgets`, and `moe_expert_cache_layer_ranges`. Library budgets use bytes, not MiB. The model copies the borrowed budget and range arrays during construction. See the branch [feature guide](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/docs/fork-features.md) for the internal API contract.

[MoE Cache](MoE-Cache) - [Host pinning](MoE-Host-Sources-and-Partial-Pinning) - [Windows setup](Windows-WDDM-Partial-Pinning) - [Diagnostics](MoE-Cache-Diagnostics) - [Notable runs](Notable-Runs)
