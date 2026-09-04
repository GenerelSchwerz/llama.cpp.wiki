# DeepSeek Coder V2 Lite Q4_K_M report

Status: iterative and incomplete. NP1 and NP4 cache evidence is recorded below; broader coverage remains pending. Model source: [DeepSeek-Coder-V2-Lite-Instruct Q4_K_M](https://huggingface.co/bartowski/DeepSeek-Coder-V2-Lite-Instruct-GGUF/blob/main/DeepSeek-Coder-V2-Lite-Instruct-Q4_K_M.gguf).

## Provenance

| Item | Value |
| --- | --- |
| Model/GGUF SHA-256 | `603bd3f8a0281d16571da7c08bd661ee17ff0d1be6fcbd1b42242da257ef0bb8` |
| Stock aligned worktree commit | `7339054744f109c4cd89b75689dbb8a2c154d60e` |
| Stock binary SHA-256 | `ab99c9295cf2beb0b35e111bd46925e682615589277f8a29c39ed4b9a76755d7` |
| Fork branch and commit | `origin/moe-cache` at `0c332d7146296ab6d3192e727c35f9c0be486cd9` |
| Fork binary SHA-256 | `29afa71b27b2cd26a8129fc3e6347d3a49d6e1f77bac942657f25e6dc61e81a2` |
| GPU, driver, CUDA, system RAM | TBD |
| Ceiling check | 15.5 GiB process VRAM maximum; no full-RAM runs |
| Historical evidence | None entered; direct pair TBD |

## Stock same-placement

Control A is a valid aligned stock placement/correctness control. Local immutable result directory: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-deepseek-stock733-ncmoe20-c16k-b8192-ub512-np1-n512-nsys-both`.

| Control | TTFT | Decode | Peak VRAM | Output SHA | Nsight / teardown |
| --- | ---: | ---: | ---: | --- | --- |
| A: stock733 | 21499.9 ms | 6.097 tok/s | 8222 MiB | `0fddb0b2...` | Valid Nsight; clean teardown |

## Fork cache0 same-placement

Control B is a valid aligned fork `cache0` placement/correctness control. Local immutable result directory: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-deepseek-moe733-cache0-c16k-b8192-ub512-np1-n512-nsys-both`.

| Control | TTFT | Decode | Peak VRAM | Output SHA | Nsight / teardown |
| --- | ---: | ---: | ---: | --- | --- |
| B: fork0c cache0 | 21029.1 ms | 6.054 tok/s | 8222 MiB | `0fddb0b2...` | Valid Nsight; clean teardown |

## Matched-VRAM cache-enabled

NP1 cache24 local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-deepseek-moe733-cache24-np1-c16k`.

| Variant | Geometry | TTFT | Decode | Wall | Peak VRAM | Output / profile |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| C: fork cache24 | 8099 + 512; `c16384`, `b8192`, `ub512`, F16, `ncmoe20` | 21541.3 ms | 7.036 tok/s (+15.4% vs A) | 94.169 s | 9206 MiB | Coherent `f6cd451d...`; valid profile, 444479 rows; clean teardown |

C is 984 MiB (12.0%) above stock A. The same output SHA as rejected cache4, despite different capacity, supports placement/backend drift rather than slot-capacity drift, but does not prove it.

## NP1 prefill and decode

| Variant | Prompt/output, batch, ubatch, KV | Prefill | Decode | VRAM/RAM | Status |
| --- | --- | --- | --- | --- | --- |
| Stock | c16384 aligned NP1 geometry; see control A | Not captured | 6.097 tok/s | 8222 MiB | Direct control, valid |
| Fork cache0 | c16384 aligned NP1 geometry; see control B | Not captured | 6.054 tok/s | 8222 MiB | Direct control, valid |
| Fork cache24 | c16384; see NP1 cache24 evidence | Not captured | 7.036 tok/s | 9206 MiB | Heterogeneous cache evidence, valid |

TTFT is independent metadata and cannot stand in for prefill.

NP1 server-reported prompt eval: stock 377.12 tok/s, fork cache0 385.55 tok/s, cache24 376.40 tok/s.

## Parallel results

NP4 systems evidence uses four 2278-2281 + 512 prompts, `c16384`, `b8192`, `ub512`, F16, `ncmoe20`.

| Run | Aggregate decode | Shared window | Peak VRAM | Profile |
| --- | ---: | ---: | ---: | --- |
| Stock: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-deepseek-stock733-ncmoe20-np4-c16k` | 15.159 tok/s | 135.097 s | 8224 MiB | 453897 rows |
| Fork cache0: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-deepseek-moe733-ncmoe20-cache0-np4-c16k` | 14.990 tok/s | 136.622 s | 8224 MiB | 453922 rows |
| Fork cache24: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-deepseek-moe733-ncmoe20-cache24-np4-c16k` | 15.772 tok/s (+4.0%) | 129.846 s | 9208 MiB (+984 MiB) | 519748 rows |

These NP4 rates are systems-only. Stock req3 was off-task; cache0 was task-directed but truncated/padded; cache24 req2 drifted and req3 was off-task. Do not treat this fixture as a quality pass or cache-specific semantic conclusion.

NP4 TTFT-inclusive effective prefill: stock 744.84 tok/s, fork cache0 750.94 tok/s, cache24 695.68 tok/s. This uses actual prompt-token sum divided by maximum request TTFT and is not prompt-kernel throughput.

## Correctness and execution path

NP1 C is coherent; its output difference is expected numerical-path divergence from heterogeneous placement, not a cache correctness defect. NP4 is systems-only because of the semantic audit above; path and cache diagnostics remain pending.

## Nsight

Controls A and B and NP1 C have valid Nsight artifacts in their local result directories; NP1 C reports 444479 rows. NP4 profiles are preserved at the local paths in the Parallel results table and report 453897, 453922, and 519748 rows. Detailed transfer, staging, and graph interpretation remains pending.

## FreeToken contextual results

Use `FreeToken direct` only for a matched pair; otherwise use `FreeToken contextual`. Keep MTP/non-MTP and acceptance data separate. **TBD.**

## Rejected calibrations

| Attempt | Rejection reason | Action |
| --- | --- | --- |
| Stock aligned calibration: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-deepseek-stock733-ncmoe20-c64k-b8192-ub512-np1-n512-nsys-both` | `c65536` with F16 KV attempted a 17,280 MiB CUDA KV allocation and failed before health/request. Recorded peak 3,520 MiB is not workload peak. No profile or SQLite was produced; teardown was clean. | Superseded by accepted c16384 controls A/B |
| C: fork cache4; local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-deepseek-moe733-cache4-c16k-b8192-ub512-np1-n512-nsys-both` | Peak 6406 MiB and decode 6.487 tok/s were observed, but a placement override warning means it is not a matched-placement control. Output SHA `f6cd451d...` differs from controls A/B. This was not the authorized cache24 leg. | Reject for comparison; no ratio or conclusion |

## Conclusions

NP1 cache24 and NP4 systems evidence are recorded, while broader direct coverage and semantic-quality comparisons remain pending. No result is inferred from another DeepSeek model.
