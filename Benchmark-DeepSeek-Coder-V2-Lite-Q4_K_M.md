# DeepSeek Coder V2 Lite Q4_K_M report

Status: iterative and incomplete. Controls A and B are accepted; cache-enabled, parallel, and contextual coverage remains pending. Model source: [DeepSeek-Coder-V2-Lite-Instruct Q4_K_M](https://huggingface.co/bartowski/DeepSeek-Coder-V2-Lite-Instruct-GGUF/blob/main/DeepSeek-Coder-V2-Lite-Instruct-Q4_K_M.gguf).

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

Record cache slots, peak VRAM/headroom, cache diagnostics, source mode, and selected path. **Result: TBD.**

## NP1 prefill and decode

| Variant | Prompt/output, batch, ubatch, KV | Prefill | Decode | VRAM/RAM | Status |
| --- | --- | --- | --- | --- | --- |
| Stock | c16384 aligned NP1 geometry; see control A | Not captured | 6.097 tok/s | 8222 MiB | Direct control, valid |
| Fork cache0 | c16384 aligned NP1 geometry; see control B | Not captured | 6.054 tok/s | 8222 MiB | Direct control, valid |
| Fork cache enabled | TBD | TBD | TBD | TBD | Direct, pending |

TTFT is independent metadata and cannot stand in for prefill.

## Parallel results

Add one narrow entry per fan-out. Include aggregate and per-request decode, tail TTFT, exact geometry, and peak VRAM. **TBD.**

## Correctness and execution path

Record exact output and stop reason, semantic comparison, grouped/cache fallback, and any refusal. **TBD.**

## Nsight

Controls A and B each have valid `capture.nsys-rep` and `capture.sqlite` artifacts in their linked immutable result directories. Detailed kernel, transfer, staging, and graph interpretation remains pending. The cache-enabled leg is not accepted yet.

## FreeToken contextual results

Use `FreeToken direct` only for a matched pair; otherwise use `FreeToken contextual`. Keep MTP/non-MTP and acceptance data separate. **TBD.**

## Rejected calibrations

| Attempt | Rejection reason | Action |
| --- | --- | --- |
| Stock aligned calibration: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-deepseek-stock733-ncmoe20-c64k-b8192-ub512-np1-n512-nsys-both` | `c65536` with F16 KV attempted a 17,280 MiB CUDA KV allocation and failed before health/request. Recorded peak 3,520 MiB is not workload peak. No profile or SQLite was produced; teardown was clean. | Superseded by accepted c16384 controls A/B |
| C: fork cache4; local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-deepseek-moe733-cache4-c16k-b8192-ub512-np1-n512-nsys-both` | Peak 6406 MiB and decode 6.487 tok/s were observed, but a placement override warning means it is not a matched-placement control. Output SHA `f6cd451d...` differs from controls A/B. This was not the authorized cache24 leg. | Reject for comparison; no ratio or conclusion |

## Conclusions

Pending cache-enabled and parallel direct measurements. No result is inferred from another DeepSeek model.
