# Hardware setup guides

Choose a conservative starting configuration by available NVIDIA VRAM. The MoE results use CUDA; ordinary llama.cpp placement still follows upstream backend support.

> [!IMPORTANT]
> The owner measured the 4, 8, and 12 GB ceilings on a 16 GB RTX 5070 Ti. They are allocation targets, not tests on physical lower-VRAM cards.

> [!IMPORTANT]
> **WINDOWS USERS:** Follow [Windows WDDM setup](Windows-WDDM-Partial-Pinning). Use matched fork DLLs and verify the host-pinning budget that Windows grants.

> [!WARNING]
> Do not copy hardware tuning blindly. General launch examples omit `-t`/`--threads` so llama.cpp can choose its default. If you set `-t`, `-tb`/`--threads-batch`, CPU masks or ranges, polling, priority, or NUMA policy, tune them for your CPU and concurrent workload. Also retune context, batch, ubatch, parallel slots, GPU layers or splits, CPU-MoE placement, KV types, cache size, and host-pinned budget for your model and memory limits. Fixed values on benchmark and reproduction pages describe the recorded run, not a universal recommendation.

## Pick a guide

| VRAM target | Start with | Measured examples | Guide |
| ---: | --- | --- | --- |
| 4 GiB | NP1, 4K context, Q8 KV, `ub=512`, small model-specific cache | Qwen cache12 at 3,724 MiB; Gemma cache12 at 3,946 MiB; GPT-OSS cache4 at 3,302 MiB | [4 GiB](4GB-VRAM-Setup) |
| 8 GB | NP1, Q8 KV, `ub=512`, modest cache | Qwen at 7,539 MiB; Ornith at 7,296 MiB | [8 GB](8GB-VRAM-Setup) |
| 12 GB | Long NP1 context, larger cache, or MTP depth one | GPT-OSS at 11,475 MiB; Ornith MTP at 9,246 MiB | [12 GB](12GB-VRAM-Setup) |
| 16 GB | Large cache or measured NP4/NP8/NP16 service | Qwen up to 14,675 MiB; Gemma up to 14,997 MiB | [16 GB](16GB-VRAM-Setup) |

Read [Owner-verified benchmark evidence](Owner-Verified-Benchmark-Evidence) for the exact prompt depth, output length, source revision, prefill, decode, and validation status.

## Read the labels correctly

- **Owner-verified:** preserved command and result, exact completion accounting, coherent or explicitly qualified output, and clean teardown.
- **Measured under the tier ceiling:** process VRAM stayed below the named target on the 16 GB test GPU.
- **Recommended start:** a conservative configuration derived from evidence, not a separately measured row.
- **Community report:** a user result from this fork, kept outside owner tables.

Owner tests used an RTX 5070 Ti with 16,303 MiB reported VRAM, 62.1 GiB system RAM, Linux, CUDA, and 12 CPU threads. Hardware, PCIe width, memory bandwidth, storage, quantization, and workload can change the result.

## Metrics

| Metric | Meaning |
| --- | --- |
| Server prefill | `prompt eval` rate from `llama-server` |
| Effective prefill | Total prompt tokens divided by the last first-token time in a simultaneous fan-out |
| Request decode | One request's generated tokens divided by its decode window |
| Aggregate decode | All generated tokens divided by the shared output window |
| Loaded / peak VRAM | Process VRAM after load / highest observed value during the request |

Do not add per-request rates to estimate parallel throughput. Use aggregate decode.

## System RAM

The GPU expert cache keeps a complete cold source in host memory. With `--load-mode none`, budget that source, other host tensors, runtime buffers, the operating system, and applications. With mmap, file pages remain reclaimable but page faults can dominate.

Use `--load-mode none` when the cold source fits. If full pinning fails, use a bounded host budget. Use mmap only when you need file-backed placement.

| Model file | File size | Practical allocated-RAM target |
| --- | ---: | ---: |
| [LFM2.5-8B-A1B Q3_K_M](https://huggingface.co/AtomicChat/LFM2.5-8B-A1B-GGUF/blob/main/lfm25-8b-a1b-Q3_K_M.gguf) | 4.1 GB | 8 GB minimum; 16 GB preferred |
| [Qwen3.6-35B-A3B Q4_K_M](https://huggingface.co/ggml-org/Qwen3.6-35B-A3B-GGUF/blob/main/Qwen3.6-35B-A3B-Q4_K_M.gguf) | 20.4 GB | 32 GB minimum |
| [Ornith I-Compact](https://huggingface.co/mudler/Ornith-1.5-35B-A3B-APEX-MTP-GGUF/blob/main/Ornith-1.5-35B-A3B-APEX-MTP-I-Compact.gguf) | 17.4 GB | 32 GB |
| [Gemma-4-26B-A4B Q4_0](https://huggingface.co/ggml-org/gemma-4-26B-A4B-it-GGUF/blob/main/gemma-4-26B-A4B-it-Q4_0.gguf) | 14.6 GB | 24 GB minimum; 32 GB preferred |
| [GPT-OSS-20B MXFP4](https://huggingface.co/ggml-org/gpt-oss-20b-GGUF/blob/main/gpt-oss-20b-MXFP4.gguf) | 12.1 GB | 24 GB minimum; 32 GB preferred |
| [Nemotron 3.5 Lightning 30B-A3B Q4_K_M](https://huggingface.co/AtomicChat/NVIDIA-Nemotron-3.5-Lightning-30B-A3B-GGUF/blob/main/NVIDIA-Nemotron-3.5-Lightning-30B-A3B-Q4_K_M.gguf) | 25.0 GB | 32 GB minimum; 48 GB preferred |

These targets include planning margin, not measured peak RSS guarantees.

## Tune MoE in this order

1. Build with CUDA and load the model with cache size `0`.
2. Set `--load-mode none` and `-fit off`.
3. Choose a conservative cache and keep 1 to 2 GiB of VRAM free.
4. Measure prefill and decode separately at the intended context and parallelism.
5. Raise cache slots when decode misses dominate.
6. Raise `-ub` only when prefill needs it and the workspace fits.
7. Add a host-pinning budget if full pinning fails.
8. Add MTP, overlap, or prefetch only after the target-only baseline passes.

For Docker, use [Docker Compose for large MoE models](Docker-Compose-for-Large-MoE-Models).

[4 GiB](4GB-VRAM-Setup) - [8 GB](8GB-VRAM-Setup) - [12 GB](12GB-VRAM-Setup) - [16 GB](16GB-VRAM-Setup) - [MoE flags](MoE-Cache-Flags-and-16GB-Setup) - [Home](Home)
