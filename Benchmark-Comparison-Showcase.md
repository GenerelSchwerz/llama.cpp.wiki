# Stock llama.cpp versus moe-cache benchmark showcase

Status: iterative and incomplete. This page is the landing page for a direct comparison of a stock `ggml-org/llama.cpp` build and the matching `GenerelSchwerz/llama.cpp` `moe-cache` build. It is a report design and evidence index, not a claim that every listed run has been completed.

## Scope and provenance

| Field | Contract |
| --- | --- |
| Stock comparator | `ggml-org/llama.cpp`, exact audited commit recorded per run |
| Fork comparator | `GenerelSchwerz/llama.cpp`, `moe-cache` or `moe-cache-drafting`, exact audited commit recorded per run |
| Placement | Same GGUF, tokenizer, GPU, driver, CUDA/toolchain, context, KV type, batch, ubatch, prompt, output limit, sampling, and server settings |
| Evidence reuse | Existing rows may be reused only when placement and workload match; mark them `historical/contextual` and link [Owner-verified benchmark evidence](Owner-Verified-Benchmark-Evidence) |
| Direct result | Same model and workload, stock versus fork, with no third-party claims mixed into the result |
| Contextual result | Useful historical or FreeToken/MTP result that does not satisfy the direct pair; never present it as a speedup |

