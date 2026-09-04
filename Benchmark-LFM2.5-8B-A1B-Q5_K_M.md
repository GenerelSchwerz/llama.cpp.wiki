# LFM2.5 8B A1B Q5_K_M and Q3_K_M report

Status: iterative and incomplete. Q5 and Q3 NP1 evidence is recorded below; parallel and FreeToken coverage remains pending. Model source: [LFM2.5-8B-A1B Q5_K_M](https://huggingface.co/AtomicChat/LFM2.5-8B-A1B-GGUF/blob/main/lfm25-8b-a1b-Q5_K_M.gguf).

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

Q5 NP1 server-reported prompt eval: stock 15282.83 tok/s, fork cache0 17038.64 tok/s, cache12 13858.37 tok/s.

## Parallel results

Q5 NP4 geometry: four 8K task prompts plus 512 completion, `c65536`, `b8192`, `ub4096`, F16 KV, full GPU, Nsight both.

| Run | Aggregate decode | Shared window | Peak VRAM | Profile / status |
| --- | ---: | ---: | ---: | --- |
| A stock: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-lfm25q5-stock733-np4-c64k` | 599.225 tok/s | 3.418 s | 7468 MiB | Semantic/accounting pass; 286370 rows |
| B fork cache0: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-lfm25q5-moe733-cache0-np4-c64k` | 603.819 tok/s | 3.392 s | 7468 MiB | Semantic pass; hashes order-sensitive; 286384 rows |
| C fork cache12: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-lfm25q5-moe733-cache12-np4-c64k` | Not reported | Not reported | 4414 MiB (loaded 4188 MiB) | All requests failed before completion; partial profile only |

Q5 NP4 TTFT-inclusive effective prefill: stock 20294.98 tok/s, fork cache0 20207.87 tok/s. Cache12 failed, so no effective-prefill value is reported. This is wall/TTFT-inclusive capacity, not prompt-kernel throughput.

## Correctness and execution path

NP1 Q3 and Q5 stock/cache0/cache12 runs are supported and exact. For Q5 NP4, A and B pass semantic/accounting checks, with B hashes remaining order-sensitive. C is a fail-closed compatibility gap: every request failed before completion after a grouped certificate reported `semantic_group21`, `layout1`, `domain1`, tensor `blk.23.ffn_gate_exps.weight`, and `graph=geometry(5)`, followed by compute/HTTP errors. There is no valid C ratio or output; the partial profile and clean teardown are retained.

## Nsight

Valid NP4 Nsight artifacts are preserved in the local result paths above. A reports 286370 rows and B 286384; C has only a partial profile and no accepted completion. The earlier NP1 C profile reports 295576 rows. Transfer, staging, and graph interpretation remain pending.

## FreeToken contextual results

No FreeToken result is entered. Any future result must be labelled `FreeToken direct` or `FreeToken contextual`, with packaging, precision, policy, and geometry recorded.

## Rejected calibrations

| Attempt | Rejection reason | Action |
| --- | --- | --- |
| NP1 controls | All reported NP1 controls completed cleanly without errors | Retain as valid evidence |
| Q5 NP4 cache12: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-lfm25q5-moe733-cache12-np4-c64k` | All requests failed before completion after grouped certificate `semantic_group21`, `layout1`, `domain1`, tensor `blk.23.ffn_gate_exps.weight`, `graph=geometry(5)`, then compute/HTTP errors. Partial profile only; no ratio or output. Teardown was clean. | Fail-closed compatibility gap; no cache performance result |

## Conclusions

NP1 A/B/C are valid direct evidence. Cache12 trades substantial VRAM reduction for lower speed on a model that already fits the full GPU. Parallel and FreeToken coverage remain incomplete; Q3 NP1 evidence is documented in the companion section.

## Q3_K_M companion

Status: NP1 complete; parallel and FreeToken coverage remains pending. Model source: [LFM2.5-8B-A1B Q3_K_M](https://huggingface.co/AtomicChat/LFM2.5-8B-A1B-GGUF/blob/main/lfm25-8b-a1b-Q3_K_M.gguf); GGUF SHA-256: `593b211efe50169e13f4ec81a0889956d9024e61bd3a162d7635928665d2bf38`.

Common workload: 64420 + 512, `c65536`, `b8192`, `ub4096`, F16 KV, NP1, full GPU. Local artifacts are preserved as code paths.

| Variant | Local artifact path | Peak VRAM | TTFT | Decode | Wall | Profile / output |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| A stock733 | `/home/gencoolpc/moe-cache-tests/results/ab-sanity-lfm25q3-stock733-np1-c64k` | 6020 MiB | 4452.6 ms | 290.445 tok/s | 6.214 s | Valid; 273004 rows; `a1b464...` |
| B fork cache0 | `/home/gencoolpc/moe-cache-tests/results/ab-sanity-lfm25q3-moe733-cache0-np1-c64k` | 5508 MiB | 4014.2 ms | 286.105 tok/s | 5.802 s | Valid; 273004 rows; same output as A |
| C fork cache12 | `/home/gencoolpc/moe-cache-tests/results/ab-sanity-lfm25q3-moe733-cache12-np1-c64k` | 3516 MiB (-2504 MiB, -41.6%) | 4547.5 ms | 170.600 tok/s (-41.3%) | 7.545 s | Valid; 295576 rows; same output as A |

All Q3 legs completed cleanly with exact matching output SHA. An idle-slots/cache-RAM warning is unrelated to these results; execution remained clean. Cache12 is a VRAM/speed tradeoff, not a speed win. Q3 parallel, Q3 prefill, and Q3 FreeToken measurements remain pending.

Q3 NP1 server-reported prompt eval: stock 14592.23 tok/s, fork cache0 16203.74 tok/s, cache12 14282.61 tok/s.
