# LFM2.5 8B-A1B Q5_K_M and Q3_K_M benchmarks

| Quant | Download | SHA-256 |
| --- | --- | --- |
| Q5_K_M | [GGUF](https://huggingface.co/AtomicChat/LFM2.5-8B-A1B-GGUF/blob/main/lfm25-8b-a1b-Q5_K_M.gguf) | `d547400a4486771d93ca195204965b172ae2c0ca2dbd3344fa7f44b4b2c716c3` |
| Q3_K_M | [GGUF](https://huggingface.co/AtomicChat/LFM2.5-8B-A1B-GGUF/blob/main/lfm25-8b-a1b-Q3_K_M.gguf) | `593b211efe50169e13f4ec81a0889956d9024e61bd3a162d7635928665d2bf38` |

Both quants already fit entirely on the tested 16 GB GPU. Expert caching is a VRAM-saving option here, not a fit requirement.

Test host: RTX 5070 Ti 16 GB, CUDA 13.3, driver 610.57.04, 12 CPU threads. Stock and fork revisions are listed on the [benchmark index](Benchmark-Comparison-Showcase).

## Launch commands

```bash
STOCK_SERVER=/path/to/stock-llama.cpp/build/bin/llama-server
CACHE_SERVER=/path/to/GenerelSchwerz-llama.cpp/build/bin/llama-server
MODEL=/path/to/lfm25-8b-a1b-Q5_K_M.gguf  # or Q3_K_M
```

NP1 used `NP=1`; Q5 NP4 used `NP=4`. Both used 512 generated tokens. NP1 used a 64,420-token prompt; NP4 used four prompts totaling 29,939 tokens.

```bash
# Choose NP1 or NP4.
NP=1

# Stock A
CUDA_VISIBLE_DEVICES=0 "$STOCK_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub 4096 -np "$NP" -n 512 \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --cache-ram 0 --spec-type none --log-colors off
```

```bash
# Fork B: cache disabled
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub 4096 -np "$NP" -n 512 \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --moe-expert-cache-size 0 \
  --cache-ram 0 --spec-type none --log-colors off

# Fork C: measured cache12 variant
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub 4096 -np "$NP" -n 512 \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --moe-expert-cache-size 12 \
  --cache-ram 0 --spec-type none --log-colors off
```

Request sampling: temperature 0, top-p 1, min-p 0, seed 12345.

## Q5_K_M NP1 raw results

Workload: 64,420 prompt + 512 generated tokens.

| Variant | Prefill | TTFT | Decode | Wall | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 15,282.83 tok/s | 4,253.2 ms | 273.787 tok/s | 6.122 s | 7,852 MiB | - | Reference |
| Fork B, cache0 | 17,038.64 tok/s | 3,819.1 ms | 271.150 tok/s | 5.706 s | 7,340 MiB | -6.52% | Exact match to A |
| Fork C, cache12 | 13,858.37 tok/s | 4,685.2 ms | 150.198 tok/s | 8.089 s | 4,288 MiB | -45.39% | Exact match to A |

**Fairness:** capacity tradeoff. Cache12 saved 3,564 MiB and decoded 45.14% slower. It should not be compared as if it had the same GPU residency as stock.

```mermaid
xychart-beta
    title "LFM Q5 NP1 decode"
    x-axis ["Stock", "Cache12"]
    y-axis "tokens/s" 0 --> 300
    bar [273.787, 150.198]
```

```mermaid
xychart-beta
    title "LFM Q5 NP1 peak VRAM"
    x-axis ["Stock", "Cache12"]
    y-axis "MiB" 0 --> 8500
    bar [7852, 4288]
```

## Q5_K_M NP4 raw results

Workload: four prompts totaling 29,939 tokens + 512 generated tokens each.

| Variant | Effective prefill | Aggregate decode | Shared decode window | Peak VRAM | Result |
| --- | ---: | ---: | ---: | ---: | --- |
| Stock A | 20,294.98 tok/s | 599.225 tok/s | 3.418 s | 7,468 MiB | Semantic/accounting pass |
| Fork B, cache0 | 20,207.87 tok/s | 603.819 tok/s | 3.392 s | 7,468 MiB | Semantic pass |
| Fork C, cache12 | Not reported | Not reported | Not reported | 4,414 MiB | Failed closed before completing requests |

The cache12 NP4 run is not a performance result. It rejected an unsupported grouped layout instead of silently falling back.

## Q3_K_M NP1 raw results

Workload: 64,420 prompt + 512 generated tokens.

| Variant | Prefill | TTFT | Decode | Wall | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 14,592.23 tok/s | 4,452.6 ms | 290.445 tok/s | 6.214 s | 6,020 MiB | - | Reference |
| Fork B, cache0 | 16,203.74 tok/s | 4,014.2 ms | 286.105 tok/s | 5.802 s | 5,508 MiB | -8.50% | Exact match to A |
| Fork C, cache12 | 14,282.61 tok/s | 4,547.5 ms | 170.600 tok/s | 7.545 s | 3,516 MiB | -41.59% | Exact match to A |

**Fairness:** capacity tradeoff. Cache12 saved 2,504 MiB and decoded 41.26% slower.

## Validation notes

- Every NP1 output matched exactly across stock, cache0, and cache12.
- The model already fits on the GPU. The positive cache exists to reclaim VRAM, with a substantial throughput cost at cache12.
- Q5 cache12 NP4 is a known fail-closed compatibility gap and has no speed ratio.
