# DeepSeek Coder V2 Lite Q4_K_M benchmarks

Model: [DeepSeek-Coder-V2-Lite-Instruct Q4_K_M](https://huggingface.co/bartowski/DeepSeek-Coder-V2-Lite-Instruct-GGUF/blob/main/DeepSeek-Coder-V2-Lite-Instruct-Q4_K_M.gguf)
GGUF SHA-256: `603bd3f8a0281d16571da7c08bd661ee17ff0d1be6fcbd1b42242da257ef0bb8`

Test host: RTX 5070 Ti 16 GB, CUDA 13.3, driver 610.57.04, 12 CPU threads. Stock and fork revisions are listed on the [benchmark index](Benchmark-Comparison-Showcase).

## Launch commands

```bash
STOCK_SERVER=/path/to/stock-llama.cpp/build/bin/llama-server
CACHE_SERVER=/path/to/GenerelSchwerz-llama.cpp/build/bin/llama-server
MODEL=/path/to/DeepSeek-Coder-V2-Lite-Instruct-Q4_K_M.gguf
```

NP1 used `NP=1`; NP4 used `NP=4`. Both used an 8,099-token prompt per NP1 request or 2,278-2,281 tokens per NP4 request, 512 generated tokens, and `UB=512`.

```bash
# Choose NP1 or NP4.
NP=1

# Stock A
CUDA_VISIBLE_DEVICES=0 "$STOCK_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 16384 -b 8192 -ub 512 -np "$NP" -n 512 \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 20 \
  --cache-ram 0 --spec-type none --log-colors off
```

```bash
# Fork B: cache disabled
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 16384 -b 8192 -ub 512 -np "$NP" -n 512 \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 20 \
  --moe-expert-cache-size 0 --cache-ram 0 --spec-type none --log-colors off

# Fork C: measured cache24 variant
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 16384 -b 8192 -ub 512 -np "$NP" -n 512 \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 20 \
  --moe-expert-cache-size 24 --cache-ram 0 --spec-type none --log-colors off
```

Request sampling: temperature 0, top-p 1, min-p 0, seed 12345.

## NP1 raw results

Workload: 8,099 prompt + 512 generated tokens.

| Variant | Prefill | TTFT | Decode | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 377.12 tok/s | 21,499.9 ms | 6.097 tok/s | 8,222 MiB | - | Reference |
| Fork B, cache0 | 385.55 tok/s | 21,029.1 ms | 6.054 tok/s | 8,222 MiB | 0.00% | Exact match to A |
| Fork C, cache24 | 376.40 tok/s | 21,541.3 ms | 7.036 tok/s | 9,206 MiB | +11.97% | Coherent; CPU/GPU path differs |

**Fairness:** capacity tradeoff. Cache24 used 984 MiB more peak VRAM. The measured +15.40% decode difference is not a matched-memory speedup.

```mermaid
xychart-beta
    title "DeepSeek NP1 decode"
    x-axis ["Stock", "Cache24"]
    y-axis "tokens/s" 0 --> 8
    bar [6.097, 7.036]
```

```mermaid
xychart-beta
    title "DeepSeek NP1 peak VRAM"
    x-axis ["Stock", "Cache24"]
    y-axis "MiB" 0 --> 10000
    bar [8222, 9206]
```

## NP4 raw results

Workload: four 2,278-2,281-token prompts + 512 generated tokens each.

| Variant | Effective prefill | Aggregate decode | Shared decode window | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 744.84 tok/s | 15.159 tok/s | 135.097 s | 8,224 MiB | - | Systems result; one request was off-task |
| Fork B, cache0 | 750.94 tok/s | 14.990 tok/s | 136.622 s | 8,224 MiB | 0.00% | Task-directed but length-capped/padded |
| Fork C, cache24 | 695.68 tok/s | 15.772 tok/s | 129.846 s | 9,208 MiB | +11.96% | Two requests were semantically weak |

**Fairness:** capacity tradeoff. The +4.04% aggregate decode result accompanies 984 MiB more peak VRAM and is retained as a systems measurement, not a quality win.

## Failed configurations

| Configuration | Result |
| --- | --- |
| Stock, `c65536`, F16 KV | Rejected before serving: attempted a 17,280 MiB CUDA KV allocation |
| Fork cache4 | Completed at 6.487 tok/s and 6,406 MiB, but was not the authorized cache24 placement and is excluded from every ratio |

## Validation notes

- Stock and cache0 matched exactly.
- Cache24 output was coherent. Its different token sequence is expected because expert computation moved between CPU and GPU.
- The NP4 prompt set is useful for concurrency timing but not for a strong semantic-quality claim.
