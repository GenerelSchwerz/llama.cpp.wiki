# Gemma 4 26B-A4B Q4_0 benchmarks

Model: [gemma-4-26B-A4B-it Q4_0](https://huggingface.co/ggml-org/gemma-4-26B-A4B-it-GGUF/blob/main/gemma-4-26B-A4B-it-Q4_0.gguf)
GGUF SHA-256: `d208665ab1cd3a69f7a9a4bc59430e8448c8093d9b06334f566ac59d6d504a03`

Test host: RTX 5070 Ti 16 GB, CUDA 13.3, driver 610.57.04, 12 CPU threads. Stock and fork revisions are listed on the [benchmark index](Benchmark-Comparison-Showcase).

## Launch commands

These commands preserve `-t 12` and the complete measured geometry for comparison. They are not deployment defaults. Remove fixed CPU tuning unless you have measured it on your host, and retune context, batch, ubatch, parallelism, placement, KV, cache, and pinning values for your hardware.

```bash
STOCK_SERVER=/path/to/stock-llama.cpp/build/bin/llama-server
CACHE_SERVER=/path/to/GenerelSchwerz-llama.cpp/build/bin/llama-server
MODEL=/path/to/gemma-4-26B-A4B-it-Q4_0.gguf
```

NP1 used `NP=1`, `TOKENS=1024`, and a 63,247-token prompt. NP4 used `NP=4`, `TOKENS=512`, and four 7,796-7,798-token prompts. Both used `UB=4096`.

```bash
# Choose NP1 or NP4. For the matched NP4 stock leg, set NCMOE=19.
NP=1
TOKENS=1024
NCMOE=20

# Stock A
CUDA_VISIBLE_DEVICES=0 "$STOCK_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub 4096 -np "$NP" -n "$TOKENS" \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe "$NCMOE" \
  --cache-ram 0 --spec-type none --log-colors off
```

```bash
# Fork B: cache disabled
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub 4096 -np "$NP" -n "$TOKENS" \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 20 \
  --moe-expert-cache-size 0 --cache-ram 0 --spec-type none --log-colors off

# Fork C: measured cache48 variant
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub 4096 -np "$NP" -n "$TOKENS" \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 20 \
  --moe-expert-cache-size 48 --cache-ram 0 --spec-type none --log-colors off
```

Request sampling: temperature 0, top-p 1, min-p 0, seed 12345.

## NP1 raw results

Workload: 63,247 prompt + 1,024 generated tokens.

| Variant | Prefill | TTFT | Decode | Wall time | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 3,999.28 tok/s | 15,905.3 ms | 34.218 tok/s | 45.803 s | 10,282 MiB | - | Reference |
| Fork B, cache0 | 4,165.83 tok/s | 15,270.7 ms | 33.562 tok/s | 45.754 s | 9,728 MiB | -5.39% | Exact match to A |
| Fork C, cache48 | 4,243.24 tok/s | 14,997.0 ms | 102.164 tok/s | 25.020 s | 10,630 MiB | +3.38% | Coherent; CPU/GPU path differs |

**Fairness:** close. Cache48 used 348 MiB more peak VRAM than stock and decoded 198.57% faster.

```mermaid
xychart-beta
    title "Gemma 4 NP1 decode"
    x-axis ["Stock", "Cache48"]
    y-axis "tokens/s" 0 --> 110
    bar [34.218, 102.164]
```

```mermaid
xychart-beta
    title "Gemma 4 NP1 peak VRAM"
    x-axis ["Stock", "Cache48"]
    y-axis "MiB" 0 --> 12000
    bar [10282, 10630]
```

## NP4 raw results

Workload: four 7,796-7,798-token prompts + 512 generated tokens each.

| Variant | Effective prefill | Aggregate decode | Shared decode window | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A, `-ncmoe 19` | 5,167.43 tok/s | 75.035 tok/s | 27.294 s | 13,304 MiB | - | Semantic/accounting pass |
| Fork C, `-ncmoe 20`, cache48 | 5,072.79 tok/s | 124.105 tok/s | 16.502 s | 13,756 MiB | +3.40% | Semantic/accounting pass |

**Fairness:** close. Cache48 used 452 MiB more peak VRAM and delivered 65.39% higher aggregate decode. Both legs produced exactly 2,048 output tokens and retained valid Nsight Systems CUDA traces.

```mermaid
xychart-beta
    title "Gemma 4 NP4 aggregate decode"
    x-axis ["Stock", "Cache48"]
    y-axis "tokens/s" 0 --> 150
    bar [75.035, 124.105]
```

## Validation notes

- The original cache48 NP1 profile launch failed before the request. The identical retry above completed normally and is the accepted result.
- The fresh NP4 pair changes permanent expert placement by one layer to match peak VRAM; exact token equality is therefore not required. Every response passed semantic and accounting checks.
- Same-placement stock/cache0 output matched exactly in the retained control pair.
- Cache48 changes CPU/GPU expert placement. Its different token sequence was coherent and is treated as expected numerical-path divergence.

## Historical FreeToken context

These older rows used different Gemma packaging, precision, cache policy, and build revisions. They are raw context only and are not direct ratios for the current tables.

| Workload | llama.cpp decode | llama peak VRAM | FreeToken decode | FreeToken peak VRAM |
| --- | ---: | ---: | ---: | ---: |
| NP1, about 63K + 1,024 | 104.48 tok/s | 10,291 MiB | 105.65 tok/s | 11,263 MiB |
| NP4 | 132.00 tok/s | 13,429 MiB | 34.63 tok/s | 14,295 MiB |
| NP8 | 122.54 tok/s | 13,673 MiB | 48.46 tok/s | 14,439 MiB |
| NP16 | 175.56 tok/s | 14,997 MiB | 66.91 tok/s | 15,803 MiB |

The historical NP1 TTFTs were 15.812 seconds for llama.cpp and 88.613 seconds for FreeToken. See [owner-verified historical evidence](Owner-Verified-Benchmark-Evidence#published-gemma-4-fan-out-matrix) for the original context.
