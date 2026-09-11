# `moe-cache-drafting` flags and 16 GB setup

This branch inherits every option from [`moe-cache`](MoE-Cache-Flags-and-16GB-Setup). This page documents only its additional cache control and how the inherited drafting methods interact with grouped MoE execution at audited commit `a9ab8bdff`.

> [!IMPORTANT]
> **CUDA REQUIRED:** The draft expert cache and grouped speculative MoE execution require an NVIDIA CUDA build. Do not use `--spec-draft-moe-expert-cache-size` or the inherited MoE-cache flags on a non-CUDA backend. Use the normal `llama/dev` drafting implementation instead.

> [!IMPORTANT]
> **NON-MMAP LOADING REQUIRED FOR MOE-CACHE DRAFTING:** Speculative decoding with an enabled expert cache only works with a load mode that does not use mmap for the expert source. Set `--load-mode none` explicitly. Do not use `mmap`, `mmap+mlock`, or leave `auto` to select mmap. This applies to MTP, separate-model drafting, and n-gram target verification. Pinned L2 does not make mmap compatible with required grouped execution.

## Added flag

| Flag | Default | Meaning and constraints |
| --- | --- | --- |
| [Independent draft MoE cache](Independent-Draft-MoE-Cache): `--spec-draft-moe-expert-cache-size N` | Inherit `--moe-expert-cache-size` | Set expert slots per cached expert tensor for a separately loaded draft model. `0` disables caching only for that draft model; negative values are rejected. It does not change the target cache size. |

<details>
<summary>Environment-variable alias</summary>

`LLAMA_ARG_SPEC_DRAFT_MOE_EXPERT_CACHE_SIZE`

</details>

All other cache flags, including `--moe-expert-cache-size`, `--moe-expert-cache-l2-pinned-mb`, and `--experimental-logs`, are documented on the [MoE Cache flags page](MoE-Cache-Flags-and-16GB-Setup). Select the drafting algorithm and its normal parameters using the exact binary's `--help`.

Before tuning target or draft cache sizes, use `--load-mode none -fit off`. The complete cold expert source must fit in system RAM and provide CUDA-accessible pinned backing; non-mmap loading is necessary but does not override the other grouped-execution requirements. If the model does not fit in RAM, use a smaller model or disable speculation with `--spec-type none` before using the base cache's mmap fallback. Do not use mmap as a fallback while MoE-cache drafting is enabled.

The automatic additions are documented separately: [grouped MoE drafting](Grouped-MoE-Drafting), [atomic verification](Atomic-Speculative-Verification), [per-sequence limits](Per-Sequence-Draft-Limits), [retained MTP state](Retained-MTP-State), and [speculative graph variants](Speculative-MoE-Graph-Variants).

## Experimental overlap and PLE flags

At `1c26c3c21`, this branch inherits `--ple-prefetch`, `--decode-overlap`, and `--decode-boundary-overlap`, all off by default. Use the boundary option alongside decode overlap; it requires a restart and does not establish MTP performance or output equivalence. PLE prefetch is generic lazy-row advice, not expert prefetch, and does not require CUDA or speculation. Windows support is experimental and native performance-unvalidated.

With `--spec-type draft-mtp`, decode overlap can queue the first next-draft step while the CPU handles accepted output. It has separate eligibility and memory requirements; it does not change target verification or guarantee higher throughput. The Flash Next staged host-embedding target-only path is on `qwen4exp-mtp`, not this branch. See [PLE prefetch and decode overlap](PLE-Prefetch-and-Decode-Overlap) for the branch matrix, restrictions and testing checklist.

## How the two cache sizes interact

| Target cache | Draft override | Result |
| --- | --- | --- |
| `0` | Omitted | No target or inherited draft expert cache. |
| `N > 0` | Omitted | A separately loaded MoE draft model inherits `N`; integrated MTP uses the target cache. |
| `N > 0` | `0` | The target uses its expert cache; a separate draft model uses normal placement. |
| `N > 0` | `M > 0` | Target and separate draft model use independently sized expert caches. |

The slot count is per cached expert tensor for each model. Target and draft pool allocations are additive, along with KV, recurrent state, compute workspace, and CUDA graph resources.

## Recommended 16 GB workflow

### 1. Establish target-only behavior

Start with the [recommended `moe-cache` setup](MoE-Cache-Flags-and-16GB-Setup#recommended-16-gb-setup), but leave speculation disabled. Confirm output, prompt speed, decode speed, and at least 1 to 2 GiB of real VRAM headroom.

### 2. Add integrated MTP conservatively

Use the normal MTP model or sidecar configuration reported by `--help`, then begin at draft depth one:

```text
--load-mode none
-fit off
--spec-type draft-mtp
--spec-draft-n-max 1
```

Integrated MTP uses the target model's expert cache rather than a second independently sized cache. Measure acceptance and end-to-end tokens per second before trying depth two or three. Higher depth can be slower even when it accepts some additional tokens.

### 3. Keep a small separate draft model fully on the GPU

If the separate draft model fits in the remaining VRAM, add:

```text
--spec-draft-ngl all
--spec-draft-moe-expert-cache-size 0
```

This keeps the target cache enabled while restoring normal placement for the draft model. It is usually preferable to caching a small draft model that already fits.

### 4. Cache a separate MoE draft only when needed

If the separate draft model is itself an MoE and cannot fit normally, start with a smaller independent pool:

```text
--spec-draft-moe-expert-cache-size 16
```

The correct value depends on that draft model's experts used per row, tensor strides, and the number of concurrent draft rows. Do not assume the target slot count is also appropriate for the draft.

### 5. N-gram drafting

N-gram methods do not load a draft model, so the draft cache override has no useful allocation to control. Configure the inherited n-gram mode normally. Only target verification uses the grouped MoE cache path.

## Confirm grouped speculative execution

For one diagnostic request, add `--experimental-logs`. The `moe-grouped-decode` line aggregates target, draft, MTP, and verification work:

- `calls > 0` and `completed > 0` show grouped work executed.
- `plan_reuses > 0` shows a compiled grouped plan was reused.
- `host_calls > 0` shows that at least one speculative shape used host staging because direct routed rows exceeded slot capacity.
- `required_unsupported=0`, `prepare_error=0`, and `finish_error=0` are required for a clean run.
- A required-grouped error in the server log means the enabled cache cannot execute the required grouped work. If `grouped decode selected legacy` is followed by `required grouped execution failed: grouped plan unavailable`, first check that the actual model load reports `load_mode = none`. mmap expert backing cannot satisfy this requirement. Do not interpret the error as an ordinary legacy fallback.

Remove `--experimental-logs` for production and performance measurements.

## Validation order

1. Save a coherent deterministic target-only completion.
2. Enable the intended drafting method at depth one with the same prompt, seed, and sampling.
3. Check coherent output, accepted/generated counts, mean accepted length, prompt speed, decode speed, total runtime, and peak VRAM.
4. Repeat with the real context depth and parallelism. Single-stream success does not prove `-np 4` or higher.
5. Increase draft depth or either cache size one setting at a time.
6. Test multi-turn server reuse and clean slot release. Do not use slot save/restore while speculation is active.

[Branch overview](MoE-Cache-Drafting) - [MoE Cache base flags](MoE-Cache-Flags-and-16GB-Setup) - [4/8/12/16 GB hardware guides](Hardware-Setup-Guides) - [Owner-verified benchmarks](Owner-Verified-Benchmark-Evidence) - [Feature index](Feature-Index) - [Home](Home)
