# Nemotron 3.5 Lightning 30B-A3B Q4_K_M benchmarks

Model: [NVIDIA Nemotron 3.5 Lightning 30B-A3B Q4_K_M](https://huggingface.co/AtomicChat/NVIDIA-Nemotron-3.5-Lightning-30B-A3B-GGUF/blob/main/NVIDIA-Nemotron-3.5-Lightning-30B-A3B-Q4_K_M.gguf)
GGUF SHA-256: `a43d525e01085c6c90ade0c9789a8b85f19a89a8051aa87672835e968d643db3`

Test host: RTX 5070 Ti 16 GB, CUDA 13.3, driver 610.57.04, 12 CPU threads.

| Build | Revision |
| --- | --- |
| Stock A | [`ggml-org/llama.cpp` `733905474`](https://github.com/ggml-org/llama.cpp/commit/7339054744f109c4cd89b75689dbb8a2c154d60e) |
| Fork B, cache disabled | [`GenerelSchwerz/llama.cpp` `0c332d714`](https://github.com/GenerelSchwerz/llama.cpp/commit/0c332d7146296ab6d3192e727c35f9c0be486cd9) |
| Fork C, cache enabled | [`GenerelSchwerz/llama.cpp` `71bc85d0e`](https://github.com/GenerelSchwerz/llama.cpp/commit/71bc85d0e) |

> [!NOTE]
> Commit `71bc85d0e` adds generic grouped execution for ungated routed FFNs with separate up and down expert banks. The implementation is layout-driven and is not restricted to Nemotron.

## Launch commands

These commands preserve `-t 12` and the complete measured geometry for comparison. They are not deployment defaults. Remove fixed CPU tuning unless you have measured it on your host, and retune context, batch, ubatch, parallelism, placement, KV, cache, and pinning values for your hardware.

```bash
STOCK_SERVER=/path/to/stock-llama.cpp/build/bin/llama-server
CACHE0_SERVER=/path/to/GenerelSchwerz-llama.cpp-cache0/build/bin/llama-server
CACHE_SERVER=/path/to/GenerelSchwerz-llama.cpp/build/bin/llama-server
MODEL=/path/to/NVIDIA-Nemotron-3.5-Lightning-30B-A3B-Q4_K_M.gguf
```

```bash
# Stock A
CUDA_VISIBLE_DEVICES=0 "$STOCK_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 32768 -b 8192 -ub 4096 -np 1 -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 24 \
  --cache-ram 0 --spec-type none --log-colors off
```

```bash
# Fork B: cache disabled
CUDA_VISIBLE_DEVICES=0 "$CACHE0_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 32768 -b 8192 -ub 4096 -np 1 -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 24 \
  --moe-expert-cache-size 0 --cache-ram 0 --spec-type none --log-colors off

# Fork C: matched-VRAM cache72 run
CUDA_VISIBLE_DEVICES=0 "$CACHE_SERVER" --model "$MODEL" --host 127.0.0.1 --port 8080 \
  -c 32768 -b 8192 -ub 4096 -np 1 -n 512 \
  --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo \
  --fit off --jinja -ngl all --n-cpu-moe 24 \
  --moe-expert-cache-size 72 --cache-ram 0 --spec-type none --log-colors off
```

Request: 7,515 prompt tokens plus exactly 512 generated tokens, temperature 0, top-p 1, min-p 0, seed 12345.

## Raw results

| Variant | Prefill | TTFT | Decode | Wall | Loaded VRAM | Peak VRAM | Result |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Stock A | 5,060.65 tok/s | 1,497.3 ms | 57.042 tok/s | 10.456 s | 15,532 MiB | 15,712 MiB | 512 tokens; length stop |
| Fork B, cache0 | 5,649.90 tok/s | 1,341.5 ms | 56.557 tok/s | 10.377 s | 15,330 MiB | 15,510 MiB | 512 tokens; length stop |
| Fork C, cache72 | 4,793.59 tok/s | 1,587.8 ms | 114.873 tok/s | 6.045 s | 14,926 MiB | 15,726 MiB | 512 tokens; length stop |

Against stock at only 14 MiB, or 0.09%, higher peak VRAM, cache72 delivered:

- 2.01x decode throughput, a 101.4% increase.
- 42.2% lower request wall time.
- 5.3% lower prefill throughput.

```mermaid
xychart-beta
    title "Nemotron NP1 decode at close peak VRAM"
    x-axis ["Stock", "Fork cache0", "Fork cache72"]
    y-axis "tokens/s" 0 --> 130
    bar [57.042, 56.557, 114.873]
```

## Correctness and profiling

- Stock and fork cache0 produced the same output SHA-256: `a8ccd164049cb44183608661ee426aebb1de5e1c8b2b814065c6e6c60ccdf3b0`.
- Cache72 produced coherent, exactly accounted output with SHA-256 `23c9e3e0bc159499986c5554fe85c3726f7388de31cac9c271cd2a898ca58915`. Its experts execute on the GPU, while the stock and cache0 controls execute the selected CPU-MoE placement. This is the established CPU/GPU numerical-path difference, not a length, parser, fallback, or malformed-output failure.
- The cache72 Nsight Systems report contains 424,766 kernel rows, including 11,753 `moe_grouped_plan_decode` launches.
- The server reused 508 graphs and reported no grouped fallback, rollback, preparation error, or completion error.
- Teardown was clean.

The run validates NP1 grouped decode for the ungated two-bank layout. NP4 still needs coverage.
