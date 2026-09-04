# Qwen3.6 Q4_K_M report

Status: iterative and incomplete. This page accepts direct stock/fork pairs and clearly labelled historical/contextual evidence only. Model source: [Qwen3.6-35B-A3B Q4_K_M](https://huggingface.co/ggml-org/Qwen3.6-35B-A3B-GGUF/blob/main/Qwen3.6-35B-A3B-Q4_K_M.gguf).

## Provenance

| Item | Value |
| --- | --- |
| Stock commit / binary | TBD |
| Fork commit / binary | TBD |
| GGUF hash and tokenizer | TBD |
| GPU, driver, CUDA, system RAM | TBD |
| Ceiling check | 15.5 GiB process VRAM maximum; no full-RAM runs |
| Evidence links | [Owner ledger](Owner-Verified-Benchmark-Evidence); artifacts TBD |

## Stock same-placement

Direct stock baseline. Record exact command, placement, cache disabled, prompt/output geometry, loaded/peak VRAM, RAM, prefill, decode, and artifact links. **Result: TBD.**

## Fork cache0 same-placement

Fork binary with `--moe-expert-cache-size 0`, otherwise identical to stock. This isolates fork overhead. **Result: TBD.**

## Matched-VRAM cache-enabled

Record cache slots and matched peak-VRAM target. Include cache hits/misses, H2D bytes, selected path, and headroom. Reject any run at or above the process ceiling. **Result: TBD.**

## NP1 prefill and decode

| Variant | Prompt/output | Batch/ubatch/KV | Prefill | Decode | VRAM | Status |
| --- | --- | --- | --- | --- | --- | --- |
| Stock | TBD | TBD | TBD | TBD | TBD | Direct, pending |
| Fork cache0 | TBD | TBD | TBD | TBD | TBD | Direct, pending |
| Fork cache enabled | TBD | TBD | TBD | TBD | TBD | Direct, pending |

TTFT may be recorded separately. Do not derive prefill from TTFT.

## Parallel results

Use one section per fan-out so aggregate decode and tail TTFT are not confused with per-request decode. **NP values, geometry, rates, and VRAM: TBD.**

## Correctness and execution path

Record exact output accounting, stop reason, semantic comparison, route/path diagnostics, grouped eligibility or cached `mul_mat_id` fallback, and any refusal. **TBD.**

## Nsight

Record report and SQLite paths, capture scope, CUDA kernel rows, H2D transfers, staging waits, and graph capture/replay status. **TBD.**

## FreeToken contextual results

Label every row `FreeToken direct` or `FreeToken contextual`. Record benchmark version, prompt set, MTP/non-MTP mode, acceptance data, and resource geometry. No result is entered until provenance is preserved. **TBD.**

## Rejected calibrations

| Attempt | Reason | Reusable evidence? |
| --- | --- | --- |
| Stock733 `ncmoe18` calibration; local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-qwen36-stock733-ncmoe18-c64k-b8192-ub8192-np1-n512-nsys-both` | `c65536`, `b8192`, `ub8192`, NP1, 64K prompt + 512 completion. Loaded/peak VRAM was 15854 MiB, only 18 MiB below the 15.5 GiB ceiling. Health passed, then the request hit CUDA OOM at 10.012 s with no output. Nsight artifacts are partially nonempty but contain 0 kernel rows and no first output. Teardown was clean and locks were released. | No; calibration rejected and must not supply ratios or conclusions |

## Conclusions

Pending complete direct coverage. No speedup or quality conclusion is valid while this page is incomplete.
