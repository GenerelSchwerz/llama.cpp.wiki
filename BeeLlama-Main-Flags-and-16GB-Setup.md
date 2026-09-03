# `beellama/main` flags and 16 GB setup

This page summarizes the user-facing Bee-owned options and upstream options whose behavior BeeLlama extends at audited commit `4b86269fdf`. The branch's [argument reference](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/docs/beellama-args.md) is authoritative for full validation and API details.

## KV formats and precision tails

| Flag or value | Environment variable | Default | Meaning |
| --- | --- | --- | --- |
| `-ctk TYPE`, `--cache-type-k TYPE` | `LLAMA_ARG_CACHE_TYPE_K` | `f16` | Bee adds `kvarn2`, `kvarn3`, `kvarn4`, `kvarn5`, `kvarn6`, `kvarn8` and standard `q2_0`, `q2_1`, `q3_0`, `q3_1`, `q6_0`, `q6_1`. KVarN on only one of K/V promotes the other side to the same width with a warning. |
| `-ctv TYPE`, `--cache-type-v TYPE` | `LLAMA_ARG_CACHE_TYPE_V` | `f16` | Selects V with the same Bee-added values and promotion rule. |
| `--cache-type-k-swa TYPE` | `LLAMA_ARG_CACHE_TYPE_K_SWA` | Inherit target K | KVarN-only K override for sliding-window groups. Must be paired with the V override. |
| `--cache-type-v-swa TYPE` | `LLAMA_ARG_CACHE_TYPE_V_SWA` | Inherit target V | KVarN-only V override for sliding-window groups. Must be paired with the K override. |
| `--kv-tail-tokens SPEC` | `LLAMA_ARG_KV_TAIL_TOKENS` | `0` | Exact recent target-KV coverage. Accepts one number, `auto`, positional group lists, named roles such as `full=N,swa=N`, or an unambiguous structural group ID. KVarN has an intrinsic 128-token exact suffix even at `0` and rounds positive values to 128-token groups. |
| `--kv-tail-type TYPE` | `LLAMA_ARG_KV_TAIL_TYPE` | BF16 for standard caches; F16 for KVarN | Exact tail storage type. Valid values are `f16` and `bf16`. Explicit unsupported types fail rather than silently converting. |

KVarN applies to target contexts only. Draft and auxiliary contexts use standard cache types.

## Memory and workspace controls

| Flag | Environment variable | Default | Meaning |
| --- | --- | --- | --- |
| `--kv-cpu-pinned`, `--no-kv-cpu-pinned` | `LLAMA_ARG_KV_CPU_PINNED` | Off | Use pinned host buffers for CPU-resident KV. Combine with `--no-kv-offload`; accelerator attention can remain enabled. |
| `--recurrent-state-offload`, `--no-recurrent-state-offload` | `LLAMA_ARG_RECURRENT_STATE_OFFLOAD` | Off | Keep supported recurrent state on the accelerator independently of host attention KV. |
| `--kv-gpu-layers N` | `LLAMA_ARG_KV_GPU_LAYERS` | `0` | With host KV, keep the first `N` independently owned attention-KV layers on device. |
| `--spec-draft-kv-gpu-layers N`, `--kv-gpu-layers-draft N` | `LLAMA_ARG_SPEC_DRAFT_KV_GPU_LAYERS` | Inherit target | Independent KV residency count for a separate draft context. |
| `--phase-aware-workspace`, `--no-phase-aware-workspace` | `LLAMA_ARG_PHASE_AWARE_WORKSPACE` | Off | Resize supported prompt/generation compute workspace and share compatible sequential target/MTP backing. |
| `--live-context-workspace`, `--no-live-context-workspace` | `LLAMA_ARG_LIVE_CONTEXT_WORKSPACE` | Off | Grow supported attention workspace with padded live KV extent instead of reserving full-context execution space immediately. |
| `--spec-mtp-rs-planes N` | `LLAMA_ARG_SPEC_MTP_RS_PLANES` | `0` | Total MTP target recurrent planes. `0` means `draft max + 1`; a cap must be `2..draft max + 1` and may replay deep rejections. |
| `--spec-draft-ubatch-size N`, `--ubatch-size-draft N`, `-ubd N` | `LLAMA_ARG_SPEC_DRAFT_UBATCH` | Inherit target | Physical ubatch for a separate draft context. MTP requires inherit or exact target ubatch. |

