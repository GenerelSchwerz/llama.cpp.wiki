# PLE prefetch and decode overlap

These are separate, experimental server options in the maintained fork. All default to off. They do not replace expert-cache sizing, change model loading, or guarantee a speedup.

## Flags and branch support

| Flag | Environment variable | Purpose |
| --- | --- | --- |
| `--ple-prefetch` | `LLAMA_ARG_PLE_PREFETCH=1` | Advise the pages of known, lazy-backed rows before reading them. |
| `--decode-overlap` | `LLAMA_ARG_DECODE_OVERLAP=1` | Queue eligible decode work while the CPU processes the preceding results. Requires CUDA. |
| `--decode-boundary-overlap` | `LLAMA_ARG_DECODE_BOUNDARY_OVERLAP=1` | Opt into CUDA graph updates and overlap eligible boundary preparation. Use with `--decode-overlap`. |

Omit a flag and unset its environment variable, or set the variable to `0`, to disable that feature. Change server arguments between runs; these are not per-request options.

| Branch | Generic CPU `GET_ROWS` prefetch | CUDA backend-sampled decode overlap | First MTP draft-step overlap | Flash Next staged host-embedding overlap |
| --- | --- | --- | --- | --- |
| `moe-cache` | Yes | Yes, subject to eligibility | Yes | Yes, with one slot and speculation disabled |

These features now coexist on `moe-cache` at `741cb4854`. They were originally checked at `9bae00957` (`moe-cache`), `1c26c3c21` (`moe-cache-drafting`), and `5800ba48f` (`qwen4exp-mtp`); those hashes remain historical provenance. This page does not claim the flags are present on `llama/main`, `llama/dev`, BeeLlama, or upstream llama.cpp.

