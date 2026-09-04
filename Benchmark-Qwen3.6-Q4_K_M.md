# Qwen3.6 Q4_K_M report

Status: iterative and incomplete. Aligned NP1 controls and cache evidence are recorded below; parallel and other workload coverage remains pending. Model source: [Qwen3.6-35B-A3B Q4_K_M](https://huggingface.co/ggml-org/Qwen3.6-35B-A3B-GGUF/blob/main/Qwen3.6-35B-A3B-Q4_K_M.gguf).

## Provenance

| Item | Value |
| --- | --- |
| Stock commit / binary | `stock733905474`; binary `ab99c...55d7` |
| Fork commit / binary | `fork0c332d714`; binary `29afa...e81a2` |
| Prompt hash | `7388a8...` |
| Workload | 64K prompt + 512 completion; `c65536`, `b8192`, `ub8192`, F16 KV, NP1, deterministic, Nsight both; `ncmoe20` retained |
| GGUF SHA-256 / size | `671e47e0ec53c665d048b98c3ecbfd5236b5ca9c3e02ed19fc8f81f7b85140c7`; 20419565568 bytes |
| GPU / driver / CUDA | RTX5070Ti; driver `610.57.04`; CUDA toolkit `13.3 V13.3.73` |
| System RAM | `65160504 kB` (about 62 GiB) |
| Ceiling check | 15.5 GiB process VRAM maximum; no full-RAM runs |
| Evidence links | [Owner ledger](Owner-Verified-Benchmark-Evidence); artifacts TBD |

## Stock same-placement

Control A is the aligned stock baseline. Local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-qwen36-stock733-ncmoe20-c64k-b8192-ub8192-np1-n512-nsys-both`.

| Control | TTFT | Decode | Peak VRAM | Output SHA | Profile |
| --- | ---: | ---: | ---: | --- | --- |
| A: stock733905474 | 14545.8 ms | 42.793 tok/s | 15240 MiB | `46745679...` | Valid; 787896 kernel rows |

## Fork cache0 same-placement

Control B is the aligned fork cache0 baseline. Local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-qwen36-moe733-ncmoe20-cache0-c64k-b8192-ub8192-np1-n512-nsys-both`.

| Control | TTFT | Decode | Peak VRAM | Output SHA | Profile |
| --- | ---: | ---: | ---: | --- | --- |
| B: fork0c332d714 cache0 | 14094.2 ms | 35.923 tok/s | 14124 MiB | Same as A | Valid; 787896 kernel rows |

## Matched-VRAM cache-enabled

Control C is cache132 evidence. Local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-qwen36-moe733-ncmoe20-cache132-c64k-b8192-ub8192-np1-n512-nsys-both`.

| Variant | TTFT | Decode | Peak VRAM | Output SHA | Profile |
| --- | ---: | ---: | ---: | --- | --- |
| C: fork0c332d714 cache132 | 14293.0 ms | 111.620 tok/s (+160.8% vs A) | 14758 MiB | `40b34a78...` | Valid; 869896 kernel rows |

C is 482 MiB (3.2%) below A, so this is a close memory envelope, not a claim of perfect matching. Cache mode overrides `ncmoe` and runs routed experts on GPU. The divergent output is coherent and valid heterogeneous-placement/cache feature evidence, but is not exact-output or same-backend evidence. Full-GPU stock/fork comparisons elsewhere match exactly.

## NP1 prefill and decode

| Variant | Prompt/output | Batch/ubatch/KV | Prefill | Decode | VRAM | Status |
| --- | --- | --- | --- | --- | --- | --- |
| Stock | 64K + 512; see control A | TBD | TBD | 42.793 tok/s | 15240 MiB | Direct control, valid |
| Fork cache0 | 64K + 512; see control B | TBD | TBD | 35.923 tok/s | 14124 MiB | Direct control, valid |
| Fork cache132 | 64K + 512; see control C | TBD | TBD | 111.620 tok/s | 14758 MiB | Valid heterogeneous cache evidence; output diverges |

TTFT may be recorded separately. Do not derive prefill from TTFT.

## Parallel results

Use one section per fan-out so aggregate decode and tail TTFT are not confused with per-request decode. **NP values, geometry, rates, and VRAM: TBD.**

## Correctness and execution path

Controls A, B, and C have valid completion evidence and Nsight captures. A and B match exactly. C is coherent but differs because cache mode overrides `ncmoe` and moves routed expert computation to GPU; it is not exact-output or same-backend evidence. Route/path diagnostics and cache counters remain pending.

## Nsight

Valid Nsight artifacts are preserved under the local A, B, and C result paths above. A and B each report 787896 kernel rows; C reports 869896. Transfer, staging, and graph interpretation remain pending.

## FreeToken contextual results

Prior FreeToken results remain `FreeToken contextual` only because packaging, precision, and policy differ from this aligned run. They are not direct evidence for controls A, B, or C. Record benchmark version, prompt set, MTP/non-MTP mode, acceptance data, and resource geometry for any future row. **TBD.**

## Rejected calibrations

| Attempt | Reason | Reusable evidence? |
| --- | --- | --- |
| Stock733 `ncmoe18` calibration; local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-qwen36-stock733-ncmoe18-c64k-b8192-ub8192-np1-n512-nsys-both` | `c65536`, `b8192`, `ub8192`, NP1, 64K prompt + 512 completion. Loaded/peak VRAM was 15854 MiB, only 18 MiB below the 15.5 GiB ceiling. Health passed, then the request hit CUDA OOM at 10.012 s with no output. Nsight artifacts are partially nonempty but contain 0 kernel rows and no first output. Teardown was clean and locks were released. | No; calibration rejected and must not supply ratios or conclusions |
| Fork `cache256` diagnostic; local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-diagnostic-qwen36-moe733-ncmoe20-cache256-c64k-b8192-ub8192-np1-n512-nsys-both` | CUDA allocation failed at `cudaMalloc(150994944)`; no output or profile. A delayed Nsight capture became stuck and was overseer-cleaned; local artifacts were preserved. | No; diagnostic rejection |

## Conclusions

Pending complete direct coverage. No speedup or quality conclusion is valid while this page is incomplete.