## DFlash controls

The first group is upstream syntax with Bee-specific DFlash behavior:

| Flag | Environment variable | Bee behavior |
| --- | --- | --- |
| `--spec-type draft-dflash` | `LLAMA_ARG_SPEC_TYPE` | Enables upstream-format DFlash. The old `dflash` spelling is rejected. |
| `--spec-draft-model FNAME`, `-md FNAME` | `LLAMA_ARG_SPEC_DRAFT_MODEL` | Loads an upstream-format DFlash GGUF. |
| `--spec-draft-n-max N` | `LLAMA_ARG_SPEC_DRAFT_N_MAX` | Explicit maximum. If omitted for DFlash, Bee resolves to trained `block_size - 1`; explicit values are clamped to the trained limit. |
| `--spec-draft-n-min N` | `LLAMA_ARG_SPEC_DRAFT_N_MIN` | Minimum upstream speculative depth. |
| `--spec-draft-p-min P`, `--draft-p-min P` | `LLAMA_ARG_SPEC_DRAFT_P_MIN` | Greedy probability floor, independent of the profit controller. |

Bee's adaptive controller flags are:

| Flag | Environment variable | Default and range |
| --- | --- | --- |
| `--spec-dm-controller MODE` | `LLAMA_ARG_SPEC_DM_CONTROLLER` | `profit`; use `off` for fixed depth. |
| `--spec-dm-profit-min F` | `LLAMA_ARG_SPEC_DM_PROFIT_MIN` | `0.05`, range `0..0.50`. |
| `--spec-dm-profit-raise-margin F` | `LLAMA_ARG_SPEC_DM_PROFIT_RAISE_MARGIN` | `0.05`, range `0..1`. |
| `--spec-dm-profit-lower-margin F` | `LLAMA_ARG_SPEC_DM_PROFIT_LOWER_MARGIN` | `0.05`, range `0..1`. |
| `--spec-dm-profit-ewma-alpha F` | `LLAMA_ARG_SPEC_DM_PROFIT_EWMA_ALPHA` | `0.15`, range `0.01..1`. |
| `--spec-dm-profit-min-samples N` | `LLAMA_ARG_SPEC_DM_PROFIT_MIN_SAMPLES` | `3`, range `1..64`. |
| `--spec-dm-profit-warmup N` | `LLAMA_ARG_SPEC_DM_PROFIT_WARMUP` | `0` means minimum-sample count; range `0..64`. |
| `--spec-dm-profit-baseline-interval N` | `LLAMA_ARG_SPEC_DM_PROFIT_BASELINE_INTERVAL` | `1024` cycles; `0` disables periodic baseline probes; range `0..4096`. |

## Reasoning controls

| Flag | Environment variable | Default | Meaning |
| --- | --- | --- | --- |
| `--reasoning-loop-guard MODE` | `LLAMA_ARG_REASONING_LOOP_GUARD` | `force-close` | `off`, `force-close`, or `stop`. |
| `--reasoning-loop-min-tokens N` | `LLAMA_ARG_REASONING_LOOP_MIN_TOKENS` | `512` | Delay loop checks until this many hidden reasoning tokens. |
| `--reasoning-loop-window N` | `LLAMA_ARG_REASONING_LOOP_WINDOW` | `1024` | Tail window inspected for periodic repetition. |
| `--reasoning-loop-max-period N` | `LLAMA_ARG_REASONING_LOOP_MAX_PERIOD` | `128` | Longest checked period; at most one third of the window. |
| `--reasoning-loop-min-coverage N` | `LLAMA_ARG_REASONING_LOOP_MIN_COVERAGE` | `256` | Repeated-token coverage required to trigger. |
| `--reasoning-loop-check-interval N` | `LLAMA_ARG_REASONING_LOOP_CHECK_INTERVAL` | `64` | Accepted reasoning tokens between checks. |
| `--reasoning-loop-interventions N` | `LLAMA_ARG_REASONING_LOOP_INTERVENTIONS` | `2` | Successful force-close interventions before a later trigger stops generation. |

