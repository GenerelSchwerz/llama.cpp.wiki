# MoE cache benchmarks: stock llama.cpp vs the fork

This is the public index for reproducible MoE cache measurements on one RTX 5070 Ti 16 GB system. Each model page leads with the tested launch commands and raw measurements. Internal result-directory paths are intentionally omitted because readers outside the test machine cannot use them.

## Tested builds

| Component | Revision |
| --- | --- |
| Stock comparator | [`ggml-org/llama.cpp` `733905474`](https://github.com/ggml-org/llama.cpp/commit/7339054744f109c4cd89b75689dbb8a2c154d60e) |
| MoE cache fork | [`GenerelSchwerz/llama.cpp` `0c332d714`](https://github.com/GenerelSchwerz/llama.cpp/commit/0c332d7146296ab6d3192e727c35f9c0be486cd9) |
| Current-stock check | [`ggml-org/llama.cpp` `4cbe8b070`](https://github.com/ggml-org/llama.cpp/commit/4cbe8b070bb040f3b95845408f100fbf5fb746f1) produced the same GPT-OSS output and nearly the same speed as the aligned stock comparator |

| Test system | Value |
| --- | --- |
| GPU | NVIDIA GeForce RTX 5070 Ti, 16 GB |
| Driver / CUDA toolkit | 610.57.04 / CUDA 13.3 |
| CPU threads | 12 |
| System RAM | About 62 GiB |
| Common settings | CUDA, flash attention, F16 KV, `--no-mmap`, `--no-warmup`, temperature 0, seed 12345 |
| Safety ceiling | 15,872 MiB process VRAM; runs at or above the ceiling were rejected |

## How to read the results

> [!IMPORTANT]
> Decode speed is only a fair headline comparison when peak VRAM is close. This wiki uses the following labels:
>
> - **Close:** within 5% peak VRAM. Suitable for direct speed comparison.
> - **Directional:** 5-10% apart. Useful, but the memory difference matters.
> - **Capacity tradeoff:** more than 10% apart. The raw result is retained, but it is not presented as a fair speed win or loss.

The cache-enabled rows intentionally change expert placement. Output differences between CPU and GPU expert computation are expected numerical-path differences. Same-placement or fully GPU-resident stock/fork controls must match exactly.

## Close-VRAM headline results

| Model / workload | Stock decode | Cache decode | Change | Stock peak | Cache peak | VRAM delta | Fairness |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Qwen3.6 35B NP1 | 42.793 tok/s | 111.620 tok/s | +160.84% | 15,240 MiB | 14,758 MiB | -3.16% | **Close** |
| Qwen3.6 35B NP4 | 96.919 tok/s | 220.725 tok/s | +127.74% | 13,634 MiB | 14,204 MiB | +4.18% | **Close** |
| Gemma 4 NP1 | 34.218 tok/s | 102.164 tok/s | +198.57% | 10,282 MiB | 10,630 MiB | +3.38% | **Close** |

```mermaid
xychart-beta
    title "Close-VRAM decode speed (stock/cache pairs)"
    x-axis ["Q35 N1 S", "Q35 N1 C", "Q35 N4 S", "Q35 N4 C", "Gemma S", "Gemma C"]
    y-axis "tokens/s" 0 --> 240
    bar [42.793, 111.620, 96.919, 220.725, 34.218, 102.164]
```

```mermaid
xychart-beta
    title "Close-VRAM peak allocation (stock/cache pairs)"
    x-axis ["Q35 N1 S", "Q35 N1 C", "Q35 N4 S", "Q35 N4 C", "Gemma S", "Gemma C"]
    y-axis "MiB" 0 --> 16000
    bar [15240, 14758, 13634, 14204, 10282, 10630]
```

`S` means stock and `C` means cache-enabled.

## Directional and capacity-tradeoff results

These are real measurements, but the VRAM envelopes are not close enough for an unqualified speed claim.

| Model / workload | Stock decode | Cache decode | Change | Stock peak | Cache peak | VRAM delta | Classification |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Qwen3.6 28B REAP NP1 | 58.849 | 137.903 | +134.33% | 14,082 | 13,270 | -5.77% | Directional |
| Gemma 4 NP4 | 73.955 | 140.927 | +90.56% | 12,898 | 13,756 | +6.65% | Directional |
| GPT-OSS NP1 | 143.716 | 135.792 | -5.51% | 13,558 | 11,216 | -17.27% | Capacity tradeoff |
| GPT-OSS NP4 | 386.070 | 284.072 | -26.42% | 13,526 | 11,442 | -15.41% | Capacity tradeoff |
| DeepSeek NP1 | 6.097 | 7.036 | +15.40% | 8,222 | 9,206 | +11.97% | Capacity tradeoff |
| DeepSeek NP4 | 15.159 | 15.772 | +4.04% | 8,224 | 9,208 | +11.96% | Capacity tradeoff |
| LFM Q5 NP1 | 273.787 | 150.198 | -45.14% | 7,852 | 4,288 | -45.39% | Capacity tradeoff |
| LFM Q3 NP1 | 290.445 | 170.600 | -41.26% | 6,020 | 3,516 | -41.59% | Capacity tradeoff |
| Ornith NP1 | 35.964 | 86.877 | +141.57% | 9,836 | 7,810 | -20.60% | Capacity tradeoff |
| Ornith NP4 | 78.617 | 150.011 | +90.81% | 8,168 | 7,256 | -11.17% | Capacity tradeoff |

All speed values are tokens/second and all VRAM values are MiB. See the model pages for TTFT, prefill, wall time, exact launch settings, and failure notes.

## Model reports

| Report | Quant / layout | Coverage |
| --- | --- | --- |
| [Qwen3.6 Q4_K_M](Benchmark-Qwen3.6-Q4_K_M) | Q4_K_M | 35B NP1/NP4 and 28B REAP NP1 |
| [Gemma 4 Q4_0](Benchmark-Gemma4-Q4_0) | Q4_0 | NP1 and NP4 |
| [GPT-OSS 20B MXFP4](Benchmark-GPT-OSS-20B-MXFP4) | MXFP4 | NP1 and NP4 |
| [DeepSeek Coder V2 Lite Q4_K_M](Benchmark-DeepSeek-Coder-V2-Lite-Q4_K_M) | Q4_K_M | NP1 and NP4 |
| [LFM2.5 8B A1B Q5/Q3](Benchmark-LFM2.5-8B-A1B-Q5_K_M) | Q5_K_M / Q3_K_M | NP1, plus Q5 NP4 controls |
| [Nemotron 3.5 Lightning 30B A3B](Benchmark-Nemotron-3.5-Lightning-30B-A3B-Q4_K_M) | Q4_K_M | NP1 controls; cache path fails closed |
| [Ornith 1.5 35B A3B APEX](Benchmark-Ornith-1.5-35B-A3B-APEX-I-Compact) | I-Compact | Target-only NP1 and NP4 |

## Metric definitions

| Metric | Meaning |
| --- | --- |
| TTFT | Wall time from request submission to first output token |
| NP1 prefill | Server-reported prompt-eval throughput |
| NP4 effective prefill | Sum of actual prompt tokens divided by the slowest request TTFT; includes scheduling and is not kernel-only throughput |
| NP1 decode | One request's completion throughput |
| NP4 decode | Aggregate completion throughput across four concurrent requests |
| Peak VRAM | Highest measured process VRAM during the run |

The server launch blocks include every model and performance-affecting flag from the measured runs. Executable/model paths and arbitrary ports are made portable, while the provenance environment fields and `nsys profile` wrapper are omitted. Measurements were collected under Nsight Systems. Sampling was sent in the completion request: temperature 0, top-p 1, min-p 0, seed 12345, and the output limit shown on each page.

See [Future model coverage](Benchmark-Future-Coverage) for missing architecture and quant coverage.
