# Nemotron 3.5 Lightning 30B-A3B Q4_K_M benchmarks

Model: [NVIDIA Nemotron 3.5 Lightning 30B-A3B Q4_K_M](https://huggingface.co/AtomicChat/NVIDIA-Nemotron-3.5-Lightning-30B-A3B-GGUF/blob/main/NVIDIA-Nemotron-3.5-Lightning-30B-A3B-Q4_K_M.gguf)
GGUF SHA-256: `a43d525e01085c6c90ade0c9789a8b85f19a89a8051aa87672835e968d643db3`

Test host: RTX 5070 Ti 16 GB, CUDA 13.3, driver 610.57.04, 12 CPU threads. Stock and fork revisions are listed on the [benchmark index](Benchmark-Comparison-Showcase).

> [!CAUTION]
> The positive-cache run failed closed even after its peak VRAM was matched within 12 MiB of stock. The page records the reproducible launch and failure; it does not claim a cache speed result.

## Launch commands

```bash
STOCK_SERVER=/path/to/stock-llama.cpp/build/bin/llama-server
CACHE_SERVER=/path/to/GenerelSchwerz-llama.cpp/build/bin/llama-server
MODEL=/path/to/NVIDIA-Nemotron-3.5-Lightning-30B-A3B-Q4_K_M.gguf
```

```bash
# Stock A
CUDA_VISIBLE_DEVICES=0 "$STOCK_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 32768 -b 8192 -ub 4096 -np 1 -n 512 \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 24 \
  --cache-ram 0 --spec-type none --log-colors off
```

```bash
# Fork B: cache disabled
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 32768 -b 8192 -ub 4096 -np 1 -n 512 \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 24 \
  --moe-expert-cache-size 0 --cache-ram 0 --spec-type none --log-colors off

# Fork C: matched-VRAM cache72 compatibility test
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 32768 -b 8192 -ub 4096 -np 1 -n 512 \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 24 \
  --moe-expert-cache-size 72 --cache-ram 0 --spec-type none --log-colors off
```

Request: 7,515 prompt + 512 generated tokens, temperature 0, top-p 1, min-p 0, seed 12345.

## Raw results

| Variant | Prefill | TTFT | Decode | Wall | Peak VRAM | Result |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 5,060.65 tok/s | 1,497.3 ms | 57.042 tok/s | 10.456 s | 15,712 MiB | Valid reference; 512 output tokens |
| Fork C, cache72 | Not reported | 1,486.3 ms to failure | Not reported | 1.496 s to failure | 15,724 MiB | Failed during compute before a valid completion |

## Failure detail

The cache72 run rejected the grouped certificate for `blk.1.ffn_up_exps.weight` (`cached_mmid=46`). It did not fall back to legacy execution. The 0.08% peak-VRAM difference rules out memory mismatch as the explanation, but no cache72 speed ratio is valid.

## Validation notes

- The retained stock/cache0 pair remains the exact same-placement control.
- The fresh stock run completed with a valid Nsight Systems trace. The matched cache72 failure produced no valid trace because compute aborted.
- Stock ran too near the 15.5 GiB test ceiling to justify a more aggressive placement.
- Parallel cache coverage was not measured after the NP1 compatibility failure.
