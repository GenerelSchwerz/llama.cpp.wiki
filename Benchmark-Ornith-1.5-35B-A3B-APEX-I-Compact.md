# Ornith 1.5 35B-A3B APEX I-Compact benchmarks

Model: [Ornith APEX MTP I-Compact](https://huggingface.co/mudler/Ornith-1.5-35B-A3B-APEX-MTP-GGUF/blob/main/Ornith-1.5-35B-A3B-APEX-MTP-I-Compact.gguf)
GGUF SHA-256: `67e6cdff678e67180d3cd4eef55277277563319057de287b8855c4d1fbff4165`

The direct tables use target-only generation with `--spec-type none`. The final section reports MTP separately.

Test host: RTX 5070 Ti 16 GB, CUDA 13.3, driver 610.57.04, 12 CPU threads. Stock and fork revisions are listed on the [benchmark index](Benchmark-Comparison-Showcase).

## Launch commands

These commands preserve `-t 12` and the complete measured geometry for comparison. They are not deployment defaults. Remove fixed CPU tuning unless you have measured it on your host, and retune context, batch, ubatch, parallelism, placement, KV, cache, and pinning values for your hardware.

```bash
STOCK_SERVER=/path/to/stock-llama.cpp/build/bin/llama-server
CACHE_SERVER=/path/to/GenerelSchwerz-llama.cpp/build/bin/llama-server
MODEL=/path/to/Ornith-1.5-35B-A3B-APEX-MTP-I-Compact.gguf
```

NP1 used `NP=1`, `UB=8192`, and a 64,895-token prompt. NP4 used `NP=4`, `UB=4096`, and four 7,288-token prompts. Both generated 512 tokens per request. The matched cache size is 80 for NP1 and 64 for NP4.

```bash
# Choose NP1 or NP4.
NP=1
UB=8192
CACHE_SLOTS=80

# Stock A
CUDA_VISIBLE_DEVICES=0 "$STOCK_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub "$UB" -np "$NP" -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 30 \
  --cache-ram 0 --spec-type none --log-colors off
```

```bash
# Fork B: cache disabled
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub "$UB" -np "$NP" -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 30 \
  --moe-expert-cache-size 0 --cache-ram 0 --spec-type none --log-colors off

# Fork C: matched-VRAM positive-cache variant
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub "$UB" -np "$NP" -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 30 \
  --moe-expert-cache-size "$CACHE_SLOTS" --cache-ram 0 --spec-type none --log-colors off
```

Request sampling: temperature 0, top-p 1, min-p 0, seed 12345.

## NP1 raw results

Workload: 64,895 prompt + 512 generated tokens.

| Variant | Prefill | TTFT | Decode | Wall | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 4,133.61 tok/s | 15,751.4 ms | 35.244 tok/s | 30.251 s | 9,836 MiB | - | Coherent; length-capped |
| Fork C, cache80 | 4,425.80 tok/s | 14,717.0 ms | 97.411 tok/s | 19.964 s | 9,610 MiB | -2.30% | Coherent; length-capped |

**Fairness:** close. Cache80 used 226 MiB less peak VRAM and decoded 176.39% faster. Prefill was 7.07% faster. Both legs produced exactly 512 output tokens and retained valid Nsight Systems CUDA traces.

```mermaid
xychart-beta
    title "Ornith NP1 decode"
    x-axis ["Stock", "Cache80"]
    y-axis "tokens/s" 0 --> 100
    bar [35.244, 97.411]
```

```mermaid
xychart-beta
    title "Ornith NP1 peak VRAM"
    x-axis ["Stock", "Cache80"]
    y-axis "MiB" 0 --> 11000
    bar [9836, 9610]
```

## NP4 raw results

Workload: four 7,288-token prompts + 512 generated tokens each.

| Variant | Effective prefill | Aggregate decode | Shared decode window | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 3,667.53 tok/s | 72.777 tok/s | 28.141 s | 8,164 MiB | - | Four coherent exact-length completions |
| Fork C, cache64 | 4,204.35 tok/s | 164.402 tok/s | 12.457 s | 8,036 MiB | -1.57% | Four coherent exact-length completions |

**Fairness:** close. Cache64 used 128 MiB less peak VRAM and delivered 125.90% higher aggregate decode. Effective prefill was 14.64% faster. Both legs retained valid Nsight Systems CUDA traces.

## MTP context

The retained MTP measurement used another build/workload and is not mixed into the direct target-only ratios.

| Mode | Decode | Peak VRAM | Change vs target-only in that historical pair |
| --- | ---: | ---: | ---: |
| Target-only | 86.33 tok/s | 7,296 MiB | - |
| MTP depth 1 | 99.64 tok/s | 9,246 MiB | +15.4% decode, +1,950 MiB |

## Validation notes

- Every fresh target-only response passed semantic and exact-accounting checks.
- Positive-cache output hashes differ from stock because cache admission changes expert placement.
- All fresh legs used the grouped path without fallback and passed trace and teardown checks.
- MTP results need their own launch settings, acceptance data, and matched build before they can be treated as a direct comparison.
