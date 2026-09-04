# Gemma4 Q4_0 report

Status: iterative and incomplete. Aligned NP1 controls and cache evidence are recorded below; parallel and other workload coverage remains pending. Model source: [Gemma-4-26B-A4B-it Q4_0](https://huggingface.co/ggml-org/gemma-4-26B-A4B-it-GGUF/blob/main/gemma-4-26B-A4B-it-Q4_0.gguf).

## Provenance

| Item | Value |
| --- | --- |
| Stock commit / binary | `stock733`; binary `ab99...55d7` |
| Fork commit / binary | `fork0c`; binary `29af...e81a2` |
| GGUF SHA-256 | `d208665ab1cd3a69f7a9a4bc59430e8448c8093d9b06334f566ac59d6d504a03` |
| Frozen prompt SHA-256 | `0599e5b7...` |
| GPU / driver / CUDA / RAM | RTX5070Ti; `610.57.04`; CUDA `13.3`; about 62 GiB |
| Workload | `c65536`, `b8192`, `ub4096`, F16 KV, NP1, `ncmoe20`, 63247 + 1024, deterministic, Nsight both |
| Ceiling check | 15.5 GiB process VRAM maximum; no full-RAM runs |
| Existing evidence | [Historical Gemma fan-out matrix](Owner-Verified-Benchmark-Evidence#published-gemma-4-fan-out-matrix); aligned controls A/B and cache48 control C below |

## Stock same-placement

Control A is the aligned stock placement and correctness control. Local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-gemma-stock733-ncmoe20-c64k-b8192-ub4096-np1-n1024-nsys-both`.

| Control | TTFT | Decode | Wall | Peak VRAM | Output SHA | Profile |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| A: stock733 | 15905.3 ms | 34.218 tok/s | 45.803 s | 10282 MiB | `6011af48...` | Valid; 123839 kernel rows |

## Fork cache0 same-placement

Control B is the aligned fork cache0 placement and correctness control. Local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-gemma-moe733-ncmoe20-cache0-c64k-b8192-ub4096-np1-n1024-nsys-both`.

| Control | TTFT | Decode | Wall | Peak VRAM | Output SHA | Profile |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| B: fork0c cache0 | 15270.7 ms | 33.562 tok/s | 45.754 s | 9728 MiB | Same as A | Valid; 123839 kernel rows |

## Matched-VRAM cache-enabled

Control C is the successful cache48 retry. Local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-gemma-moe733-ncmoe20-cache48-c64k-b8192-ub4096-np1-n1024-nsys-both`.

| Variant | TTFT | Decode | Wall | Peak VRAM | Output SHA | Profile |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| C: fork0c cache48 retry | 14997.0 ms | 102.164 tok/s (+198.6% vs A) | 25.020 s | 10630 MiB | `d8d7d26c...` | Valid; 1400361 kernel rows |

C is 348 MiB (3.4%) above A: a near-matched-memory heterogeneous-placement/cache result, not perfect memory matching. Cache overrides `ncmoe` and moves routed experts from CPU to GPU. Its nonempty output is coherent and valid feature evidence; any token difference is expected numerical-path divergence, not a cache correctness defect.

## NP1 prefill and decode

| Variant | Geometry and memory | Prefill | Decode | Correctness | Status |
| --- | --- | --- | --- | --- | --- |
| Stock | 63247 + 1024; see A | TBD | 34.218 tok/s | 10282 MiB | Direct control, valid |
| Fork cache0 | 63247 + 1024; see B | TBD | 33.562 tok/s | 9728 MiB | Direct control, valid |
| Fork cache48 | 63247 + 1024; see C | TBD | 102.164 tok/s | 10630 MiB | Valid heterogeneous cache evidence; output diverges |

TTFT is separate metadata; never turn it into prefill.

NP1 server-reported prompt eval: stock 3999.28 tok/s, fork cache0 4165.83 tok/s, cache48 4243.24 tok/s.

## Parallel results

Good-fixture NP4 geometry: four prompts tokenized to 7796-7798 tokens plus 512 completion, `c65536`, `b8192`, `ub4096`, F16 KV, `ncmoe20`, Nsight both.

| Run | TTFT range | Aggregate decode | Shared window | Peak VRAM | Profile / correctness |
| --- | ---: | ---: | ---: | ---: | --- |
| A stock: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-gemma-stock733-ncmoe20-np4-8kfixture` | 4379.0-6258.5 ms | 73.955 tok/s | 27.692 s | 12898 MiB | Valid; semantic pass; 648023 rows |
| B fork cache0: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-gemma-moe733-ncmoe20-cache0-np4-8kfixture` | Not retained | 74.661 tok/s | 27.431 s | 12898 MiB | Corresponding outputs exact-match A; semantic pass; same profile rows |
| C fork cache48: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-gemma-moe733-ncmoe20-cache48-np4-8kfixture` | 4158.7-5992.1 ms | 140.927 tok/s | 14.532 s | 13756 MiB | Valid; all coherent/task-relevant; 728441 rows |

C is 858 MiB (6.7%) above A and reports 90.6% higher aggregate decode. Cache overrides CPU placement, so C is heterogeneous cache evidence; any token difference is expected numerical-path divergence rather than a cache correctness defect.

NP4 TTFT-inclusive effective prefill: stock 4983.27 tok/s, fork cache0 4968.36 tok/s, cache48 5204.81 tok/s. This is a wall/TTFT-inclusive capacity metric, not prompt-kernel throughput.

## Correctness and execution path

Controls A, B, and C have valid completion evidence and profiles. A and B match exactly. C is coherent but differs because cache mode overrides `ncmoe` and uses GPU routed-expert computation; it is not exact-output or same-backend evidence. Grouped/cache counters remain pending.

## Nsight

Valid Nsight artifacts are preserved under the local A, B, and C paths above. For this NP4 fixture, A and B each report 648023 kernel rows; C reports 728441. The earlier NP1 controls report 123839 and 1400361 rows respectively. Transfer, staging, and graph interpretation remain pending.

## FreeToken contextual results

All rows below are `FreeToken contextual`, not direct stock/fork comparisons. The llama run used source `b6168db` (75 commits behind current `0c`), exact ggml-org GGUF SHA `d208665ab1cd3a69f7a9a4bc59430e8448c8093d9b06334f566ac59d6d504a03`, F16 KV, cache48, and ub4096. FreeToken used the `9db` model with Google QAT GGUF SHA `3eca...`, BF16, naive KV, offload, cache1440, and different prompt lengths. Empty-summary `ub8192` and `ub4096` rows are excluded.

| Fixture | llama.cpp context | FreeToken context |
| --- | --- | --- |
| NP1 | `ub4096`; 63247 + 1024; TTFT 15.812 s; decode 104.48 tok/s; peak 10291 MiB | `pf4096`; 63000 + 1024; TTFT 88.613 s; decode 105.65 tok/s; peak 11263 MiB; decode about 1.01x, but much worse TTFT |
| NP4 | aggregate 132.00 tok/s; peak 13429 MiB | aggregate 34.63 tok/s; peak 14295 MiB |
| NP8 | aggregate 122.54 tok/s; peak 13673 MiB | aggregate 48.46 tok/s; peak 14439 MiB |
| NP16 | aggregate 175.56 tok/s; peak 14997 MiB | aggregate 66.91 tok/s; peak 15803 MiB |

Parallel differences and the NP1 decode comparison are contextual only: packaging, precision, prompts, offload, and scheduling differ. The old current-fork rows are superseded for stock/fork claims by the exact current NP1/NP4 controls above, but remain useful as FreeToken context. MTP status and acceptance remain separate.

## Rejected calibrations

| Attempt | Rejection reason | Action |
| --- | --- | --- |
| First fork cache48 attempt: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-gemma-moe733-ncmoe20-cache48-c64k-nsys-both` | Nsight registration timeout before request; no output or profile. Teardown was clean. | Rejected; identical retry succeeded in the linked cache48 result |
| Prior 15K-prompt NP4 stock: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-gemma-stock733-ncmoe20-np4-c64k-b8192-ub4096-n512-nsys-both` | Stock continuation was garbled on the semantic fixture. | Reject for quality comparison; retain as systems-only evidence |
| Prior 15K-prompt NP4 fork cache0: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-gemma-moe733-ncmoe20-cache0-np4-c64k-b8192-ub4096-n512-nsys-both` | Fork continuation was also garbled on the semantic fixture. | Reject for quality comparison; retain as systems-only evidence; cache48 withheld |

## Conclusions

Controls A and B are aligned correctness/placement evidence requiring exact equality. C is coherent heterogeneous-placement/cache evidence near A's memory envelope; token differences are expected numerical-path divergence, not a cache correctness defect. Parallel and other required coverage remain pending; historical throughput remains contextual.
