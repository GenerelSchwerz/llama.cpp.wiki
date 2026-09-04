# LFM2.5 8B A1B Q5_K_M report

Status: iterative and incomplete. NP1 evidence is recorded below; parallel, Q3, and FreeToken coverage remains pending. Model source: [LFM2.5-8B-A1B Q5_K_M](https://huggingface.co/AtomicChat/LFM2.5-8B-A1B-GGUF/blob/main/lfm25-8b-a1b-Q5_K_M.gguf).

## Provenance

| Item | Value |
| --- | --- |
| Model/GGUF SHA-256 | `d547400a4486771d93ca195204965b172ae2c0ca2dbd3344fa7f44b4b2c716c3` |
| Stock build / binary | `stock733905474`; same aligned binary as the comparison controls |
| Fork build / binary | `fork0c332d714`; same aligned binary as the comparison controls |
| Host | Same RTX5070Ti host, driver/CUDA/RAM as the aligned comparison controls |
| Prompt hash | `7388a8...` |
| Workload | NP1; 64420 + 512; `c65536`, `b8192`, `ub4096`, F16 KV, full GPU, deterministic, Nsight both |
| Ceiling check | 15.5 GiB process VRAM maximum; no full-RAM runs |

## Stock same-placement

Control A is valid, clean, and error-free. Local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-sanity-lfm25-stock733-np1-c64k`.

| Control | TTFT | Decode | Wall | Peak VRAM | Output | Status |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| A: stock733905474 | 4253.2 ms | 273.787 tok/s | 6.122 s | 7852 MiB | `3aa1ff07...` | Valid; clean; no errors |

## Fork cache0 same-placement

Control B is valid, clean, and error-free. Local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-sanity-lfm25-moe733-cache0-np1-c64k`.

| Control | TTFT | Decode | Wall | Peak VRAM | Output | Status |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| B: fork0c332d714 cache0 | 3819.1 ms | 271.150 tok/s (-1.0% vs A) | 5.706 s | 7340 MiB | Same as A | Valid; clean; no errors |

## Matched-VRAM cache-enabled

Control C is cache12 evidence. Local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-sanity-lfm25-moe733-cache12-np1-c64k`.

| Variant | TTFT | Decode | Wall | Peak VRAM | Output | Profile |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| C: fork0c332d714 cache12 | 4685.2 ms | 150.198 tok/s (-45.1% vs A) | 8.089 s | 4288 MiB (-3564 MiB, -45.4% vs A) | Same as A | Valid; 295576 rows; clean |

The model already fits on the full GPU. Cache12 is therefore a VRAM/speed tradeoff, not a speed win or a necessary fit mechanism.

## NP1 prefill and decode

| Variant | Prompt/output and placement | Prefill | Decode | Peak VRAM | Status |
| --- | --- | --- | --- | --- | --- |
| Stock | 64420 + 512; full GPU; see A | TBD | 273.787 tok/s | 7852 MiB | Direct control, valid |
| Fork cache0 | 64420 + 512; full GPU; see B | TBD | 271.150 tok/s | 7340 MiB | Direct control, valid |
| Fork cache12 | 64420 + 512; cache enabled; see C | TBD | 150.198 tok/s | 4288 MiB | Valid VRAM/speed tradeoff |

TTFT is separate metadata and is not converted into a prefill rate.

## Parallel results

NP4 and other parallel coverage: **TBD.**

## Correctness and execution path

Controls A, B, and C are valid, clean, and error-free with exact matching output between all three. Cache12 is not a speed win because this model already fits full GPU placement.

## Nsight

Valid Nsight artifacts are preserved in the local result paths above. C reports 295576 kernel rows; A and B row counts are TBD. Transfer, staging, and graph interpretation remain pending.

## FreeToken contextual results

No FreeToken result is entered. Any future result must be labelled `FreeToken direct` or `FreeToken contextual`, with packaging, precision, policy, and geometry recorded.

## Rejected calibrations

| Attempt | Rejection reason | Action |
| --- | --- | --- |
| None recorded | All reported NP1 controls completed cleanly without errors | Continue with pending parallel/Q3/FreeToken coverage |

## Conclusions

NP1 A/B/C are valid direct evidence. Cache12 trades substantial VRAM reduction for lower speed on a model that already fits the full GPU. Parallel, Q3, and FreeToken coverage remain incomplete.
