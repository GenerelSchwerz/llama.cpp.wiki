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
| Evidence links | [Owner ledger](Owner-Verified-Benchmark-Evidence); local artifact paths are recorded per result |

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

C is 482 MiB (3.2%) below A, so this is a close memory envelope, not a claim of perfect matching. Cache mode overrides `ncmoe` and runs routed experts on GPU. The differing output is expected numerical-path divergence from heterogeneous placement; it is coherent and valid cache feature evidence. Exact equality remains required for same/full-GPU comparisons, and full-GPU stock/fork comparisons elsewhere match exactly.

## NP1 prefill and decode

| Variant | Prompt/output | Batch/ubatch/KV | Prefill | Decode | VRAM | Status |
| --- | --- | --- | --- | --- | --- | --- |
| Stock | 64K + 512; see control A | TBD | TBD | 42.793 tok/s | 15240 MiB | Direct control, valid |
| Fork cache0 | 64K + 512; see control B | TBD | TBD | 35.923 tok/s | 14124 MiB | Direct control, valid |
| Fork cache132 | 64K + 512; see control C | TBD | TBD | 111.620 tok/s | 14758 MiB | Valid heterogeneous cache evidence; output diverges |

TTFT may be recorded separately. Do not derive prefill from TTFT.

NP1 server-reported prompt eval: stock 4420.26 tok/s, fork cache0 4562.88 tok/s, cache132 4499.21 tok/s.

## Parallel results

NP4 geometry for all rows: four 7288 + 512 prompts, `c65536`, `b8192`, `ub4096`, F16 KV, `ncmoe20`, deterministic, Nsight both.

| Run | TTFT range | Aggregate decode | Shared window | Peak VRAM | Profile / output |
| --- | ---: | ---: | ---: | ---: | --- |
| Stock A: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-qwen36-stock733-ncmoe20-np4-c64k-b8192-ub4096-n512-nsys-both` | 4353.3-6239.8 ms | 96.919 tok/s | 21.131 s | 13634 MiB | Valid; 910699 rows; all coherent |
| Stock A exact repro: `/home/gencoolpc/moe-cache-tests/results/ab-diagnostic-qwen36-stock733-ncmoe20-np4-c64k-repro` | Not retained | 96.314 tok/s | 21.264 s | 13634 MiB | Same peak/rows; all coherent; hashes and slot order changed |
| Fork B cache0: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-qwen36-moe733-ncmoe20-cache0-np4-c64k-b8192-ub4096-n512-nsys-both` | Not retained | 96.190 tok/s | 21.291 s | 13634 MiB | Valid; first trial had two task refusals |
| Fork B cache0 exact repro: `/home/gencoolpc/moe-cache-tests/results/ab-diagnostic-qwen36-moe733-ncmoe20-cache0-np4-c64k-repro` | Not retained | 95.488 tok/s | 21.448 s | 13634 MiB | Same peak/rows; all coherent/no refusals; hashes/order changed; two outputs matched first stock |
| Fork C cache132: `/home/gencoolpc/moe-cache-tests/results/ab-diagnostic-qwen36-moe733-ncmoe20-cache132-np4-c64k` | 4665.9-6618.355 ms | 220.724529 tok/s | 9.278534 s | 13884 / 14204 MiB loaded/peak | Valid; 993794 rows; clean |

C is 570 MiB (4.2%) above stock A and reports 2.28x (+127.7%) aggregate decode versus A (2.29x versus the stock repro). The four prompts sum to 29152 tokens; TTFT-inclusive effective prefill is 4404.72 tok/s. Its differing output is expected numerical-path divergence from heterogeneous CPU/GPU placement, not a cache correctness defect.

NP4 TTFT-inclusive effective prefill: stock first 4671.98 tok/s, stock repro 4659.56 tok/s, fork cache0 first 4246.55 tok/s, cache132 4404.72 tok/s. This is wall/TTFT-inclusive capacity, not prompt-kernel throughput.

## Correctness and execution path

Stock A and fork cache0 B have reproducible completion/coherence checks, but temperature-zero NP4 output hashes and slot mapping changed even between stock runs. The first B trial's two task refusals are retained as a reliability caveat; the exact repro had four coherent outputs and no refusals, so this is not a proven repeatable cache regression. Cache132 C had coherent task-relevant plans in requests 3 and 4; requests 1 and 2 contained long reasoning/dossier text and were incomplete at the 512 cap. Its differing output is expected numerical-path divergence because heterogeneous CPU/GPU placement changes computation. The command metadata contains malformed `MODEL_SHA256=20419565568qwen`; the separately verified model SHA in Provenance is authoritative.

