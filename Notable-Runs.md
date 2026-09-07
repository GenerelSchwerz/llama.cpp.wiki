# Notable runs

This page highlights unusually strong or technically interesting runs measured by GenerelSchwerz. These are tuned snapshots, not expected performance or recommended defaults. For realistic starting configurations and broader workload evidence, use the [hardware setup guides](Hardware-Setup-Guides) and the [owner-verified evidence ledger](Owner-Verified-Benchmark-Evidence).

## Qwen3.8 Flash Next at about 53.4 tok/s on 16 GB VRAM

On 2026-09-05, [Qwen3.8-Flash-Next UD-Q3_K_XL](https://huggingface.co/unsloth/Qwen3.8-Flash-Next-GGUF/tree/38bb39ee97821de2c9009abb7e93950eec396e66/UD-Q3_K_XL) generated 512 tokens at 53.35 tok/s on one NVIDIA GeForce RTX 5070 Ti. A paired experimental cache-policy build reached 53.46 tok/s with the same model, prompt, server geometry, output hash, and measured VRAM.

The benchmark's `0 context` checkpoint was a near-empty request, not a literal zero-token prompt. The completion endpoint recorded 12 prompt tokens.

| Measurement | Result |
| --- | ---: |
| Request decode | 53.35 tok/s |
| Aggregate completion rate | 53.45 tok/s |
| Prompt / generated tokens | 12 / 512 |
| TTFT | 397.09 ms |
| Loaded / peak VRAM | 13,784 / 13,896 MiB |
| Context capacity / parallelism | 4,096 / NP1 |
| Completion status | Exact 512-token accounting; length stop; non-empty output |
| Semantic status | Coherent answer followed by repetitive code fences before the forced length stop |
| Runtime status | Zero server errors; clean process, port, and GPU teardown |
| Profile status | Finalized Nsight Systems report with 2,028,708 CUDA kernel rows |

### Hardware and artifacts

- GPU: NVIDIA GeForce RTX 5070 Ti, 16,303 MiB reported VRAM
- CPU: Intel Core Ultra 9 285K, 24 cores
- System RAM: 62.1 GiB
- Model: `Qwen3.8-Flash-Next-UD-Q3_K_XL-00001-of-00003.gguf` and its two companion shards
- Model revision: `38bb39ee97821de2c9009abb7e93950eec396e66`
- Source context: [`363003805`](https://github.com/GenerelSchwerz/llama.cpp/commit/3630038058dbcd199915ab3122cd771425b459e7)
- Frozen LRU build: `llama-server` SHA-256 `b14f8a37686b955e6802e73a997a72c616a19c7a18cf07dabae5e83e5bf8bf96`; `libggml-cuda.so` SHA-256 `f6ee39fa1a08a4135798cdea371e193d55ce9fcaea5968dd4034ce8ec1fb22c1`
- Speculative decoding: disabled
- Sampling: temperature 0, top-p 1, min-p 0, seed 12345

### Server configuration

This is the server configuration preserved by the 53.35 tok/s run. Replace the binary and model paths with local paths. The result was collected under Nsight Systems, so the reported rate includes profiling overhead.

```sh
COMPILE_OFF=1 \
LLAMA_ATTN_ROT_DISABLE=1 \
CUDA_VISIBLE_DEVICES=0 \
./build/bin/llama-server \
  --offline \
  --model /path/to/Qwen3.8-Flash-Next-UD-Q3_K_XL-00001-of-00003.gguf \
  --spec-type none \
  --alias qwen38-flash-next-q3xl-cache80 \
  --host 127.0.0.1 --port 8080 \
  -c 4096 -b 4096 -ub 512 -np 1 -t 12 \
  -ngl all -fa on -fit off \
  --load-mode none --lazy-mode on \
  --moe-expert-cache-size 80 \
  -ctk q8_0 -ctv q8_0 -kvo \
  --cache-ram 0 \
  --jinja --no-warmup \
  --experimental-logs \
  -n 512 --log-colors off
```

The request used the completion endpoint with a fixed 12-token smoke prompt and requested exactly 512 output tokens. The exact 53.35 tok/s number is specific to that prompt, shallow populated context, cache size, quant, host, and frozen binary. The commit link records the source context, while the hashes identify the historical build. The large GGUF relied on lazy file-backed PLE access; `--load-mode none` does not mean the entire split model was resident in system RAM.

The paired 53.46 tok/s result came from a frequency-policy binary built from the same source revision plus uncommitted experimental changes. It is supporting evidence for the approximately 53.4 tok/s headline, but the source commit alone does not reproduce that binary.

[16 GB setup guide](16GB-VRAM-Setup) - [Owner-verified evidence](Owner-Verified-Benchmark-Evidence) - [Home](Home)
