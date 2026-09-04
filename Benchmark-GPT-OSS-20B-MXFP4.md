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

NP1 server-reported prompt eval: stock 7235.85 tok/s, fork cache0 7150.43 tok/s, cache24 5577.37 tok/s.

## Parallel results

NP4 geometry for all rows: four Qwen task fixtures tokenized to 6958-6959 tokens plus 512 completion, `c65536`, `b8192`, `ub2048`, F16 KV, full GPU, Nsight both.

| Run | TTFT range | Decode | Aggregate | Shared window | Peak VRAM | Profile / semantics |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| A stock: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-gptoss-stock733-np4-c64k-b8192-ub2048-n512-nsys-both` | 2252.6-2492.4 ms | 96.61-100.90 tok/s | 386.070 tok/s | 5.305 s | 13526 MiB | 430924 rows; task-directed, no refusal/gibberish |
| B fork cache0: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-gptoss-moe733-cache0-np4-c64k-b8192-ub2048-n512-nsys-both` | Not retained | Not retained | 392.536 tok/s | 5.217 s | 13526 MiB | 430492 rows; req1 repeated `llama serve`, quality failure; other 3 directed/truncated |
| C fork cache24: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-gptoss-moe733-cache24-np4-c64k-b8192-ub2048-n512-nsys-both` | 3630.5-4253.5 ms | 71.09-77.58 tok/s | 284.072 tok/s | 7.209 s | 11442 MiB | 474781 rows; coherent/task-directed, truncated |

A req1 has a substantive final; req2-4 are coherent reasoning but length-truncated at 512. C is a lower-VRAM tradeoff, 2084 MiB (15.4%) below A, with 26.4% lower aggregate decode; it is not matched-placement evidence.

NP4 TTFT-inclusive effective prefill: stock 11167.55 tok/s, fork cache0 11308.99 tok/s, cache24 6543.86 tok/s. This includes scheduling and is not prompt-kernel throughput.

## Correctness and execution path

NP4 A is task-directed with no refusal or gibberish; req1 is substantive and req2-4 are coherent but length-truncated. B is hash/order-sensitive: req1 degenerates to repeated `llama serve`, while the other three are task-directed but truncated. C has four coherent/task-directed, length-truncated outputs with no refusal, gibberish, or path errors. C is a lower-VRAM cache tradeoff with expected numerical-path differences from heterogeneous placement, not matched-placement evidence.

Current-upstream sentinel (contextual): stock upstream `4cbe8b070`, clean detached build, with identical model/prompt and 64K + 1024 geometry, loaded/peak VRAM 13446/13558 MiB, TTFT 8995.7 ms, decode 142.434 tok/s, wall 16.179 s, and output SHA `975e68...`. Local artifact: `/home/gencoolpc/moe-cache-tests/results/sentinel-gptoss-stock-current-4cbe8b0-np1-c64k/summary.txt`. Its output is exactly identical to aligned stock733; aligned stock733 was 143.716 tok/s and 8960.6 ms TTFT. This validates aligned stock as representative, but remains contextual and is not the direct fork comparator.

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