The decode boundary opt-in originates in [9bae00957](https://github.com/GenerelSchwerz/llama.cpp/commit/9bae00957e34e6dc90b2185ff4e7805b7e62706c). Consolidation does not establish performance or eligibility for every speculative configuration.

## Lazy PLE row prefetch

The CPU helper receives the actual source table and runtime index tensor when `GET_ROWS` is ready to execute. It does not identify models by name or predict future tokens. It handles contiguous 2D tables and I32 index vectors, including strided vectors, when the table lies within a live lazy mapping. Unsupported layouts, non-lazy tables, and GPU gathers skip the advice. The gather's row order, dequantization and thread count remain unchanged.

This works in both prefill and decode without requiring `--decode-overlap` or an expert cache. A model must already mark its table for lazy loading: the flag does not make arbitrary embeddings lazy. For the existing Flash Next loading arrangement, retain `--load-mode none --lazy-mode on`; lazy file-backed PLE reads are not whole-model mmap. PLE advice is also separate from [expert prefetch/overflow staging](MoE-Prefetch-and-Overflow-Staging) and the [pinned expert L2](MoE-Host-Sources-and-Pinned-L2).

On the Qwen4Exp staged Flash Next path in `moe-cache`, CPU `GET_ROWS` is bypassed. Its worker instead advises the full set of known PLE rows after publishing the ordinary token embedding, then reads the same rows into its existing bounded buffer. It does not advise that gather twice. Enabling PLE prefetch alone does not enable this staged path.

### Platforms and costs

- Linux uses page advice and has performance measurements. Cold reads can benefit; already-resident rows incur additional work. Advice can block under memory pressure, and residual microstutters can have other causes.
- Windows support is experimental and **native performance is unvalidated**. Builds targeting Windows 8 or newer (`_WIN32_WINNT >= 0x0602`) dynamically resolve `PrefetchVirtualMemory` once and submit at most 256 coalesced requested page ranges per call. Older targets or a missing API retain ordinary reads. Cross-compilation and Wine/mock correctness tests are not native Windows model or performance validation.
- Other POSIX platforms have not been validated. Advice failure leaves ordinary demand reads intact. Scratch is bounded; the helper does not pin or preload the full table or add a worker thread. OS page-cache residency is not capped by the scratch budget.

Requesting the flag with a CPU backend build that lacks the optional row-read extension fails explicitly. Rebuild matching libraries with the executable; do not mix old and new backend binaries.

## Decode overlap

For non-speculative execution, eligible one-CUDA-GPU batches queue at most one additional decode batch. Each participating sequence contributes one token and the batch must fit in one microbatch. The ordinary path requires GPU token embeddings, supported backend sampling, and compatible graph inputs and cache ownership. Enabling the flag does not force unsupported requests onto this path.

The Qwen4Exp path in `moe-cache` additionally supports Flash Next host embeddings with `-np 1`, an owned hybrid/indexer cache with one-token rollback, and CUDA stream memory operations that support graph capture. When both tables are host-readable, the existing worker publishes the ordinary embedding and PLE buffer separately, allowing earlier GPU work to run before PLE acquisition finishes. If staging is unavailable, the server falls back to host-input preparation. Look for `Flash Next staged inputs enabled`; with both flags enabled, also look for `staged PLE prefetch enabled`.

On `moe-cache`, `--spec-type draft-mtp --decode-overlap` overlaps the first forward pass of the next draft with result handling after target sampling, acceptance and rollback. This is a different path from Flash Next target-only staging. It requires a single MTP head, one CUDA GPU, and an independent draft cache with one-token rollback. It does not require GPU token embeddings. Parallel MTP with `--kv-unified` has a separate verification-layout limitation; use separate per-sequence caches for that configuration.

Unsupported sampling, probability output, LoRA, multimodal input, finite reasoning budgets and incompatible cache/graph layouts can prevent overlap. Lazy grammar triggers and supported reasoning-control handoffs drain/discard queued work before switching paths. Stops and cancellation also drain and discard affected queued positions. Extra snapshots and pinned input buffers cost memory, and graph rebuilds can still synchronize. Consult the branch's source-linked server documentation below for the complete eligibility rules.

## Decode boundary overlap

Enable `--decode-overlap --decode-boundary-overlap` to opt into the boundary optimization. The new flag is disabled by default, including when `--decode-overlap` is already enabled. It is stored per context and selected at server startup; restart to change it. Library users set `llama_context_params.decode_boundary_overlap` before context creation.

At an eligible boundary, the CPU can rebuild the next graph while the preceding GPU decode executes. Scheduler replanning proceeds without a wait only when existing backing buffers fit; allocation growth, resizable/shared storage, or unsupported placement retain synchronization. The option also reserves sampled-input staging ahead of growth, grows both staging slots together, updates eligible grouped CUDA graph executables, and moves old graph-description cleanup after launch. Graph coverage, execution semantics, resource fingerprints, and ownership checks still govern reuse. Failed executable updates retain the re-instantiation fallback.

Omitting the new flag with its environment variable unset or `0` preserves the previous boundary synchronization, staging allocation and graph recreation behavior. PLE prefetch remains a separate option. See [MoE CUDA graph reuse](MoE-CUDA-Graph-Reuse) for the safety conditions.

The intended benefit is fewer exposed pauses at graph-growth boundaries. This does not promise higher average throughput or elimination of all microstutters. Earlier Flash Next profiling showed a much smaller inter-graph gap, but its diagnostic control retained part of the graph-update changes; it was not an on/off comparison of this complete production flag. Outputs diverged after a matching prefix, and exact long-generation output parity remains unresolved. Coherent output and exact small regression tests do not establish full model equivalence.

For host timing diagnostics, set `GGML_CUDA_GRAPH_PROFILE=1` before launch. Updated graphs log `capture_us`, `update_us`, `launch_us`, `cleanup_us`, and update/instantiation kind. These are CPU elapsed durations, not GPU idle measurements. Unset the variable to disable profiling. No diagnostic CUDA event recorder is included in production. GPU stall attribution requires a separate capture with verified activity coverage; detailed CUDA graph tracing can itself increase update overhead.

## Trying the flags

Start from a configuration that already loads safely and produces coherent output. Add only the feature being tested:

```text
--ple-prefetch
```

For a qualifying target-only Flash Next configuration on `moe-cache`, the combined options are:

```text
--load-mode none --lazy-mode on --spec-type none -np 1
--decode-overlap --ple-prefetch
```

To additionally opt into boundary optimization, append:

```text
--decode-boundary-overlap
```

These are argument additions, not a complete launch command or a RAM/VRAM sizing recommendation. Keep your validated context, cache slots, batch/ubatch, precision and safety margins. Do not replace a safe setup with a larger context just to enable these flags. Older binaries and pinned Docker images need rebuilding from a branch containing the features.

### Windows tester checklist

1. Record the branch/commit, compiler/build target, Windows version, GPU/driver, storage type, RAM/VRAM and exact server command.
2. Use a lazy-capable model and verify the selected path. Hold overlap fixed while testing PLE off/on; test overlap separately.
3. Alternate repeated off/on runs with byte-identical prompts and identical sampling defaults, context, placement and cache settings. Save token IDs and compare output identity before attributing speed changes to the flag.
4. Separate cold and warm reads. Report prompt processing, decode tokens/s, token-interval p50/p95/p99/max and long-pause counts, not just average throughput. Short runs screen regressions; late-context microstutters require corresponding longer windows.
5. Record RAM/VRAM, storage activity and competing work. Do not clear global caches, alter VM settings, lower safety floors or deliberately exhaust memory. Check errors, cancellation, a second request and clean shutdown.

Client streaming gaps are not automatically GPU idle: events can contain multiple tokens. Native `/completion` with `return_tokens` and `timings_per_token` helps preserve token accounting. Profiling is needed to attribute a pause to PLE. Linux gains do not establish Windows gains, and none of these features promises to eliminate every stall.

## Source

- [current moe-cache server options and eligibility](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/tools/server/README.md#experimental-lazy-row-prefetch)
- [historical moe-cache server options](https://github.com/GenerelSchwerz/llama.cpp/blob/9bae00957e34e6dc90b2185ff4e7805b7e62706c/tools/server/README.md#experimental-lazy-row-prefetch)
- [moe-cache-drafting overlap and MTP eligibility](https://github.com/GenerelSchwerz/llama.cpp/blob/1c26c3c2106bc30e925fa7a6d9e9611513b533c6/tools/server/README.md#experimental-decode-overlap)
- [qwen4exp-mtp staged overlap and PLE support](https://github.com/GenerelSchwerz/llama.cpp/blob/5800ba48f69200c265ac0c9073498031760dcc67/tools/server/README.md#experimental-lazy-row-prefetch)
- [Windows and POSIX advice implementation](https://github.com/GenerelSchwerz/llama.cpp/blob/9bae00957e34e6dc90b2185ff4e7805b7e62706c/src/llama-mmap.cpp)

[MoE Cache flags](MoE-Cache-Flags-and-16GB-Setup) - [Grouped drafting](Grouped-MoE-Drafting) - [Feature index](Feature-Index)
