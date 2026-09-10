# Hardware setup guides

These guides turn the fork's recorded measurements into starting configurations for common NVIDIA VRAM sizes. They cover ordinary llama.cpp placement and the CUDA-only MoE cache, but the detailed evidence is concentrated on MoE because that is where VRAM and system RAM interact most strongly.

For a containerized CUDA build with host-mounted model files, use [Docker Compose for large MoE models](Docker-Compose-for-Large-MoE-Models).

> [!IMPORTANT]
> The 4, 8, and 12 GB entries are fits measured on a 16 GB GPU, not tests on physical lower-capacity cards. Driver reservations, display use, and allocator behavior can leave less usable memory on a smaller card. Start below the measured boundary when the application cannot use the full nominal capacity.

## Pick a guide

| GPU VRAM | Conservative use | Evidence-backed MoE examples | Guide |
| ---: | --- | --- | --- |
| 4 GiB | One request, 4K context, Q8 KV, `ub=512`, model-specific cache | Qwen cache12 at 3,724 MiB; Gemma cache12 at 3,946 MiB; GPT-OSS cache4 at 3,302 MiB | [4 GiB VRAM setup](4GB-VRAM-Setup) |
| 8 GB | One request, Q8 KV, small physical batch, modest expert cache | Qwen 3.6 Q4_K_M at 7,539 MiB peak; Ornith at 7,296 MiB peak | [8 GB VRAM setup](8GB-VRAM-Setup) |
| 12 GB | Long single-stream context, larger cache or MTP depth one | GPT-OSS at 11,475 MiB; Gemma 4 at 10,291 MiB; Ornith MTP at 9,246 MiB | [12 GB VRAM setup](12GB-VRAM-Setup) |
| 16 GB | Larger caches and measured NP4/NP8/NP16 fan-out | Qwen 3.6 Q4_K_M up to 14,675 MiB; Gemma 4 up to 14,997 MiB | [16 GB VRAM setup](16GB-VRAM-Setup) |

The complete measurements, including prompt depth, output length, prefill and decode rates, source revisions, and interpretation limits, are on [Owner-verified benchmark evidence](Owner-Verified-Benchmark-Evidence).

## Evidence labels

- **Verified by GenerelSchwerz** means the run has a preserved command and result, exact completion accounting, and clean teardown. Each result states whether it used profiling; the public-build [Flash Next showcase](Notable-Runs) deliberately measures unprofiled throughput. Do not assume every verified row has an Nsight capture.
- **Measured under the tier ceiling** means the process peak was below the named VRAM size on the 16 GB test GPU. It does not prove the same binary will have identical allocator behavior on a smaller GPU.
- **Recommended start** is a deliberately more conservative configuration derived from those runs. It is not a separately measured benchmark.
- **Community report** means a result supplied by another user. Community reports are kept separate from owner-verified results.

## Test system

Owner-verified measurements used one NVIDIA GeForce RTX 5070 Ti with 16,303 MiB reported VRAM, 62.1 GiB system RAM, Linux, and CUDA. The benchmark requests used fixed prompts and completion limits. Unless a row says otherwise, they used non-mmap loading, no prompt cache, no warmup, no speculative decoding, and one GPU.

These numbers are not expected throughput for every card with the same capacity. GPU architecture, PCIe link, host memory bandwidth, storage residency, model quantization, and request mix all matter.

`NP1`, `NP4`, and similar labels are the number of simultaneous requests and correspond to the server's `-np` capacity in these fixtures. The `-c` value is the total context pool; the per-slot limit becomes smaller as `-np` rises.

## How rates are reported

| Measurement | Definition |
| --- | --- |
| Server prefill | `prompt eval` tokens per second reported by `llama-server`. At fan-out this is shown as a per-request range. |
| Effective prefill | Total prompt tokens divided by the last first-token time in a simultaneous fan-out. It includes service ordering and is not an isolated kernel rate. |
| Request decode | Completion tokens after the first output divided by that request's decode window. |
| Aggregate decode | All completion tokens divided by the shared first-output-to-last-output window. Use this for parallel throughput; do not add per-request rates. |
| Loaded / peak VRAM | Process VRAM after model load and the highest observed process VRAM during the measured request. |

TTFT is listed separately where useful. It is never converted into a made-up prefill rate when the run did not capture a valid prompt measurement.

## System RAM for MoE caching

