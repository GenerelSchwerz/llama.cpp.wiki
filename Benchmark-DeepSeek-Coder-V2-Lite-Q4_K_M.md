# DeepSeek Coder V2 Lite Q4_K_M benchmarks

Model: [DeepSeek-Coder-V2-Lite-Instruct Q4_K_M](https://huggingface.co/bartowski/DeepSeek-Coder-V2-Lite-Instruct-GGUF/blob/main/DeepSeek-Coder-V2-Lite-Instruct-Q4_K_M.gguf)
GGUF SHA-256: `603bd3f8a0281d16571da7c08bd661ee17ff0d1be6fcbd1b42242da257ef0bb8`

Test host: RTX 5070 Ti 16 GB, CUDA 13.3, driver 610.57.04, 12 CPU threads. Stock and fork revisions are listed on the [benchmark index](Benchmark-Comparison-Showcase).

## Launch commands

These commands preserve `-t 12` and the complete measured geometry for comparison. They are not deployment defaults. Remove fixed CPU tuning unless you have measured it on your host, and retune context, batch, ubatch, parallelism, placement, KV, cache, and pinning values for your hardware.

```bash
STOCK_SERVER=/path/to/stock-llama.cpp/build/bin/llama-server
CACHE_SERVER=/path/to/GenerelSchwerz-llama.cpp/build/bin/llama-server
MODEL=/path/to/DeepSeek-Coder-V2-Lite-Instruct-Q4_K_M.gguf
```

NP1 used `NP=1`; NP4 used `NP=4`. Both used an 8,099-token prompt per NP1 request or 2,278-2,281 tokens per NP4 request, 512 generated tokens, and `UB=512`. The matched stock leg uses `-ncmoe 16`; the cache24 leg uses `-ncmoe 20`.

```bash
# Choose NP1 or NP4.
NP=1

# Stock A
CUDA_VISIBLE_DEVICES=0 "$STOCK_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 16384 -b 8192 -ub 512 -np "$NP" -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 16 \
  --cache-ram 0 --spec-type none --log-colors off
```

```bash
# Fork B: cache disabled
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 16384 -b 8192 -ub 512 -np "$NP" -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 20 \
  --moe-expert-cache-size 0 --cache-ram 0 --spec-type none --log-colors off

# Fork C: measured cache24 variant
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 16384 -b 8192 -ub 512 -np "$NP" -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 20 \
  --moe-expert-cache-size 24 --cache-ram 0 --spec-type none --log-colors off
```

Request sampling: temperature 0, top-p 1, min-p 0, seed 12345.

## NP1 raw results

Workload: 8,099 prompt + 512 generated tokens.

| Variant | Prefill | TTFT | Decode | Wall | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A, `-ncmoe 16` | 381.76 tok/s | 21,238.0 ms | 6.320 tok/s | 102.089 s | 9,560 MiB | - | Coherent; length-capped |
| Fork C, `-ncmoe 20`, cache24 | 371.33 tok/s | 21,833.8 ms | 7.072 tok/s | 94.095 s | 9,206 MiB | -3.70% | Coherent; length-capped |

**Fairness:** close. Cache24 used 354 MiB less peak VRAM and decoded 11.89% faster. Prefill was 2.73% slower. Both legs produced exactly 512 output tokens and retained valid Nsight Systems CUDA traces.

```mermaid
xychart-beta
    title "DeepSeek NP1 decode"
    x-axis ["Stock", "Cache24"]
    y-axis "tokens/s" 0 --> 8
    bar [6.320, 7.072]
```

```mermaid
xychart-beta
    title "DeepSeek NP1 peak VRAM"
    x-axis ["Stock", "Cache24"]
    y-axis "MiB" 0 --> 10000
    bar [9560, 9206]
```

## NP4 raw results

Workload: four 2,278-2,281-token prompts + 512 generated tokens each.

| Variant | Effective prefill | Aggregate decode | Shared decode window | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A, `-ncmoe 16` | 739.61 tok/s | 15.676 tok/s | 130.647 s | 9,564 MiB | - | Four coherent exact-length completions |
| Fork C, `-ncmoe 20`, cache24 | 707.47 tok/s | 16.054 tok/s | 127.567 s | 9,210 MiB | -3.70% | Four coherent exact-length completions |

**Fairness:** close. Cache24 used 354 MiB less peak VRAM and delivered 2.41% higher aggregate decode. Effective prefill was 4.35% slower. Both legs retained valid Nsight Systems CUDA traces.

## Failed configurations

| Configuration | Result |
| --- | --- |
| Stock, `c65536`, F16 KV | Rejected before serving: attempted a 17,280 MiB CUDA KV allocation |
| Fork cache4 | Completed at 6.487 tok/s and 6,406 MiB, but was not the authorized cache24 placement and is excluded from every ratio |

## Validation notes

- All fresh stock/cache24 responses had exact token accounting and coherent output.
- Output hashes differ because the matched-memory pair changes permanent expert placement from 16 to 20 CPU-MoE layers and adds the cache.
- No grouped fallback or server error occurred; all Nsight and teardown checks passed.
