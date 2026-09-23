# FreeToken vs MoE cache: Qwen3.6 NVFP4, September 23, 2026

This follow-up compares official FreeToken `main` `71eb1f01660f150d240e0cae46d72762829c6732` with this fork's `moe-cache` `b6933a2ca754b6456da3eb6fd13e01d0e67e59b7` on one RTX 5070 Ti (16,303 MiB), driver 615.71.09, CUDA toolkit 13.4.59. FreeToken ran the native `nvidia/Qwen3.6-35B-A3B-NVFP4` safetensors checkpoint (tree revision `491c2f1ea524c639598bf8fa787a93fed5a6fbce`); llama.cpp ran a Q8-dense/NVFP4-expert GGUF (SHA256 `0d223b5b85f5970216ce7d9f622a8b916f0de415e190cb489acbb3035a36bf62`). The GGUF does not identify the native checkpoint revision or establish weight equivalence.

Each run used one request, 65,536 KV-token capacity, temperature 0/top-p 1/top-k 0/min-p 0/seed 12345, and approximately 128 cached expert slots per MoE layer. Only the labeled MTP rows used speculative decoding. FreeToken's `--moe-cache-size 5120` counts **slots across 40 layers**, not MiB; llama.cpp's `--moe-expert-cache-size 128` counts slots per expert tensor. Both used F16/BF16 KV (2-byte elements).

## Short prompt and memory diagnosis

The 24-token prompt produced 512 output tokens. Decode speeds show the median of three unprofiled post-warmup requests; VRAM shows the sampled whole-GPU peak.

| Runtime | Decode tok/s | TTFT ms | Peak VRAM MiB |
| --- | ---: | ---: | ---: |
| FreeToken, cache 5120 | 150.88 | 360.5 | 13,433 |
| llama.cpp, cache 128, `-ub 8192` | 148.57 | 300.6 | 14,931 |

Nsight and a controlled llama.cpp `-ub` change traced the approximately 1.5 GiB gap to its compute reserve for an 8,192-token prefill graph. The CUDA compute buffer fell from 1,688.81 MiB at `-ub 8192` to 105.55 MiB at `-ub 512`. A full 512-token repeat at `-ub 512` peaked at 13,333 MiB, decoded at 148.10 tok/s, and kept the same output hash. FreeToken's expert payload totaled 8,670 MiB by source calculation versus llama.cpp's logged 8,640 MiB; both KV pools held 1,280 MiB. FreeToken's `max_extend_tokens=8192` limits chunked-prefill admission without preallocating an 8,192-token compute graph; the short run also capped one sequence at 4,096 tokens.

## Filled 64k context

The harness sent the preserved dossier prompt (222,033 UTF-8 bytes, SHA256 `7388a8cec3ab3fe15db20b361da530f463647ac89585ef60aced1583d9f6878e`) as a raw completion. Each single unprofiled run counted **64,000 prompt tokens plus 1,024 output tokens** within the 65,536-token context. FreeToken requested 1,025 tokens because its API returned one fewer actual token; llama.cpp requested 1,024.

| Runtime | Decode tok/s | TTFT s | Peak VRAM MiB |
| --- | ---: | ---: | ---: |
| FreeToken, max prefill 8192 | 117.92 | 20.08 | 14,437 |
| llama.cpp `-ub 8192` | 121.40 | 16.66 | 15,131 |
| llama.cpp `-ub 4096` | 119.74 | 19.53 | 14,251 |
| llama.cpp `-ub 512` | 120.48 | 56.34 | 13,479 |

FreeToken logged seven 8,192-token prefill chunks and one 6,656-token chunk. Its GPU usage rose from 13,429 MiB at health to 14,437 MiB during the request. Sampling confirms request-time allocation but cannot identify every tensor behind the 1,008 MiB increase. At `-ub 4096`, llama.cpp approached FreeToken's peak VRAM and TTFT; at `-ub 512`, prefill slowed sharply. Output hashes changed across `-ub` values, so the runs generated different text.

## MTP with a matched `-ub 1024` control

All three runs used `--decode-overlap --decode-boundary-overlap --moe-early-router`, unlike the four rows above. MTP also used the fully offloaded `mtp-Qwen3.6-35B-A3B-Q4_0.gguf` draft (SHA256 `606fca331adcbfbdadc107512ce6a7161e84e1646ba0e0018256426f6296877f`) with `--spec-draft-p-min 0`.

| Run | Decode tok/s | TTFT s | Peak VRAM MiB | Draft acceptance |
| --- | ---: | ---: | ---: | ---: |
| No MTP | 120.37 | 36.43 | 13,619 | - |
| MTP-2 | 159.92 | 37.05 | 14,899 | 596 / 851 (70.04%) |
| MTP-3 | 164.23 | 37.17 | 14,987 | 663 / 1,079 (61.45%) |