## Nsight

NP4 profiles are preserved at the local paths in the Parallel results table. Stock A and its repro each report 910699 kernel rows; cache132 C reports 993794. Transfer, staging, and graph interpretation remain pending.

## FreeToken contextual results

Prior FreeToken results remain `FreeToken contextual` only because packaging, precision, and policy differ from this aligned run. They are not direct evidence for controls A, B, or C. Record benchmark version, prompt set, MTP/non-MTP mode, acceptance data, and resource geometry for any future row. **TBD.**

## Rejected calibrations

| Attempt | Reason | Reusable evidence? |
| --- | --- | --- |
| Stock733 `ncmoe18` calibration; local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-aligned-qwen36-stock733-ncmoe18-c64k-b8192-ub8192-np1-n512-nsys-both` | `c65536`, `b8192`, `ub8192`, NP1, 64K prompt + 512 completion. Loaded/peak VRAM was 15854 MiB, only 18 MiB below the 15.5 GiB ceiling. Health passed, then the request hit CUDA OOM at 10.012 s with no output. Nsight artifacts are partially nonempty but contain 0 kernel rows and no first output. Teardown was clean and locks were released. | No; calibration rejected and must not supply ratios or conclusions |
| Fork `cache256` diagnostic; local artifacts: `/home/gencoolpc/moe-cache-tests/results/ab-diagnostic-qwen36-moe733-ncmoe20-cache256-c64k-b8192-ub8192-np1-n512-nsys-both` | CUDA allocation failed at `cudaMalloc(150994944)`; no output or profile. A delayed Nsight capture became stuck and was overseer-cleaned; local artifacts were preserved. | No; diagnostic rejection |
| Fork cache0 first NP4 trial | Two task refusals; the later exact repro had four coherent outputs and no refusals. | Retain as a reliability caveat; not a proven repeatable cache regression |

## Conclusions

Pending broader direct coverage. No result is inferred across Qwen variants.

## Qwen3.6 28B REAP.i1 Q4_K_M variant

Status: NP1 speed evidence complete; task-completion gate remains incomplete. This is a separate model variant, not a result for the 35B model above. Source: [Qwen3.6-28B-REAP.i1 Q4_K_M](https://huggingface.co/mradermacher/Qwen3.6-28B-REAP-i1-GGUF/blob/main/Qwen3.6-28B-REAP.i1-Q4_K_M.gguf); SHA-256 `d00a901aec7ecbdd022db1b7aafdbabcd0e2f0196232347a7c4d08cfae8fca53`.

Common geometry: 7288 + 512, `c32768`, `b8192`, `ub4096`, F16 KV, `ncmoe12`, NP1.

| Variant | Local artifact path | TTFT | Decode | Wall | Peak VRAM | Profile / output |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| A stock733 | `/home/gencoolpc/moe-cache-tests/results/ab-semantic-qwen36reap-stock733-ncmoe12-c32k-corrected` | 1417.4 ms | 58.849 tok/s | 10.101 s | 14082 MiB | 893734 rows; coherent; `3e4b...` |
| B fork cache0 | `/home/gencoolpc/moe-cache-tests/results/ab-semantic-qwen36reap-moe733-ncmoe12-cache0-c32k-corrected` | 1388.6 ms | 56.031 tok/s | 10.509 s | 13682 MiB | Profile parity; exact A output; coherent |
| C fork cache132 | `/home/gencoolpc/moe-cache-tests/results/ab-semantic-qwen36reap-moe733-ncmoe12-cache132-c32k-corrected` | 1581.8 ms | 137.903 tok/s (+134.3% vs A) | 5.288 s | 13270 MiB (-812 MiB, -5.8%) | 959350 rows; coherent/task-relevant; `bbe9...`; no path errors |

Speed evidence is valid. A and B are coherent but leak/repeat dossier text and miss the task; C is coherent and task-relevant but truncated at 512. These quality differences do not show a cache regression; the task-completion gate is incomplete.

REAP.i1 NP1 server-reported prompt eval: stock 5196.64 tok/s, fork cache0 5306.75 tok/s, cache132 4651.80 tok/s.

### Rejected REAP.i1 runner

Original A path: `/home/gencoolpc/moe-cache-tests/results/ab-semantic-qwen36reap-stock733-ncmoe12-c32k`. It used invalid runner syntax `-n-cpu-moe` before load and was not accepted; the Nsight capture became stuck and was overseer-cleaned. The corrected run uses `--n-cpu-moe 12` and is the accepted A row above.
