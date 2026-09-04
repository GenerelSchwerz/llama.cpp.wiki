# Nemotron 3.5 Lightning 30B A3B Q4_K_M report

Status: iterative and incomplete. NP1 controls are recorded below; cache-enabled compatibility, parallel, and FreeToken coverage remain pending. Model source: [NVIDIA Nemotron 3.5 Lightning 30B A3B Q4_K_M](https://huggingface.co/AtomicChat/NVIDIA-Nemotron-3.5-Lightning-30B-A3B-GGUF/blob/main/NVIDIA-Nemotron-3.5-Lightning-30B-A3B-Q4_K_M.gguf).

## Provenance

| Item | Value |
| --- | --- |
| Model/GGUF SHA-256 | `a43d525e01085c6c90ade0c9789a8b85f19a89a8051aa87672835e968d643db3` |
| Stock / fork builds | Same aligned stock733 / fork0c comparison builds |
| Workload | NP1; 7515 + 512; `c32768`, `b8192`, `ub4096`, F16 KV, `ncmoe24`, Nsight both |
| Ceiling check | 15.5 GiB process VRAM maximum; no full-RAM runs |

## Stock same-placement

Control A is valid. Local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-sanity-nemotron-stock733-ncmoe24-c32k`.

| Control | TTFT | Decode | Wall | Peak VRAM | Output / profile |
| --- | ---: | ---: | ---: | ---: | --- |
| A: stock733 | 1357.4 ms | 55.773 tok/s | 10.520 s | 15712 MiB | `a8ccd...`; valid, 375637 rows |

A is only 160 MiB below the process ceiling; this is a tight configuration.

## Fork cache0 same-placement

Control B is valid with output and profile parity. Local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-sanity-nemotron-moe733-ncmoe24-cache0-c32k`.

| Control | TTFT | Decode | Wall | Peak VRAM | Output / profile |
| --- | ---: | ---: | ---: | ---: | --- |
| B: fork0c cache0 | 1341.5 ms | 56.557 tok/s | 10.377 s | 15510 MiB | Same output as A; valid profile parity |

## Matched-VRAM cache-enabled

Cache48 is a fail-closed compatibility-gap result, not a cache performance result. Local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-sanity-nemotron-moe733-ncmoe24-cache48-c32k`.

The run loaded at 10916 MiB and peaked at 11716 MiB. It produced one output event, then failed during compute after caching a grouped certificate with `cached_mmid46`, `coverage=dormant_layout(4)`, `semantic_group0`, `layout3`, `domain1`, `role2`, and `blk.1.ffn_up_exps.weight`. No valid profile was produced; teardown was clean. No tuning or fallback was attempted.

## NP1 prefill and decode

| Variant | Prompt/output and placement | Prefill | Decode | Peak VRAM | Status |
| --- | --- | --- | --- | --- | --- |
| Stock | 7515 + 512; see A | TBD | 55.773 tok/s | 15712 MiB | Direct control, valid |
| Fork cache0 | 7515 + 512; see B | TBD | 56.557 tok/s | 15510 MiB | Direct control, valid |
| Fork cache48 | 7515 + 512; see compatibility result | TBD | Not reported | 11716 MiB peak | Fail-closed compatibility gap |

TTFT is separate metadata and is not converted into a prefill rate.

NP1 server-reported prompt eval: stock 5584.48 tok/s, fork cache0 5649.90 tok/s. Cache-enabled prompt eval is not reported because cache48 failed closed.

## Parallel results

Parallel coverage: **TBD.**

## Correctness and execution path

A and B have valid output/profile parity. Cache48 is not accepted as a performance or correctness result beyond demonstrating fail-closed behavior after one output event; no fallback or tuning path was attempted.

## Nsight

A and B have valid local profile artifacts. Cache48 has no valid profile. Detailed transfer, staging, and graph interpretation remains pending.

## FreeToken contextual results

No FreeToken result is entered. Future rows must be labelled `FreeToken direct` or `FreeToken contextual` with packaging, precision, policy, and geometry recorded.

## Rejected calibrations

| Attempt | Rejection reason | Action |
| --- | --- | --- |
| Cache48 compatibility run | Grouped certificate coverage did not support the encountered dormant layout/role; compute failed after one output event. No valid profile. | Reject as cache performance result; compatibility work pending |

## Conclusions

Stock A and fork cache0 B are valid NP1 controls. Cache48 demonstrates a fail-closed compatibility gap, not a cache speed result. Parallel and FreeToken coverage remain incomplete.
