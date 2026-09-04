# Nemotron 3.5 Lightning 30B-A3B Q4_K_M benchmarks

Model: [NVIDIA Nemotron 3.5 Lightning 30B-A3B Q4_K_M](https://huggingface.co/AtomicChat/NVIDIA-Nemotron-3.5-Lightning-30B-A3B-GGUF/blob/main/NVIDIA-Nemotron-3.5-Lightning-30B-A3B-Q4_K_M.gguf)
GGUF SHA-256: `a43d525e01085c6c90ade0c9789a8b85f19a89a8051aa87672835e968d643db3`

Test host: RTX 5070 Ti 16 GB, CUDA 13.3, driver 610.57.04, 12 CPU threads. Stock and fork revisions are listed on the [benchmark index](Benchmark-Comparison-Showcase).

> [!CAUTION]
> The positive-cache run failed closed on this build. The page records the reproducible launch and failure; it does not claim a cache speed result.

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

# Fork C: cache48 compatibility test
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 32768 -b 8192 -ub 4096 -np 1 -n 512 \
  --no-mmap --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 24 \
  --moe-expert-cache-size 48 --cache-ram 0 --spec-type none --log-colors off
```

Request: 7,515 prompt + 512 generated tokens, temperature 0, top-p 1, min-p 0, seed 12345.

## Raw results

| Variant | Prefill | TTFT | Decode | Wall | Peak VRAM | Result |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 5,584.48 tok/s | 1,357.4 ms | 55.773 tok/s | 10.520 s | 15,712 MiB | Valid reference; only 160 MiB below the safety ceiling |
| Fork B, cache0 | 5,649.90 tok/s | 1,341.5 ms | 56.557 tok/s | 10.377 s | 15,510 MiB | Exact output/profile parity with A |
| Fork C, cache48 | Not reported | Not reported | Not reported | Not reported | 11,716 MiB | Failed during compute after one output event |

## Failure detail

The cache48 run rejected an unsupported grouped certificate for `blk.1.ffn_up_exps.weight` with dormant layout 4, semantic group 0, layout 3, domain 1, and role 2. It did not fall back to legacy execution. No cache48 speed ratio is valid.

## Validation notes

- Stock and cache0 are valid same-placement controls and matched exactly.
- Stock ran too near the 15.5 GiB test ceiling to justify a more aggressive stock placement.
- Parallel cache coverage was not measured after the NP1 compatibility failure.