Normal options and supported architectures remain documented by the [upstream llama.cpp documentation](https://github.com/ggml-org/llama.cpp). Fork-specific behavior is described by [MoE Cache](MoE-Cache), [Cached MoE Prefill](Cached-MoE-Prefill), and [Grouped MoE Decode](Grouped-MoE-Decode).

## Safety and resource ceiling

- Hard process VRAM ceiling: **15.5 GiB** (15,872 MiB). Stop a configuration before it reaches the ceiling; report loaded and peak process VRAM separately.
- Keep visible headroom for the driver, display, allocator variance, and teardown. Close is acceptable; max is not.
- Do not fill system RAM. Stop before total RAM is exhausted, account for the GGUF source, mmap/page cache, pinned buffers, compiler, profiler, and other processes, and record observed RSS where trustworthy.
- A run that crosses either guard is `rejected`, not a result.
- Reset the server, GPU state, cache, and profiler between configurations. Record failed attempts in the rejected-calibrations section.

## Comparison matrix

Each model page has narrow sections rather than one mega-table. Fill rows only after preserving command, log, result, and profile paths.

| Model report | Quantization | Special coverage |
| --- | --- | --- |
| [Qwen3.6 Q4_K_M](Benchmark-Qwen3.6-Q4_K_M) | Q4_K_M | MoE cache, NP1/parallel, optional MTP |
| [Gemma4 Q4_0](Benchmark-Gemma4-Q4_0) | Q4_0 | MoE cache, NP1/parallel |
| [GPT-OSS 20B MXFP4](Benchmark-GPT-OSS-20B-MXFP4) | MXFP4 | MoE cache, NP1/parallel |
| [DeepSeek Coder V2 Lite Q4_K_M](Benchmark-DeepSeek-Coder-V2-Lite-Q4_K_M) | Q4_K_M | MoE cache, NP1/parallel |
| [LFM2.5 8B A1B Q5_K_M](Benchmark-LFM2.5-8B-A1B-Q5_K_M) | Q5_K_M | NP1 Q3/Q5 complete; Q5 NP4 A/B complete, cache12 fails; Q3 parallel/FreeToken pending |
| [Nemotron 3.5 Lightning 30B A3B Q4_K_M](Benchmark-Nemotron-3.5-Lightning-30B-A3B-Q4_K_M) | Q4_K_M | NP1 controls; cache48 compatibility gap; parallel/FreeToken pending |
| [Ornith 1.5 35B A3B APEX I-Compact](Benchmark-Ornith-1.5-35B-A3B-APEX-I-Compact) | I-Compact | Target-only NP1/NP4; historical MTP contextual |

Future coverage is tracked in [Future model coverage](Benchmark-Future-Coverage) for other not-yet-started models.

## Current-build positive-cache scorecard

These are direct stock-to-positive-cache rows already documented on the model pages. Ratios are heterogeneous-placement comparisons, not kernel-isolated wins. A failed cache leg has no ratio.

| Model / workload | Decode stock -> cache | Peak VRAM stock -> cache |
| --- | ---: | ---: |
| Qwen35 NP1 | 42.793 -> 111.620 tok/s (+160.84%) | 15240 -> 14758 MiB (-3.16%) |
| Qwen35 NP4 | 96.919 -> 220.724529 tok/s (+127.74%) | 13634 -> 14204 MiB (+4.18%) |
| Qwen28 REAP NP1 | 58.849 -> 137.903 tok/s (+134.33%) | 14082 -> 13270 MiB (-5.77%) |
| Gemma NP1 | 34.218 -> 102.164 tok/s (+198.57%) | 10282 -> 10630 MiB (+3.38%) |
| Gemma NP4 | 73.955 -> 140.927 tok/s (+90.56%) | 12898 -> 13756 MiB (+6.65%) |

| Model / workload | Decode stock -> cache | Peak VRAM stock -> cache |
| --- | ---: | ---: |
| GPT-OSS NP1 | 143.716 -> 135.792 tok/s (-5.51%) | 13558 -> 11216 MiB (-17.27%) |
| GPT-OSS NP4 | 386.070 -> 284.072 tok/s (-26.42%) | 13526 -> 11442 MiB (-15.41%) |
| DeepSeek NP1 | 6.097 -> 7.036 tok/s (+15.40%) | 8222 -> 9206 MiB (+11.97%) |
| DeepSeek NP4 | 15.159 -> 15.772 tok/s (+4.04%) | 8224 -> 9208 MiB (+11.96%) |
| LFM Q5 NP1 | 273.787 -> 150.198 tok/s (-45.14%) | 7852 -> 4288 MiB (-45.39%) |
| LFM Q3 NP1 | 290.445 -> 170.600 tok/s (-41.26%) | 6020 -> 3516 MiB (-41.59%) |

| Model / workload | Decode stock -> cache | Peak VRAM stock -> cache |
| --- | ---: | ---: |
| Ornith NP1 | 35.964 -> 86.877 tok/s (+141.57%) | 9836 -> 7810 MiB (-20.60%) |
| Ornith NP4 | 78.617 -> 150.011 tok/s (+90.81%) | 8168 -> 7256 MiB (-11.17%) |
| Nemotron NP1 | Cache48 failed closed | No ratio |
| LFM Q5 NP4 | Cache12 failed closed | No ratio |

## Required report sections

Every model page contains these sections: provenance; stock same-placement; fork cache0 same-placement; matched-VRAM cache-enabled; NP1 prefill/decode; parallel results; correctness and execution path; Nsight; FreeToken contextual results; rejected calibrations; and conclusions. Use `TBD` for an unrun field and `not applicable` only with a reason.

Report prefill and decode separately. Include prompt tokens, output tokens, context, batch, ubatch, TTFT when measured, server prefill, request decode, aggregate decode, loaded/peak VRAM, and process-RAM notes. TTFT alone is not a prefill measurement and must never be converted into a fake prefill rate.

Exact output equality is required for same-placement or full-GPU controls. When cache-enabled execution intentionally changes CPU/GPU expert placement, token divergence is an expected numerical-path difference; judge coherent and sensible output rather than treating that divergence as a cache correctness defect. Genuine runtime errors, fail-closed refusals, fallback failures, and incoherent output remain defects or rejected evidence.

Prefill labels: `NP1 server-reported prompt eval` is the server's prompt-eval rate and is not TTFT. `NP4 TTFT-inclusive effective prefill` is sum of actual prompt tokens divided by the maximum request TTFT; it includes wall/scheduling effects and is not prompt-kernel throughput. Do not invent either metric when the required timing is absent.

## FreeToken and MTP labels

FreeToken results are contextual unless the exact model, prompt, placement, build, and measurement protocol form a direct pair. Label `FreeToken direct` or `FreeToken contextual` explicitly. MTP/speculative results are a separate path: compare MTP to non-MTP only when acceptance, draft settings, extra VRAM, and output accounting are recorded. Do not combine MTP scores with ordinary decode rates without that label.

## Iteration protocol

1. Pin and record both build revisions and verify each binary's `--help`.
2. Establish stock and fork cache0 at the same placement.
3. Calibrate a cache size below the VRAM ceiling, then run matched-VRAM cache-enabled tests.
4. Run NP1 prefill/decode, then the planned parallel fan-out. Capture correctness and paths before interpreting rates.
5. Reuse qualifying historical evidence; rerun only gaps or mismatched placements.
6. Post one model page with its artifacts, then update this index and conclusions. Leave the page marked incomplete until all required sections are covered.
