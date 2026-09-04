# GPT-OSS 20B MXFP4 report

Status: iterative and incomplete. The aligned NP1 controls and cache24 tradeoff are recorded below; parallel and other workload coverage remains pending. Model source: [GPT-OSS-20B MXFP4](https://huggingface.co/ggml-org/gpt-oss-20b-GGUF/blob/main/gpt-oss-20b-MXFP4.gguf).

## Provenance

| Item | Value |
| --- | --- |
| Stock build | `stock733905474` |
| Fork build | `fork0c332d714` |
| GGUF SHA-256 | `27cd6c...` |
| Frozen prompt SHA-256 | `03f80c...` |
| Workload | 64,000 prompt + 1,024 completion; `c65536`, `b8192`, `ub2048`, `NP1`, F16 KV, deterministic, Nsight both |
| GPU, driver, CUDA, system RAM | TBD |
| Ceiling check | 15.5 GiB process VRAM maximum; no full-RAM runs |
| Existing evidence | [Historical GPT-OSS row](Owner-Verified-Benchmark-Evidence#exact-public-gguf-evidence); aligned controls A/B and cache24 control C below |

## Stock same-placement

Control A is the valid aligned stock placement and correctness control. Local immutable result directory: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-gptoss-stock733-c64k-b8192-ub2048-np1-n1024-nsys-both`.

| Control | TTFT | Decode | Wall | Peak VRAM | Output SHA | Profile |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| A: stock733905474 | 8960.6 ms | 143.716 tok/s | 16.080 s | 13558 MiB | `975e68f2...` | Valid; 700840 kernel rows |

## Fork cache0 same-placement

Control B is the valid aligned fork `cache0` placement and correctness control. Local immutable result directory: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-gptoss-moe733-cache0-c64k-b8192-ub2048-np1-n1024-nsys-both`.

| Control | TTFT | Decode | Wall | Peak VRAM | Output SHA | Profile |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| B: fork0c332d714 cache0 | 9067.7 ms | 140.767 tok/s | 16.336 s | 13300 MiB | `975e68f2...` | Valid; same output/profile validity |

## Matched-VRAM cache-enabled

The cache24 run is valid evidence for a lower-VRAM tradeoff, not a matched-VRAM speed comparison. Local immutable result directory: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-gptoss-moe733-cache24-c64k-b8192-ub2048-np1-n1024-nsys-both`.

| Variant | Peak VRAM | TTFT | Decode | Wall | Output SHA | Interpretation |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| C: fork0c332d714 cache24 | 11216 MiB | 11595.6 ms | 135.792 tok/s | 19.131 s | `975e68f2...` | Lower-VRAM tradeoff; not matched-VRAM speed evidence |

## NP1 prefill and decode

| Variant | Prompt/output and batch | Prefill | Decode | Loaded/peak VRAM | Status |
| --- | --- | --- | --- | --- | --- |
| Stock | 64,000 + 1,024; see control A | Not captured | 143.716 tok/s | 13558 MiB | Direct control, valid |
| Fork cache0 | 64,000 + 1,024; see control B | Not captured | 140.767 tok/s | 13300 MiB | Direct control, valid |
| Fork cache24 | 64,000 + 1,024; see control C | Not captured | 135.792 tok/s | 11216 MiB | Contextual resource tradeoff |

TTFT is reported only as TTFT; it is not a prefill proxy.

## Parallel results

Separate each fan-out and report aggregate decode, per-request decode, tail TTFT, prompt geometry, and peak VRAM. **TBD.**

## Correctness and execution path

Controls A, B, and C have exact completion accounting, matching output SHA, valid stop status, valid profiles, and clean teardown. The harness emitted no grouped/cache counters. Logs contain no fallback or error evidence; no grouped-path claim is made.

## Nsight

Controls A, B, and C each have valid Nsight artifacts in their linked immutable result directories. A has 700840 kernel rows; C has 781918 rows. The cache0 profile is valid; transfer, staging, and graph interpretation remain pending.

## FreeToken contextual results

Prior FreeToken measurements remain `FreeToken contextual` only because packaging, precision, and policy differ from this aligned run. They are not direct evidence for A, B, or C. MTP/non-MTP coverage is pending.

## Rejected calibrations

| Attempt | Rejection reason | Action |
| --- | --- | --- |
| TBD | Ceiling, mismatch, correctness, or missing profile | Rerun only after repair |

## Conclusions

Controls A and B establish aligned correctness and placement evidence. C establishes a lower-VRAM cache24 tradeoff, not a matched-VRAM speed ratio. Parallel, prefill, grouped/cache diagnostics, and contextual coverage remain incomplete; no speed conclusion is drawn from C.