MTP-2 and MTP-3 decoded 32.86% and 36.44% faster than their matched no-MTP control in these single runs. Logs show CUDA boundary overlap, 39 early-router pairs across 40 groups, nonzero prefetch traffic, completed grouped decode across all 40 groups, and zero fallback, rollback, prepare, or finish errors. An earlier MTP-2 run at `-ub 4096` hit CUDA OOM before output at a sampled peak of 15,915 MiB. Both depths completed at `-ub 1024`.

## Reproduction settings and limits

Set paths to your local executable and model files. These commands retain the measured flags; ports and aliases only identify each server. The prompt hash above identifies the filled-context input, which this wiki does not host.

```sh
FT_BIN=/path/to/FreeToken/.venv/bin/ft
FORK_BIN=/path/to/llama.cpp/build/bin/llama-server
QWEN_NATIVE=/path/to/Qwen3.6-35B-A3B-NVFP4
QWEN_GGUF=/path/to/Qwen3.6-35B-A3B-NVFP4-Q8-NVFP4.gguf
QWEN_MTP=/path/to/mtp-Qwen3.6-35B-A3B-Q4_0.gguf
```

FreeToken filled-context run:

```sh
CUDA_VISIBLE_DEVICES=0 "$FT_BIN" serve \
  --model "$QWEN_NATIVE" --served-model-name qwen36-ft-64k \
  --host 127.0.0.1 --port 23994 --dtype bfloat16 \
  --moe-strategy offload --moe-cache-size 5120 --memory-ratio 0.96 \
  --num-tokens 65536 --max-running-requests 1 --cuda-graph-max-bs 1 \
  --max-seq-len-override 65536 --max-prefill-length 8192 \
  --max-output-tokens 1025 --cache-type naive --text-model-only \
  --reasoning-parser off --sampling-defaults none
```

llama.cpp non-MTP filled-context run at `-ub 4096`; the other rows changed only `-ub`:

```sh
CUDA_VISIBLE_DEVICES=0 \
LD_LIBRARY_PATH="$(dirname "$FORK_BIN")" \
"$FORK_BIN" \
  --model "$QWEN_GGUF" --alias qwen36-moecache-64k \
  --host 127.0.0.1 --port 23995 \
  -c 65536 -b 8192 -ub 4096 -np 1 -ctk f16 -ctv f16 -kvo \
  --load-mode none --no-warmup -fa on -ngl all -fit off \
  --moe-expert-cache-size 128 --cache-ram 0 --no-cache-prompt \
  --no-phase-aware-workspace --skip-chat-parsing --spec-type none \
  --backend-sampling --experimental-logs -n 1024 --log-colors off \
  --decode-overlap -ot token_embd.weight=CUDA0 -v
```

Matched MTP control: set `MTP_DEPTH=2` or `3` and launch the following. For the no-MTP control, remove `-md "$QWEN_MTP"` and `-ngld all`, then use `--spec-type none` without the two `--spec-draft-*` options. All three control-family runs keep `-ub 1024`, `--decode-boundary-overlap`, and `--moe-early-router`.

```sh
MTP_DEPTH=2
CUDA_VISIBLE_DEVICES=0 \
LD_LIBRARY_PATH="$(dirname "$FORK_BIN")" \
"$FORK_BIN" \
  --model "$QWEN_GGUF" -md "$QWEN_MTP" \
  --alias "qwen36-mtp${MTP_DEPTH}-64k" --host 127.0.0.1 --port 23995 \
  -c 65536 -b 8192 -ub 1024 -np 1 -ctk f16 -ctv f16 -kvo \
  --load-mode none --no-warmup -fa on -ngl all -ngld all -fit off \
  --moe-expert-cache-size 128 --moe-early-router --cache-ram 0 \
  --no-cache-prompt --no-phase-aware-workspace --skip-chat-parsing \
  --spec-type draft-mtp --spec-draft-n-max "$MTP_DEPTH" \
  --spec-draft-p-min 0 --backend-sampling --experimental-logs \
  -n 1024 --log-colors off --decode-overlap --decode-boundary-overlap \
  -ot token_embd.weight=CUDA0 -v
```

The owner's local `moe-cache-tests/results/freetoken-latest-compare-20260923/` handoff holds command vectors, request JSON, SSE chunks, output hashes, server logs, and GPU samples. Each long output hit the 1,024-token length limit within the answer. Output hashes differ across engines, `-ub` values, and MTP depths; these runs do not establish answer equivalence or a general speed ranking. The benchmark changed no source code.