For request-scoped manual control, send `"reasoning_control": true` in `/v1/chat/completions`, then POST `{"id":"chatcmpl-...","action":"reasoning_end"}` to `/v1/chat/completions/control`. This is an API surface, not a CLI flag.

## Server, measurement, and build controls

| Control | Default | Meaning |
| --- | --- | --- |
| `--models-preset PATH` / `LLAMA_ARG_MODELS_PRESET` | Off | Load router-server model presets from an INI file. CLI values override preset values. |
| Preset key `load-on-startup` | False | Autoload a preset model when router mode starts, up to `--models-max`. |
| Preset key `stop-timeout` | `10` seconds | Force-kill a child model process after this graceful shutdown timeout. Invalid values resolve to 10 seconds. |
| `--save-all-logits FNAME`, `--kl-divergence-base FNAME` | Unused | Save compressed reference log probabilities or name the reference for a KLD comparison. |
| `--kl-divergence` | Off | Compare the current run against `--kl-divergence-base`; use identical corpus, context, batch, and ubatch. |
| `llama-bench --kv-memory` | Off | Add synchronized KV/VMM allocation accounting. It is diagnostic and should not be enabled in speed measurements. |
| `GGML_KVARN_DEBUG_ROUTES=1` | Off | Emit bounded KVarN route and fallback diagnostics. |
| `GGML_VK_PERF_LOGGER=1` | Off | Emit synchronized Vulkan operator timing for route diagnosis. Do not use it for ordinary speed measurements. |
| CMake `-DGGML_CUDA_KVARN=ON` | Off | Build CUDA/HIP KVarN kernels and CUDA native-attention instances. Required for a CUDA KVarN build. |
| CMake `-DGGML_CUDA_FA_ALL_QUANTS=ON` | Off | Expand compiled standard FA cache pairs from the default set to all pairs; with KVarN enabled, expand fast-decode KVarN pairs from 15 to 36. This increases build cost. |

## Recommended 16 GB setups

### Balanced long-context KVarN

Build with `GGML_CUDA_KVARN=ON`, then start here for Qwen-like workloads:

```sh
./build/bin/llama-server \
  --model /path/to/model.gguf \
  --host 127.0.0.1 --port 8080 \
  -ngl auto -fit on \
  -c 65536 -b 2048 -ub 512 -np 1 -t 12 \
  -fa on \
  -ctk kvarn5 -ctv kvarn4 \
  --kv-tail-tokens 1024 --kv-tail-type f16 \
  --phase-aware-workspace --live-context-workspace \
  --jinja
```

This is based on the branch's Qwen 3.6 measurements. For Gemma 4, begin with standard `q8_0 / q8_0` and no precision tail, then measure KVarN separately.

### Conservative standard cache

```sh
./build/bin/llama-server \
  --model /path/to/model.gguf \
  --host 127.0.0.1 --port 8080 \
  -ngl auto -fit on \
  -c 65536 -b 2048 -ub 512 -np 1 -t 12 \
  -fa on -ctk q8_0 -ctv q8_0 \
  --phase-aware-workspace --live-context-workspace \
  --jinja
```

Use this to establish quality and speed before selecting a lower-bit pair or an exact tail.

### Maximum VRAM relief from host KV

Add these options to either standard-cache command when the target context still does not fit:

```text
--no-kv-offload
--kv-cpu-pinned
--kv-gpu-layers 0
--recurrent-state-offload
```

Pinned CPU KV saves persistent VRAM but can transfer a large and growing history. If headroom remains, raise `--kv-gpu-layers` in small steps. Keep operation offload enabled.

### DFlash

Add an upstream-format DFlash model and initially keep the adaptive defaults:

```text
--spec-type draft-dflash
--spec-draft-model /path/to/dflash.gguf
--spec-draft-ubatch-size 128
--phase-aware-workspace
```

Omit `--spec-draft-n-max` to use the drafter's trained block limit. The profit controller can lower or disable depth when speculation is slower than its measured no-spec baseline.

## Validation order

1. Establish output and speed with F16/BF16 or standard Q8 KV.
2. Change only the KV type and repeat at the same context, batch, and ubatch.
3. Add a precision tail and check KLD or perplexity as well as throughput.
4. Enable workspace controls individually before combining them.
5. Add host KV or speculative decoding only after the target-only run is understood.

[Branch overview](BeeLlama-Main) - [Home](Home)
