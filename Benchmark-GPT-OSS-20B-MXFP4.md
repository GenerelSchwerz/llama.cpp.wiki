# GPT-OSS 20B MXFP4 benchmarks

Model: [gpt-oss-20b MXFP4](https://huggingface.co/ggml-org/gpt-oss-20b-GGUF/blob/main/gpt-oss-20b-MXFP4.gguf)
GGUF SHA-256: `27cd6c432c7672cb812a92f611cf3ba7bbc35928262bb1e1253ff4ee6ae35901`

This model already fits entirely on the tested 16 GB GPU. The matched-memory cache32 results did not improve performance or reduce peak VRAM, so the full-GPU stock result remains the reference for this model.

Test host: RTX 5070 Ti 16 GB, CUDA 13.3, driver 610.57.04, 12 CPU threads. Stock and fork revisions are listed on the [benchmark index](Benchmark-Comparison-Showcase).

## Launch commands

These commands preserve `-t 12` and the complete measured geometry for comparison. They are not deployment defaults. Remove fixed CPU tuning unless you have measured it on your host, and retune context, batch, ubatch, parallelism, placement, KV, cache, and pinning values for your hardware.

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
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --cache-ram 0 --spec-type none --log-colors off
```

```bash
# Fork B: cache disabled
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub 2048 -np "$NP" -n "$TOKENS" \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --moe-expert-cache-size 0 \
  --cache-ram 0 --spec-type none --log-colors off

# Fork C: matched-VRAM cache32 variant
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub 2048 -np "$NP" -n "$TOKENS" \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --moe-expert-cache-size 32 \
  --cache-ram 0 --spec-type none --log-colors off
```

Request sampling: temperature 0, top-p 1, min-p 0, seed 12345.

## NP1 raw results

Workload: 64,000 prompt + 1,024 generated tokens.

| Variant | Prefill | TTFT | Decode | Wall time | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 7,199.21 tok/s | 9,003.7 ms | 143.901 tok/s | 16.114 s | 13,558 MiB | - | Reference; length-capped |
| Fork B, cache0 | 7,150.43 tok/s | 9,067.7 ms | 140.767 tok/s | 16.336 s | 13,300 MiB | -1.90% | Exact match to A |
| Fork C, cache32 | 5,750.07 tok/s | 11,245.8 ms | 134.614 tok/s | 18.847 s | 13,674 MiB | +0.86% | Coherent; length-capped |

**Fairness:** close. Cache32 used 116 MiB more peak VRAM and decoded 6.45% slower. Prefill was 20.13% slower. Both legs produced exactly 1,024 output tokens and retained valid Nsight Systems CUDA traces.

```mermaid
xychart-beta
    title "GPT-OSS NP1 decode"
    x-axis ["Stock", "Cache32"]
    y-axis "tokens/s" 0 --> 160
    bar [143.901, 134.614]
```

```mermaid
xychart-beta
    title "GPT-OSS NP1 peak VRAM"
    x-axis ["Stock", "Cache32"]
    y-axis "MiB" 0 --> 15000
    bar [13558, 13674]
```

## NP4 raw results

Workload: four 6,958-6,959-token prompts + 512 generated tokens each.

| Variant | Effective prefill | Aggregate decode | Shared decode window | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 11,058.79 tok/s | 383.875 tok/s | 5.335 s | 13,526 MiB | - | Four exact-length completions |
| Fork B, cache0 | 11,308.99 tok/s | 392.536 tok/s | 5.217 s | 13,526 MiB | 0.00% | One run repeated text in request 1; other responses were directed |
| Fork C, cache32 | 7,366.08 tok/s | 365.838 tok/s | 5.598 s | 13,900 MiB | +2.77% | Four coherent exact-length completions |

**Fairness:** close. Cache32 used 374 MiB more peak VRAM and delivered 4.70% less aggregate decode. Effective prefill was 33.39% slower. Both legs retained valid Nsight Systems CUDA traces.

## Current-stock check

The same NP1 workload was also run on stock commit [`4cbe8b070`](https://github.com/ggml-org/llama.cpp/commit/4cbe8b070bb040f3b95845408f100fbf5fb746f1).

| Stock revision | TTFT | Decode | Wall | Peak VRAM | Output |
| --- | ---: | ---: | ---: | ---: | --- |
| Aligned `733905474` | 9,003.7 ms | 143.901 tok/s | 16.114 s | 13,558 MiB | Fresh matched-matrix reference |
| Current `4cbe8b070` | 8,995.7 ms | 142.434 tok/s | 16.179 s | 13,558 MiB | Exact match |

This confirms that the aligned stock revision is representative for this fixture.

## FreeToken context

The retained FreeToken run used HF BF16 weights, a different runtime/cache policy, and is not a direct GGUF comparison.

| Runtime | TTFT | Decode | Wall | Peak VRAM | Classification |
| --- | ---: | ---: | ---: | ---: | --- |
| FreeToken, BF16, cache576 | 17.002 s | 96.276 tok/s | 27.628 s | 14,299 MiB | Context only; format and policy differ |

## Validation notes

- The matched NP1/NP4 cache32 outputs were coherent and complete. Their hashes differed from stock because cache admission changes expert placement.
- The model fits on the GPU without expert caching. At matched VRAM, cache32 did not outperform full-GPU stock on these workloads.
- NP4 output order is scheduler-sensitive. Aggregate speed and completion quality were recorded separately.
