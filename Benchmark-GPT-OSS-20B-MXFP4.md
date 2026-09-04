# GPT-OSS 20B MXFP4 benchmarks

Model: [gpt-oss-20b MXFP4](https://huggingface.co/ggml-org/gpt-oss-20b-GGUF/blob/main/gpt-oss-20b-MXFP4.gguf)
GGUF SHA-256: `27cd6c432c7672cb812a92f611cf3ba7bbc35928262bb1e1253ff4ee6ae35901`

This model already fits entirely on the tested 16 GB GPU. The positive-cache results are therefore memory-saving tradeoffs, not a demonstration of accelerating a CPU-resident MoE.

Test host: RTX 5070 Ti 16 GB, CUDA 13.3, driver 610.57.04, 12 CPU threads. Stock and fork revisions are listed on the [benchmark index](Benchmark-Comparison-Showcase).

## Launch commands

```bash
STOCK_SERVER=/path/to/stock-llama.cpp/build/bin/llama-server
CACHE_SERVER=/path/to/GenerelSchwerz-llama.cpp/build/bin/llama-server
MODEL=/path/to/gpt-oss-20b-MXFP4.gguf
```

NP1 used `NP=1`, `TOKENS=1024`, and a 64,000-token prompt. NP4 used `NP=4`, `TOKENS=512`, and four 6,958-6,959-token prompts. Both used `UB=2048`.

```bash
# Choose NP1 or NP4.
NP=1
TOKENS=1024

# Stock A
CUDA_VISIBLE_DEVICES=0 "$STOCK_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub 2048 -np "$NP" -n "$TOKENS" \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --cache-ram 0 --spec-type none --log-colors off
```

```bash
# Fork B: cache disabled
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub 2048 -np "$NP" -n "$TOKENS" \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --moe-expert-cache-size 0 \
  --cache-ram 0 --spec-type none --log-colors off

# Fork C: measured cache24 variant
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub 2048 -np "$NP" -n "$TOKENS" \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --moe-expert-cache-size 24 \
  --cache-ram 0 --spec-type none --log-colors off
```

Request sampling: temperature 0, top-p 1, min-p 0, seed 12345.

## NP1 raw results

Workload: 64,000 prompt + 1,024 generated tokens.

| Variant | Prefill | TTFT | Decode | Wall time | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 7,235.85 tok/s | 8,960.6 ms | 143.716 tok/s | 16.080 s | 13,558 MiB | - | Reference |
| Fork B, cache0 | 7,150.43 tok/s | 9,067.7 ms | 140.767 tok/s | 16.336 s | 13,300 MiB | -1.90% | Exact match to A |
| Fork C, cache24 | 5,577.37 tok/s | 11,595.6 ms | 135.792 tok/s | 19.131 s | 11,216 MiB | -17.27% | Exact match to A |

**Fairness:** capacity tradeoff. Cache24 saved 2,342 MiB but decoded 5.51% slower. Do not treat this as a matched-memory regression.

```mermaid
xychart-beta
    title "GPT-OSS NP1 decode"
    x-axis ["Stock", "Cache24"]
    y-axis "tokens/s" 0 --> 160
    bar [143.716, 135.792]
```

```mermaid
xychart-beta
    title "GPT-OSS NP1 peak VRAM"
    x-axis ["Stock", "Cache24"]
    y-axis "MiB" 0 --> 15000
    bar [13558, 11216]
```

## NP4 raw results

Workload: four 6,958-6,959-token prompts + 512 generated tokens each.

| Variant | Effective prefill | Aggregate decode | Shared decode window | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 11,167.55 tok/s | 386.070 tok/s | 5.305 s | 13,526 MiB | - | Task-directed; three requests hit the length cap |
| Fork B, cache0 | 11,308.99 tok/s | 392.536 tok/s | 5.217 s | 13,526 MiB | 0.00% | One run repeated text in request 1; other responses were directed |
| Fork C, cache24 | 6,543.86 tok/s | 284.072 tok/s | 7.209 s | 11,442 MiB | -15.41% | Coherent and task-directed; length-capped |

**Fairness:** capacity tradeoff. Cache24 saved 2,084 MiB and delivered 26.42% less aggregate decode.

## Current-stock check

The same NP1 workload was also run on stock commit [`4cbe8b070`](https://github.com/ggml-org/llama.cpp/commit/4cbe8b070bb040f3b95845408f100fbf5fb746f1).

| Stock revision | TTFT | Decode | Wall | Peak VRAM | Output |
| --- | ---: | ---: | ---: | ---: | --- |
| Aligned `733905474` | 8,960.6 ms | 143.716 tok/s | 16.080 s | 13,558 MiB | Reference hash |
| Current `4cbe8b070` | 8,995.7 ms | 142.434 tok/s | 16.179 s | 13,558 MiB | Exact match |

This confirms that the aligned stock revision is representative for this fixture.

## FreeToken context

The retained FreeToken run used HF BF16 weights, a different runtime/cache policy, and is not a direct GGUF comparison.

| Runtime | TTFT | Decode | Wall | Peak VRAM | Classification |
| --- | ---: | ---: | ---: | ---: | --- |
| FreeToken, BF16, cache576 | 17.002 s | 96.276 tok/s | 27.628 s | 14,299 MiB | Context only; format and policy differ |

## Validation notes

- All NP1 stock, cache0, and cache24 outputs matched exactly.
- The model fits on the GPU without expert caching. Cache24 is useful only when reclaiming about 2.3 GiB is worth the throughput cost.
- NP4 output order is scheduler-sensitive. Aggregate speed and completion quality were recorded separately.
