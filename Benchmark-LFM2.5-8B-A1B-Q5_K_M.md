# LFM2.5 8B-A1B Q5_K_M and Q3_K_M benchmarks

| Quant | Download | SHA-256 |
| --- | --- | --- |
| Q5_K_M | [GGUF](https://huggingface.co/AtomicChat/LFM2.5-8B-A1B-GGUF/blob/main/lfm25-8b-a1b-Q5_K_M.gguf) | `d547400a4486771d93ca195204965b172ae2c0ca2dbd3344fa7f44b4b2c716c3` |
| Q3_K_M | [GGUF](https://huggingface.co/AtomicChat/LFM2.5-8B-A1B-GGUF/blob/main/lfm25-8b-a1b-Q3_K_M.gguf) | `593b211efe50169e13f4ec81a0889956d9024e61bd3a162d7635928665d2bf38` |

Both quants already fit entirely on the tested 16 GB GPU. Expert caching is a VRAM-saving option here, not a fit requirement.

Test host: RTX 5070 Ti 16 GB, CUDA 13.3, driver 610.57.04, 12 CPU threads. Stock and fork revisions are listed on the [benchmark index](Benchmark-Comparison-Showcase).

## Launch commands

These commands preserve `-t 12` and the complete measured geometry for comparison. They are not deployment defaults. Remove fixed CPU tuning unless you have measured it on your host, and retune context, batch, ubatch, parallelism, placement, KV, cache, and pinning values for your hardware.

```bash
STOCK_SERVER=/path/to/stock-llama.cpp/build/bin/llama-server
CACHE_SERVER=/path/to/GenerelSchwerz-llama.cpp/build/bin/llama-server
MODEL=/path/to/lfm25-8b-a1b-Q5_K_M.gguf  # or Q3_K_M
```

NP1 used `NP=1`; Q5 NP4 used `NP=4`. Both used 512 generated tokens. NP1 used a 64,420-token prompt; NP4 used four prompts totaling 29,939 tokens. The matched cache size is 34 for Q5 and 36 for Q3.

```bash
# Choose NP1 or NP4.
NP=1
CACHE_SLOTS=34

# Stock A
CUDA_VISIBLE_DEVICES=0 "$STOCK_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub 4096 -np "$NP" -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --cache-ram 0 --spec-type none --log-colors off
```

```bash
# Fork B: cache disabled
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub 4096 -np "$NP" -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --moe-expert-cache-size 0 \
  --cache-ram 0 --spec-type none --log-colors off

# Fork C: matched-VRAM positive-cache variant
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub 4096 -np "$NP" -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --moe-expert-cache-size "$CACHE_SLOTS" \
  --cache-ram 0 --spec-type none --log-colors off
```

Request sampling: temperature 0, top-p 1, min-p 0, seed 12345.

## Q5_K_M NP1 raw results

Workload: 64,420 prompt + 512 generated tokens.

| Variant | Prefill | TTFT | Decode | Wall | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 15,150.06 tok/s | 4,289.6 ms | 274.188 tok/s | 6.155 s | 7,852 MiB | - | Reference; length-capped |
| Fork C, cache34 | 16,394.51 tok/s | 3,966.8 ms | 247.200 tok/s | 6.036 s | 7,728 MiB | -1.58% | Exact output match; length-capped |

**Fairness:** close. Cache34 used 124 MiB less peak VRAM and decoded 9.84% slower, while prefill was 8.21% faster. Both legs retained valid Nsight Systems CUDA traces.

```mermaid
xychart-beta
    title "LFM Q5 NP1 decode"
    x-axis ["Stock", "Cache34"]
    y-axis "tokens/s" 0 --> 300
    bar [274.188, 247.200]
```

```mermaid
xychart-beta
    title "LFM Q5 NP1 peak VRAM"
    x-axis ["Stock", "Cache34"]
    y-axis "MiB" 0 --> 8500
    bar [7852, 7728]
```

## Q5_K_M NP4 raw results

Workload: four prompts totaling 29,939 tokens + 512 generated tokens each.

| Variant | Effective prefill | Aggregate decode | Shared decode window | Peak VRAM | Result |
| --- | ---: | ---: | ---: | ---: | --- |
| Stock A | 20,203.25 tok/s | 598.174 tok/s | 3.424 s | 7,468 MiB | Semantic/accounting pass |
| Fork C, cache34 | Not reported | Not reported | Not reported | 7,856 MiB | Failed closed after two requests completed |

Do not use cache34 NP4 as a performance result. Its peak exceeded stock by 5.20%, and it rejected an unsupported grouped certificate. Only two responses completed, so no valid aggregate rate exists.

## Q3_K_M NP1 raw results

Workload: 64,420 prompt + 512 generated tokens.

| Variant | Prefill | TTFT | Decode | Wall | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 14,538.54 tok/s | 4,468.9 ms | 281.553 tok/s | 6.286 s | 6,020 MiB | - | Reference; length-capped |
| Fork C, cache36 | 15,615.47 tok/s | 4,163.8 ms | 257.264 tok/s | 6.152 s | 6,094 MiB | +1.23% | Exact output match; length-capped |

**Fairness:** close. Cache36 used 74 MiB more peak VRAM and decoded 8.63% slower, while prefill was 7.41% faster. Both legs retained valid Nsight Systems CUDA traces.

## Validation notes

- Every fresh NP1 output matched exactly between stock and its matched positive-cache leg.
- Both quants already fit on the GPU. At matched VRAM, the positive cache improved prefill but reduced decode throughput on these fixtures.
- Q5 cache34 NP4 is a fail-closed compatibility gap and has no speed ratio.
