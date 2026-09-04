# Ornith 1.5 35B-A3B APEX I-Compact benchmarks

Model: [Ornith APEX MTP I-Compact](https://huggingface.co/mudler/Ornith-1.5-35B-A3B-APEX-MTP-GGUF/blob/main/Ornith-1.5-35B-A3B-APEX-MTP-I-Compact.gguf)
GGUF SHA-256: `67e6cdff678e67180d3cd4eef55277277563319057de287b8855c4d1fbff4165`

The direct tables below use target-only generation with `--spec-type none`. MTP is kept separate at the end.

Test host: RTX 5070 Ti 16 GB, CUDA 13.3, driver 610.57.04, 12 CPU threads. Stock and fork revisions are listed on the [benchmark index](Benchmark-Comparison-Showcase).

## Launch commands

```bash
STOCK_SERVER=/path/to/stock-llama.cpp/build/bin/llama-server
CACHE_SERVER=/path/to/GenerelSchwerz-llama.cpp/build/bin/llama-server
MODEL=/path/to/Ornith-1.5-35B-A3B-APEX-MTP-I-Compact.gguf
```

NP1 used `NP=1`, `UB=8192`, and a 64,895-token prompt. NP4 used `NP=4`, `UB=4096`, and four 7,288-token prompts. Both generated 512 tokens per request.

```bash
# Choose NP1 or NP4.
NP=1
UB=8192

# Stock A
CUDA_VISIBLE_DEVICES=0 "$STOCK_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub "$UB" -np "$NP" -n 512 \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 30 \
  --cache-ram 0 --spec-type none --log-colors off
```

```bash
# Fork B: cache disabled
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub "$UB" -np "$NP" -n 512 \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 30 \
  --moe-expert-cache-size 0 --cache-ram 0 --spec-type none --log-colors off

# Fork C: measured cache48 variant
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub "$UB" -np "$NP" -n 512 \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 30 \
  --moe-expert-cache-size 48 --cache-ram 0 --spec-type none --log-colors off
```

Request sampling: temperature 0, top-p 1, min-p 0, seed 12345.

## NP1 raw results

Workload: 64,895 prompt + 512 generated tokens.

| Variant | Prefill | TTFT | Decode | Wall | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 4,137.34 tok/s | 15,731.3 ms | 35.964 tok/s | 29.941 s | 9,836 MiB | - | Coherent; length-capped |
| Fork B, cache0 | 4,290.54 tok/s | 15,171.7 ms | 35.128 tok/s | 29.719 s | 8,706 MiB | -11.49% | Exact match to A |
| Fork C, cache48 | 4,438.56 tok/s | 14,667.9 ms | 86.877 tok/s | 20.551 s | 7,810 MiB | -20.60% | Coherent; CPU/GPU path differs |

**Fairness:** capacity tradeoff. Cache48 used 2,026 MiB less peak VRAM and decoded 141.57% faster, but this is not a close-memory comparison.

```mermaid
xychart-beta
    title "Ornith NP1 decode"
    x-axis ["Stock", "Cache48"]
    y-axis "tokens/s" 0 --> 100
    bar [35.964, 86.877]
```

```mermaid
xychart-beta
    title "Ornith NP1 peak VRAM"
    x-axis ["Stock", "Cache48"]
    y-axis "MiB" 0 --> 11000
    bar [9836, 7810]
```

## NP4 raw results

Workload: four 7,288-token prompts + 512 generated tokens each.

| Variant | Effective prefill | Aggregate decode | Shared decode window | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 4,099.50 tok/s | 78.617 tok/s | 26.050 s | 8,168 MiB | - | Semantic pass |
| Fork B, cache0 | 4,155.51 tok/s | 78.561 tok/s | 26.069 s | 8,168 MiB | 0.00% | Semantic pass |
| Fork C, cache48 | 4,218.70 tok/s | 150.011 tok/s | 13.652 s | 7,256 MiB | -11.17% | Semantic pass |

**Fairness:** capacity tradeoff. Cache48 used 912 MiB less peak VRAM and delivered 90.81% higher aggregate decode.

## MTP context

The retained MTP measurement used another build/workload and is not mixed into the direct target-only ratios.

| Mode | Decode | Peak VRAM | Change vs target-only in that historical pair |
| --- | ---: | ---: | ---: |
| Target-only | 86.33 tok/s | 7,296 MiB | - |
| MTP depth 1 | 99.64 tok/s | 9,246 MiB | +15.4% decode, +1,950 MiB |

## Validation notes

- Target-only stock/cache0 outputs matched exactly.
- Cache48 changes CPU/GPU expert placement; its output was coherent.
- All NP4 rows passed the semantic and accounting checks.
- MTP results need their own launch settings, acceptance data, and matched build before they can be treated as a direct comparison.