The GPU cache does not eliminate the host copy of cold expert weights. With `--load-mode none`, budget the complete cold expert source, other host-resident tensors, runtime buffers, the operating system, and applications. File size provides a conservative starting estimate, but GPU placement and supported lazy tensors change the breakdown. For example, [Flash Next](Notable-Runs#ram-and-vram-budget) uses `--load-mode none --lazy-mode on` to leave its large PLE table file-backed while loading ordinary weights. With whole-model mmap, file pages appear in the operating system's page cache and can be reclaimed; low anonymous `Used` memory does not mean the model is resident or free from page faults.

For performance tuning, use `--load-mode none` whenever the complete cold expert source fits. It keeps grouped decode available. Use mmap only when RAM limits require it: mmap falls back to the slower established cached decode implementation, and the optional pinned L2 mitigates repeat source misses without restoring grouped decode. See [MoE cache flags and 16 GB setup](MoE-Cache-Flags-and-16GB-Setup) before tuning cache or load flags.

| Published model file | File size | Practical non-mmap RAM target |
| --- | ---: | ---: |
| [LFM2.5-8B-A1B Q3_K_M](https://huggingface.co/AtomicChat/LFM2.5-8B-A1B-GGUF/blob/main/lfm25-8b-a1b-Q3_K_M.gguf) | 4.1 GB | 8 GB minimum; 16 GB preferred |
| [Qwen3.6-35B-A3B Q4_K_M](https://huggingface.co/ggml-org/Qwen3.6-35B-A3B-GGUF/blob/main/Qwen3.6-35B-A3B-Q4_K_M.gguf) | 20.4 GB | 32 GB minimum; more for parallel services |
| [Ornith-1.5-35B-A3B APEX MTP I-Compact](https://huggingface.co/mudler/Ornith-1.5-35B-A3B-APEX-MTP-GGUF/blob/main/Ornith-1.5-35B-A3B-APEX-MTP-I-Compact.gguf) | 17.4 GB | 32 GB |
| [Gemma-4-26B-A4B-it Q4_0](https://huggingface.co/ggml-org/gemma-4-26B-A4B-it-GGUF/blob/main/gemma-4-26B-A4B-it-Q4_0.gguf) | 14.6 GB | 24 GB minimum; 32 GB preferred |
| [GPT-OSS-20B MXFP4](https://huggingface.co/ggml-org/gpt-oss-20b-GGUF/blob/main/gpt-oss-20b-MXFP4.gguf) | 12.1 GB | 24 GB minimum; 32 GB preferred |
| [NVIDIA Nemotron 3.5 Lightning 30B-A3B Q4_K_M](https://huggingface.co/AtomicChat/NVIDIA-Nemotron-3.5-Lightning-30B-A3B-GGUF/blob/main/NVIDIA-Nemotron-3.5-Lightning-30B-A3B-Q4_K_M.gguf) | 25.0 GB | 32 GB minimum; 48 GB preferred |

These RAM targets are planning margins, not measured peak-RSS claims. The preserved benchmark harness did not record trustworthy process RSS for every run.

## Ordinary dense or full-GPU models

For [`llama/main`](Llama-Main), [`llama/dev`](Llama-Dev), or [`beellama/main`](BeeLlama-Main), begin with automatic placement and the exact binary's normal options:

```sh
./build/bin/llama-server \
  --model /path/to/model.gguf \
  -ngl auto -fit on \
  -c 8192 -b 2048 -ub 512 -np 1 \
  -fa on -ctk q8_0 -ctv q8_0 \
  --jinja
```

Increase context, parallel slots, and batch size only after checking loaded and peak VRAM. The branch pages document only this fork's additions; use the [upstream llama.cpp documentation](https://github.com/ggml-org/llama.cpp) for normal model placement and server behavior.

## MoE tuning order

1. Use a CUDA build and confirm the model loads with cache size `0`.
2. Set `--load-mode none` explicitly so grouped decode remains available. Use mmap only if the complete cold expert source cannot fit in system RAM.
3. Set `-fit off`, choose a conservative cache size, and keep 1 to 2 GiB of VRAM headroom.
4. Measure prompt processing and generation separately at the intended context and `-np`.
5. Raise the cache before raising `-ub` when decode misses dominate. Raise `-ub` only when prefill is the target and the request still fits.
6. If mmap is unavoidable, measure its miss behavior before adding the pinned L2. L2 does not restore grouped decode.
7. Add MTP or another drafter only after the target-only run is correct and stable.

[4 GiB](4GB-VRAM-Setup) - [8 GB](8GB-VRAM-Setup) - [12 GB](12GB-VRAM-Setup) - [16 GB](16GB-VRAM-Setup) - [Evidence](Owner-Verified-Benchmark-Evidence) - [Home](Home)
