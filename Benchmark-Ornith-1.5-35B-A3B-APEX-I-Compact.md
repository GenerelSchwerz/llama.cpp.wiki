# Ornith 1.5 35B A3B APEX I-Compact report

Status: iterative and incomplete. Target-only NP1 and NP4 evidence is recorded below; MTP, parallel expansion, and FreeToken coverage remain contextual or pending. Model source: [Ornith APEX MTP I-Compact](https://huggingface.co/mudler/Ornith-1.5-35B-A3B-APEX-MTP-GGUF/blob/main/Ornith-1.5-35B-A3B-APEX-MTP-I-Compact.gguf).

## Provenance

| Item | Value |
| --- | --- |
| Model/GGUF SHA-256 | `67e6cdff678e67180d3cd4eef55277277563319057de287b8855c4d1fbff4165` |
| Workload | Target-only, no speculation; NP1 64895 + 512, `c65536`, `b8192`, `ub8192`, F16 KV, `ncmoe30` |
| Ceiling check | 15.5 GiB process VRAM maximum; no full-RAM runs |

## Stock same-placement

Control A local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-sanity-ornith-stock733-ncmoe30-c64k`.

| Control | TTFT | Decode | Wall | Peak VRAM | Output / profile |
| --- | ---: | ---: | ---: | ---: | --- |
| A: stock733 | 15731.3 ms | 35.964 tok/s | 29.941 s | 9836 MiB | `c808...`; coherent/truncated; 767516 rows |

## Fork cache0 same-placement

Control B local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-sanity-ornith-moe733-ncmoe30-cache0-c64k`.

| Control | TTFT | Decode | Wall | Peak VRAM | Output / profile |
| --- | ---: | ---: | ---: | ---: | --- |
| B: fork cache0 | 15171.7 ms | 35.128 tok/s | 29.719 s | 8706 MiB | Same as A; coherent; profile rows match |

## Matched-VRAM cache-enabled

Control C local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-sanity-ornith-moe733-ncmoe30-cache48-c64k`.

| Variant | TTFT | Decode | Wall | Peak VRAM | Output / profile |
| --- | ---: | ---: | ---: | ---: | --- |
| C: fork cache48 | 14667.9 ms | 86.877 tok/s (+141.6% vs A) | 20.551 s | 7810 MiB (-2026 MiB, -20.6%) | `8680...`; coherent; 869996 rows |

C uses heterogeneous placement, so any token difference is expected numerical-path divergence; coherent output is the relevant quality check. Exact equality remains required for same/full-GPU comparisons.

## NP1 prefill and decode

| Variant | Prompt/output and placement | Prefill | Decode | Peak VRAM | Status |
| --- | --- | --- | --- | --- | --- |
| Stock | 64895 + 512; see A | TBD | 35.964 tok/s | 9836 MiB | Direct control, valid |
| Fork cache0 | 64895 + 512; see B | TBD | 35.128 tok/s | 8706 MiB | Direct control, valid |
| Fork cache48 | 64895 + 512; see C | TBD | 86.877 tok/s | 7810 MiB | Valid heterogeneous cache evidence |

TTFT is separate metadata and is not converted into a prefill rate.

NP1 server-reported prompt eval: stock 4137.34 tok/s, fork cache0 4290.54 tok/s, cache48 4438.56 tok/s.

## Parallel results

NP4 geometry: four 7288 + 512 prompts, `c65536`, `b8192`, `ub4096`, target-only.

| Run | TTFT range | Aggregate decode | Shared window | Peak VRAM | Profile / semantic status |
| --- | ---: | ---: | ---: | ---: | --- |
| Stock: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-ornith-stock733-ncmoe30-np4-c64k` | 4940.7-7111.1 ms | 78.617 tok/s | 26.050 s | 8168 MiB | 889879 rows; semantic pass |
| Fork cache0: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-ornith-moe733-ncmoe30-cache0-np4-c64k` | Not retained | 78.561 tok/s | 26.069 s | 8168 MiB | 886642 rows; semantic pass |
| Fork cache48: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-ornith-moe733-ncmoe30-cache48-np4-c64k` | 4966.2-6910.2 ms | 150.011 tok/s (+90.8%) | 13.652 s | 7256 MiB (-912 MiB, -11.2%) | 993794 rows; semantic pass |

## Correctness and execution path

Current target-only A/B/C runs are coherent, and NP4 rows pass the semantic audit. Cache results remain heterogeneous CPU/GPU placement evidence. Historical MTP is separate evidence below and must not be merged into these direct ratios.

NP4 TTFT-inclusive effective prefill: stock 4099.50 tok/s, fork cache0 4155.51 tok/s, cache48 4218.70 tok/s. This is wall/TTFT-inclusive capacity, not prompt-kernel throughput.

## Nsight

Valid local Nsight artifacts are preserved in the NP1 and NP4 paths above. Profile interpretation beyond the recorded row counts remains pending.

## FreeToken contextual results

No direct FreeToken result is entered. Historical target-only versus MTP-depth-one evidence from [Owner-verified benchmark evidence](Owner-Verified-Benchmark-Evidence) is contextual: target decode 86.33 tok/s at 7296 MiB versus MTP1 99.64 tok/s at 9246 MiB, with +15.4% decode, +1950 MiB peak, and -7.5% server prefill. It uses a different build/workload and is not a current direct ratio.

## Rejected calibrations

| Attempt | Rejection reason | Action |
| --- | --- | --- |
| None recorded for current target-only A/B/C | Current reported runs completed with semantic pass | Continue MTP/FreeToken and broader coverage separately |

## Conclusions

Target-only NP1 and NP4 A/B/C are documented. Cache48 shows a heterogeneous-placement/cache tradeoff with lower VRAM and higher decode in these fixtures. Historical MTP is contextual and not interchangeable with current target-only results.
