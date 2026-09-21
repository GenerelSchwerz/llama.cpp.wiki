# Qwen3.6 MoE Q4_K_M benchmarks

The benchmark covers the public 35B-A3B quant and the 28B REAP.i1 variant.

| Model | Download | SHA-256 |
| --- | --- | --- |
| Qwen3.6-35B-A3B Q4_K_M | [GGUF](https://huggingface.co/ggml-org/Qwen3.6-35B-A3B-GGUF/blob/main/Qwen3.6-35B-A3B-Q4_K_M.gguf) | `671e47e0ec53c665d048b98c3ecbfd5236b5ca9c3e02ed19fc8f81f7b85140c7` |
| Qwen3.6-28B-REAP.i1 Q4_K_M | [GGUF](https://huggingface.co/mradermacher/Qwen3.6-28B-REAP-i1-GGUF/blob/main/Qwen3.6-28B-REAP.i1-Q4_K_M.gguf) | `d00a901aec7ecbdd022db1b7aafdbabcd0e2f0196232347a7c4d08cfae8fca53` |

Test host: RTX 5070 Ti 16 GB, CUDA 13.3, driver 610.57.04, 12 CPU threads. Stock and fork revisions are listed on the [benchmark index](Benchmark-Comparison-Showcase).

## Qwen3.6 35B launch commands

Set the paths first. These reproduction commands use port 8080 instead of the high ports from the harness. They preserve `-t 12` and the measured geometry; they are not deployment defaults. Remove fixed CPU tuning unless you have measured it on your host, and retune context, batch, ubatch, parallelism, placement, KV, cache, and pinning values for your hardware.

```bash
STOCK_SERVER=/path/to/stock-llama.cpp/build/bin/llama-server
CACHE_SERVER=/path/to/GenerelSchwerz-llama.cpp/build/bin/llama-server
MODEL=/path/to/Qwen3.6-35B-A3B-Q4_K_M.gguf
```

NP1 used `NP=1`, `UB=8192`, and `TOKENS=512`. NP4 used `NP=4`, `UB=4096`, and `TOKENS=512`.

```bash
# Choose the tested workload.
NP=1
UB=8192
TOKENS=512

# Stock A
CUDA_VISIBLE_DEVICES=0 "$STOCK_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub "$UB" -np "$NP" -n "$TOKENS" \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 20 \
  --cache-ram 0 --spec-type none --log-colors off
```

```bash
# Fork B: cache disabled
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub "$UB" -np "$NP" -n "$TOKENS" \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 20 \
  --moe-expert-cache-size 0 --cache-ram 0 --spec-type none --log-colors off

# Fork C: cache enabled. This is the measured cache132 variant.
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 65536 -b 8192 -ub "$UB" -np "$NP" -n "$TOKENS" \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 20 \
  --moe-expert-cache-size 132 --cache-ram 0 --spec-type none --log-colors off
```

Request sampling: temperature 0, top-p 1, min-p 0, seed 12345. The NP1 prompt contained 64,000 tokens. Each NP4 prompt contained 7,288 tokens; all four requests started together.

## Qwen3.6 35B raw results

### NP1: 64,000 prompt + 512 generated tokens

| Variant | Prefill | TTFT | Decode | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 4,420.26 tok/s | 14,545.8 ms | 42.793 tok/s | 15,240 MiB | - | Reference |
| Fork B, cache0 | 4,562.88 tok/s | 14,094.2 ms | 35.923 tok/s | 14,124 MiB | -7.32% | Exact match to A |
| Fork C, cache132 | 4,499.21 tok/s | 14,293.0 ms | 111.620 tok/s | 14,758 MiB | -3.16% | Coherent; CPU/GPU path differs |

**Fairness:** close. Cache132 used 482 MiB less peak VRAM than stock and decoded 160.84% faster.

```mermaid
xychart-beta
    title "Qwen3.6 35B NP1 decode"
    x-axis ["Stock", "Cache132"]
    y-axis "tokens/s" 0 --> 120
    bar [42.793, 111.620]
```

```mermaid
xychart-beta
    title "Qwen3.6 35B NP1 peak VRAM"
    x-axis ["Stock", "Cache132"]
    y-axis "MiB" 0 --> 16000
    bar [15240, 14758]
```

### NP4: four 7,288-token prompts + 512 generated tokens each

| Variant | Effective prefill | Aggregate decode | Shared decode window | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 4,671.98 tok/s | 96.919 tok/s | 21.131 s | 13,634 MiB | - | Coherent |
| Fork B, cache0 | 4,246.55 tok/s | 96.190 tok/s | 21.291 s | 13,634 MiB | 0.00% | Repeated run was coherent; slot order varied |
| Fork C, cache132 | 4,404.72 tok/s | 220.725 tok/s | 9.279 s | 14,204 MiB | +4.18% | Coherent; two responses reached final plans before the 512-token cap |

**Fairness:** close. Cache132 used 570 MiB more peak VRAM and delivered 127.74% higher aggregate decode.

```mermaid
xychart-beta
    title "Qwen3.6 35B NP4 aggregate decode"
    x-axis ["Stock", "Cache132"]
    y-axis "tokens/s" 0 --> 240
    bar [96.919, 220.725]
```

## Qwen3.6 28B REAP.i1 launch commands

```bash
MODEL=/path/to/Qwen3.6-28B-REAP.i1-Q4_K_M.gguf

# Stock A
CUDA_VISIBLE_DEVICES=0 "$STOCK_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 32768 -b 8192 -ub 4096 -np 1 -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 12 \
  --cache-ram 0 --spec-type none --log-colors off

# Fork B: use the same command and CACHE_SERVER, plus cache size 0.
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 32768 -b 8192 -ub 4096 -np 1 -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 12 \
  --moe-expert-cache-size 0 --cache-ram 0 --spec-type none --log-colors off

# Fork C: matched-VRAM cache144 variant.
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 32768 -b 8192 -ub 4096 -np 1 -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 12 \
  --moe-expert-cache-size 144 --cache-ram 0 --spec-type none --log-colors off
```

## Qwen3.6 28B REAP.i1 raw results

Workload: 7,288 prompt + 512 generated tokens, NP1.

| Variant | Prefill | TTFT | Decode | Wall time | Peak VRAM | VRAM vs stock | Output |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 5,261.94 tok/s | 1,398.2 ms | 55.816 tok/s | 10.553 s | 14,082 MiB | - | Coherent; length-capped |
| Fork C, cache144 | 4,741.07 tok/s | 1,552.3 ms | 139.511 tok/s | 5.215 s | 14,070 MiB | -0.09% | Coherent; length-capped |

**Fairness:** close. Cache144 used 12 MiB less peak VRAM and decoded 149.95% faster. Both legs completed exactly 512 output tokens and retained valid Nsight Systems CUDA traces.

## Validation notes

- Same-placement/full-GPU controls require exact output equality. The retained cache0 controls meet that rule.
- Positive-cache runs change CPU/GPU expert placement. Their token differences are expected numerical-path differences; the outputs were checked for coherence.
- The harness rejected stock `--n-cpu-moe 18` after CUDA OOM near the 15.5 GiB ceiling.
- The harness rejected cache256 after CUDA allocation failure.
