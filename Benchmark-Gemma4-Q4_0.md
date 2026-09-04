# Gemma4 Q4_0 report

Status: iterative and incomplete. Model source: [Gemma-4-26B-A4B-it Q4_0](https://huggingface.co/ggml-org/gemma-4-26B-A4B-it-GGUF/blob/main/gemma-4-26B-A4B-it-Q4_0.gguf).

## Provenance

| Item | Value |
| --- | --- |
| Stock and fork commits / binaries | TBD |
| GGUF hash and tokenizer | TBD |
| GPU, driver, CUDA, system RAM | TBD |
| Ceiling check | 15.5 GiB process VRAM maximum; no full-RAM runs |
| Existing evidence | [Historical Gemma fan-out matrix](Owner-Verified-Benchmark-Evidence#published-gemma-4-fan-out-matrix); direct pair TBD |

## Stock same-placement

Record the exact stock command and same-placement geometry. **Result: TBD.**

## Fork cache0 same-placement

Run the fork with cache size zero, with every other setting held constant. **Result: TBD.**

## Matched-VRAM cache-enabled

Record cache slots, peak VRAM, headroom, cache diagnostics, and path. **Result: TBD.**

## NP1 prefill and decode

| Variant | Geometry and memory | Prefill | Decode | Correctness | Status |
| --- | --- | --- | --- | --- | --- |
| Stock | TBD | TBD | TBD | TBD | Direct, pending |
| Fork cache0 | TBD | TBD | TBD | TBD | Direct, pending |
| Fork cache enabled | TBD | TBD | TBD | TBD | Direct, pending |

TTFT is separate metadata; never turn it into prefill.

## Parallel results

Add separate narrow entries for each planned fan-out. Report aggregate decode, per-request range, tail TTFT, and peak VRAM. **TBD.**

## Correctness and execution path

Record exact token/stop accounting, semantic status, grouped versus cached path, and refusals. **TBD.**

## Nsight

Record profile paths, CUDA rows, transfer/staging activity, and graph status. **TBD.**

## FreeToken contextual results

Use explicit `FreeToken direct` or `FreeToken contextual` labels. Record MTP status and acceptance separately. **TBD.**

## Rejected calibrations

| Attempt | Rejection reason | Action |
| --- | --- | --- |
| TBD | Ceiling, mismatch, correctness, or missing evidence | Rerun only if repaired |

## Conclusions

Pending direct pair and full required coverage. Historical throughput is not a direct fork comparison.
