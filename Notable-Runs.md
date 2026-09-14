# Notable runs

This page records reproducible runs on GenerelSchwerz's hardware. Use the [hardware setup guides](Hardware-Setup-Guides) for broader recommendations and the [benchmark comparison showcase](Benchmark-Comparison-Showcase) for stock-versus-fork tests.

## Qwen3.8 Flash Next: 55.54 tok/s with 64K Q8 context and full pinning

On September 14, 2026, unified `moe-cache` commit [`925933801`](https://github.com/GenerelSchwerz/llama.cpp/commit/92593380102129b68a5c526d83cb59eb608a0b6d) generated **1,024 tokens at 55.54 tok/s** with a 65,536-token Q8 K/V context allocation. This was the first request after a `--no-warmup` launch. Its 158-token prompt fits within the 512-token microbatch, so the initial decode result does not depend on a multi-batch long prefill.

> [!IMPORTANT]
> **64K is the allocated context capacity, not the prompt depth.** This result measures initial decode after a 158-token prompt. It does not claim 55.54 tok/s at 64K of populated context.
>
> **This is a true full-pin run.** The launch omits `--moe-expert-cache-host-pinned-mb`, so the complete 53,237.50 MiB expert backing is pinned. It is suitable for a 64 GB-class Linux host that permits that allocation. It is not evidence that Windows WDDM will grant the same pin.

### Unified-run results

| Measurement | Result |
| --- | ---: |
| Prefill throughput, server timing | **115.86 tok/s** |
| Prefill time | 1.364 s |
| Decode throughput, server timing | **55.54 tok/s** |
| Decode throughput, streamed client timing | **55.54 tok/s** |
| Time to first generated text | 1.390 s |
| Decode window | 18.419 s |
| Total request wall time | 19.814 s |
| Input / generated / total tokens | 158 / 1,024 / 1,182 |
| Context capacity / simultaneous requests | 65,536 / 1 |
| KV cache types | Q8_0 K / Q8_0 V |
| Loaded / peak GPU memory | 14,681 / 15,145 MiB |
| GPU cache slots per expert tensor | 80 |
| Tensor caches / grouped layers covered | 144 / 48 of 48 |
| Decode overlap queued / discarded | 1,023 / 0 |
| Grouped fallback / rollback / errors | 0 / 0 / 0 |
| Cache hits / misses / evictions | 30,957 / 20,847 / 9,510 |
| Completion | 1,024 tokens; `length` stop |

The response used all 1,024 generated tokens in the model's reasoning channel and did not reach final content before the length limit. The reasoning was coherent deployment planning, but this run is published as a decode-throughput result rather than a completed-answer example. The earlier 47.00 tok/s run below remains the better output-quality reproduction because its reasoning budget forces a final answer.

### Second benchmark: 7,382-token prefill

The second cold launch kept the same source, model, full pinning, cache80, 64K Q8 context, and acceleration flags. It replaced the 158-token request with the established long-context documentation dossier and limited generation to 64 tokens so request time remained dominated by prompt processing.

| Measurement | Result |
| --- | ---: |
| Prefill throughput, server timing | **442.35 tok/s** |
| Prefill time | 16.688 s |
| Decode throughput, server timing | 48.52 tok/s |
| Decode time | 1.299 s |
| Time to first generated text | 16.705 s |
| Total request wall time | 18.009 s |
| Input / generated / total tokens | 7,382 / 64 / 7,446 |
| Context capacity / simultaneous requests | 65,536 / 1 |
| Loaded / peak GPU memory | 14,681 / 15,571 MiB |
| Tensor caches / grouped layers covered | 144 / 48 of 48 |
| Decode overlap queued / discarded | 63 / 0 |
| Grouped fallback / rollback / errors | 0 / 0 / 0 |
| Cache hits / misses / evictions | 121,998 / 143,608 / 132,271 |
| Completion | 64 tokens; `length` stop |

The prompt is 27,609 bytes of real llama.cpp documentation followed by the same deployment-planning task, with SHA-256 `7b14ea48a1fbc13672693fb2606af5cfcca80de913c95f97580924c61dd5dcb4`. Runtime telemetry recorded 2,538 prefill cache operations, zero CPU packing, zero staging tiles, and zero upload errors. Backend-sampled overlap, Flash Next staged inputs, and staged PLE prefetch all activated after prefill.

To reproduce this arm, use the exact unified launch below with `-n 64` and send the long fixture as one user message. The 7,382 tokens span multiple 512-token microbatches, so this is one observed prefill result rather than a deterministic average or a claim of exact output parity with another build. The 48.52 tok/s decode figure covers only 64 tokens at a deeper context and is secondary to the prefill measurement.

#### Windows-like 24 GB partial-pin arm

A third cold launch repeated the long-prefill benchmark with one configuration change: `--moe-expert-cache-host-pinned-mb 22888`. The limit is 23,999,807,488 bytes, only 192,512 bytes below 24 GB decimal. This tests the fork's bounded partial-pin path on Linux with a Windows-like pin allowance; it is not a native WDDM result.

| Measurement | Full pin | 24 GB partial pin | Partial / full |
| --- | ---: | ---: | ---: |
| Prefill throughput | **442.35 tok/s** | **194.62 tok/s** | 44.00% |
| Prefill time | 16.688 s | 37.930 s | 2.27x |
| 64-token decode throughput | 48.52 tok/s | 33.69 tok/s | 69.44% |
| Request wall time | 18.009 s | 39.894 s | 2.22x |
| Loaded / peak GPU memory | 14,681 / 15,571 MiB | 14,621 / 15,511 MiB | - |

The partial-pin run placed 23,370,141,696 source bytes in directly registered groups and reached 23,908,143,104 pinned bytes including staging. It materialized 315,087,705,600 bytes through 2,498 helper jobs. Prefill spent 20.992 seconds packing 289,629.43 MiB on the CPU and used 406,986 staging tiles. This staging work explains most of the 22-second prefill gap; the GPU allocation changed by only 60 MiB.

Backend sampling, decode overlap, decode-boundary overlap, Flash Next staged inputs, staged PLE prefetch, phase-aware workspace, live-context workspace, and all 48 grouped layers remained operational. Predictive host prepacking was requested but reported `disabled reason=optional host budget`: after source registration and required staging, only 91,664,384 bytes remained under the 24 GB limit. The run completed with zero grouped fallbacks, rollbacks, or upload errors.

Both arms produced the same 64-token reasoning SHA-256, `a1e4332df0d126aeb2e514f88f95551c1452a32f09a338a3797a1797c846da7b`. Their aggregate cache counters differed slightly, so the matching output does not prove identical internal expert routes. Treat the speed ratio as a controlled single-run observation, not a universal Windows estimate.

#### Short-prompt partial-pin decode

A separate cold launch used the same 64K Q8 context capacity and 24 GB partial-pin limit with the original 158-token prompt and a 1,024-token completion. This isolates sustained initial decode from the 64-token tail of the long-prefill test.

| Measurement | Full pin | 24 GB partial pin | Partial / full |
| --- | ---: | ---: | ---: |
| Prefill throughput | **115.86 tok/s** | **31.49 tok/s** | 27.18% |
| Decode throughput, server timing | **55.54 tok/s** | **36.18 tok/s** | 65.14% |
| Decode throughput, streamed client timing | **55.54 tok/s** | **36.19 tok/s** | 65.16% |
| Decode time | 18.419 s | 28.272 s | 1.53x |
| Request wall time | 19.814 s | 33.303 s | 1.68x |
| Loaded / peak GPU memory | 14,681 / 15,145 MiB | 14,621 / 15,085 MiB | - |

The complete 1,024-token reasoning output matched the full-pin arm with SHA-256 `fcc014df69b36b44941cdfe6f74ba2c4661b9a48917a001bf9c404b79dba3e3f`. Cache hits, misses, evictions, grouped calls, and transfer bytes also matched exactly. All 48 grouped layers ran without fallback or errors, and decode overlap queued 1,023 positions with zero discards.

An otherwise identical 12,288-token-capacity partial-pin run reached 36.36 tok/s and produced the same output and cache counters. The 0.47% difference shows that allocated 64K capacity is not the material partial-pin decode cost when live-context workspace is enabled. The low short-prefill result is one cold, state-sensitive observation and must not replace the 7,382-token prefill comparison above.

### Enabled feature composition

The launch requested the complete applicable non-MTP composition:

- backend sampling;
- decode overlap;
- decode-boundary overlap;
- Flash Next staged token and PLE inputs;
- lazy PLE row prefetch;
- phase-aware workspace;
- live-context workspace;
- the cache's grouped expert prefetch and cache80 policy.

Runtime logs confirmed backend-sampled decode overlap, Flash Next staged inputs, staged PLE prefetch, 1,018 CUDA graph reuses, and grouped execution for all 49,104 routed group calls. Predictive host prepacking was requested with `GGML_CUDA_MOE_EARLY_ROUTER=1`, then correctly reported `disabled reason=no adjacent staged groups`: full pinning has no pageable expert groups to stage. MTP was disabled.

### Exact unified launch

Build commit `92593380102129b68a5c526d83cb59eb608a0b6d` as a Release CUDA build for the target GPU. The measured local binaries had these hashes:

```text
llama-server:     7c815c4e48383b935356e6d33fb7f784b464a6a508d1996fcbd58b0becdeefd0
libggml-cuda.so:  04d343c676e9a38771208933285164edb8634f35aec9eadef6769fce4bcb8399
libllama.so:      c4235c320f0d293d28d7fef8d337642372a7e0700c47cc798b28902b0f48d466
```

Use the same Q3_K_XL model revision and hardware described in [the earlier public run](#get-the-same-public-source-and-model) and [exact test machine](#exact-test-machine). Start the server without a warmup request:

```sh
env \
  CUDA_VISIBLE_DEVICES=0 \
  GGML_CUDA_MOE_EARLY_ROUTER=1 \
  GGML_CUDA_MOE_EARLY_ROUTER_LOOKAHEAD=1 \
  LD_LIBRARY_PATH="$PWD/build/bin" \
./build/bin/llama-server \
  --offline \
  --model ./models/Qwen3.8-Flash-Next-GGUF/UD-Q3_K_XL/Qwen3.8-Flash-Next-UD-Q3_K_XL-00001-of-00003.gguf \
  --spec-type none \
  -c 65536 -b 4096 -ub 512 -np 1 -t 12 \
  -ngl all -fa on -fit off \
  --load-mode none --lazy-mode on \
  --moe-expert-cache-size 80 \
  -ctk q8_0 -ctv q8_0 -kvo \
  --cache-ram 0 --jinja --no-warmup \
  --backend-sampling \
  --decode-overlap \
  --decode-boundary-overlap \
  --ple-prefetch \
  --phase-aware-workspace \
  --live-context-workspace \
  --experimental-logs \
  -n 1024 \
  --alias moe-cache-all-flags-fullpin-64k \
  --host 127.0.0.1 --port 8080
```

Do not add `--reasoning-budget` to this exact benchmark. The reasoning-budget sampler is incompatible with backend sampling and would make the request fall back from decode overlap. Send the same one-message prompt shown in [the exact chat request below](#send-the-exact-chat-request), with `model` changed to `moe-cache-all-flags-fullpin-64k`. Keep temperature zero, seed 12345, `cache_prompt: false`, and `max_tokens: 1024`.

This was one unprofiled run, not an average or a claim about populated 64K performance. The request completed with exact token accounting, the server reported no runtime errors, and the harness verified clean process, port, and GPU teardown.

## Qwen3.8 Flash Next: 47.00 tok/s on public moe-cache

On September 7, 2026, a clean build of public `moe-cache` generated **1,024 tokens at 47.00 tok/s** from a 158-token deployment-planning chat. The model produced reasoning, a rollout checklist, and shell code. This run uses **no predictive expert prefetch and no speculative decoding**. It retains the branch's default frequency-aware cache replacement.

> [!IMPORTANT]
> **NVIDIA CUDA only.** These commands reproduce the tested CUDA MoE-cache setup. Do not apply this cache configuration to Vulkan, ROCm, Metal, or a CPU-only build.
>
> **12K is the allocated context capacity, not the prompt depth.** This is a short-prompt test with 158 input tokens, not a 12K or 64K prefill test.

Jump to: [results](#measured-results) - [hardware](#exact-test-machine) - [memory budget](#ram-and-vram-budget) - [build](#build) - [launch](#launch-the-server) - [request](#send-the-exact-chat-request) - [prefill tuning](#tune-prefill-separately) - [decode tuning](#tune-decode-separately) - [slower machines](#why-another-machine-may-run-slower).

### Measured results

| Measurement | Result |
| --- | ---: |
| Prefill throughput, server timing | **95.31 tok/s** |
| Prefill time | 1.658 s |
| Decode throughput, streamed client timing | **47.00 tok/s** |
| Decode throughput, server timing | 47.00 tok/s |
| Time to first generated text, including reasoning | 1.683 s |
| Decode window, first to last generated text | 21.766 s |
| Total request wall time | 23.477 s |
| Server prefill + decode time | 23.426 s |
| Input / generated / total tokens | 158 / 1,024 / 1,182 |
| Context capacity / simultaneous requests | 12,288 / 1 |
| Loaded / peak GPU memory | 13,908 / 14,384 MiB |
| Lowest available system RAM during the guarded run | 2,290 MiB |
| Cache slots per routed FFN group / model experts per group | 80 / 512 |
| Active experts per token per routed group | 10 |
| Routed groups using grouped decode | 48 / 48 |
| Completion | 1,024 tokens; `length` stop |
| Runtime errors / grouped fallback | 0 / 0 |

The 1,024-token total includes reasoning and final-answer tokens. The model reaches the requested length limit while writing the plan; this is not a claim that it completes the whole deployment procedure or that the generated script passes execution tests. The output contains substantive text and code rather than the repetitive code-fence tail of the retired run.

Read the [published output and exact measurements](Flash-Next-47-Run-Evidence) to inspect the result without access to the test machine.

This is **one measured run**, not an average, a guarantee, or an A/B speedup over stock llama.cpp. GPU-memory numbers describe device-wide usage, including the desktop. The test did not run Nsight, NCU, perf, or a diagnostic preload. It did not flush the operating-system file cache, so it does not establish cold-SSD performance.

### Exact test machine

| Component | Hardware / software |
| --- | --- |
| GPU | NVIDIA GeForce RTX 5070 Ti, 16 GB; driver reports 16,303 MiB |
| GPU interface capability | PCIe 5.0 x16; this is the reported maximum, not a measured transfer rate |
| CPU | Intel Core Ultra 9 285K, 24 cores / 24 logical CPUs |
| Motherboard | ASUS Z890 MAX GAMING WIFI7 |
| System RAM | 64 GB installed class; Linux reports 65,160,504 KiB, or 62.14 GiB usable |
| Model storage | ADATA LEGEND 800 GOLD NVMe SSD, 2 TB nominal; model files reside on Btrfs |
| Swap | zram, 62.14 GiB logical capacity; not an extra bank of physical RAM |
| Operating system | CachyOS Linux, x86_64 |
| Kernel | `7.2.2-1-cachyos` |
| NVIDIA driver | `610.57.04` |
| CUDA toolkit | `13.3.73` |
| Host compiler | GCC `16.2.1 20260810` |
| Build | Release, `-O3 -DNDEBUG`, CUDA architecture `120a-real`, native CPU tuning |
| Server CPU threads | 12 |

The run does not record DIMM part numbers, memory timings, or sustained SSD bandwidth. Do not infer those from the CPU or motherboard.

### RAM and VRAM budget

| Resource | What this run establishes |
| --- | --- |
| GPU memory after load | 13,908 MiB / 13.58 GiB, device-wide |
| GPU memory at the observed peak | 14,384 MiB / 14.05 GiB, device-wide |
| GPU headroom against the driver's 16,303 MiB total | 1,919 MiB at the peak |
| System RAM available at the tightest recorded sample | 2,290 MiB / 2.24 GiB |
| System-wide memory not reported as available at that sample | Approximately 59.90 GiB, calculated as `MemTotal - MemAvailable` |
| Server private-memory / RSS peak for this exact run | Not recorded; do not substitute the system-wide figure |
| File-backed lazy PLE tensor | 28,800,138,240 bytes / 26.82 GiB; not all simultaneously resident |

**Plan for a 64 GB-class RAM machine, not just a 16 GB GPU.** The test leaves only about 2.24 GiB of available RAM at its tightest sample. Close memory-heavy applications before loading. Do not add a second model, a large pinned L2, blanket memory locking, or heavy profiler buffers to this near-capacity configuration.

The expert cache copies selected experts into VRAM; it does not remove the complete cold expert source from host memory. Raising cache size therefore does not reclaim an equivalent amount of RAM. This differs from ordinary layer offload, where selected layers can reside on the GPU instead of using the same cache-backed host-source arrangement. With the expert cache enabled, `-ncmoe` does not move those same cached experts back to ordinary CPU execution.

Lazy PLE access uses the SSD **and** the operating-system page cache. Cached file pages occupy physical RAM but can be reclaimed. Do not add a monitor's `Used` and `Cache` fields blindly, and do not interpret a low anonymous-memory figure as proof that file-backed pages never entered RAM. Use `MemAvailable` to judge system pressure. The zram swap capacity is compressed storage within system RAM, not another 62 GiB of physical memory.

The launch below includes locks and a timeout, but those are not a memory guard. The original runner separately stopped on sustained available RAM below 500 MiB for three seconds or GPU usage above 15,872 MiB. When reproducing manually, monitor memory throughout loading and the request; stop before reaching those limits. Sampling can miss brief allocation spikes.

### Get the same public source and model

Use [public commit b46f7f7a4](https://github.com/GenerelSchwerz/llama.cpp/commit/b46f7f7a436f990932d3da3ec53380e2b9effc89), not a moving branch tip. The local checkout matched the hosted `moe-cache` SHA and had no source edits before or after the build.

Download all three shards from [Unsloth Qwen3.8-Flash-Next UD-Q3_K_XL, revision 38bb39ee](https://huggingface.co/unsloth/Qwen3.8-Flash-Next-GGUF/tree/38bb39ee97821de2c9009abb7e93950eec396e66/UD-Q3_K_XL). Do not substitute IQ4_XS, another Q3 variant, or a different model revision.

```sh
git clone --branch moe-cache https://github.com/GenerelSchwerz/llama.cpp.git llama-flash-47
cd llama-flash-47
git checkout --detach b46f7f7a436f990932d3da3ec53380e2b9effc89

hf download unsloth/Qwen3.8-Flash-Next-GGUF \
  --revision 38bb39ee97821de2c9009abb7e93950eec396e66 \
  --include "UD-Q3_K_XL/*" \
  --local-dir ./models/Qwen3.8-Flash-Next-GGUF
```

| Shard | Exact file size, bytes |
| --- | ---: |
| `Qwen3.8-Flash-Next-UD-Q3_K_XL-00001-of-00003.gguf` | 10,946,624 |
| `Qwen3.8-Flash-Next-UD-Q3_K_XL-00002-of-00003.gguf` | 49,983,253,824 |
| `Qwen3.8-Flash-Next-UD-Q3_K_XL-00003-of-00003.gguf` | 39,992,153,376 |

Together, the files occupy approximately 83.81 GiB. This setup does **not** load that entire size into RAM. It uses `--load-mode none --lazy-mode on` to keep the ordinary model/expert source in allocated memory while leaving the lazy ngram/PLE table file-backed. The 80-slot GPU cache holds only part of each routed expert bank. Do not replace this combination with whole-model mmap and expect the same execution path.

### Build

Install the dependencies from the [llama.cpp build documentation](https://github.com/ggml-org/llama.cpp/blob/master/docs/build.md). These commands reproduce the recorded CUDA/CPU build settings on the test machine. Change the toolkit path if necessary; change the architecture for a different GPU and label that result separately.

```sh
cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=/usr/bin/cc \
  -DCMAKE_CXX_COMPILER=/usr/bin/c++ \
  -DCMAKE_CUDA_COMPILER=/opt/cuda/bin/nvcc \
  -DCMAKE_CUDA_ARCHITECTURES=120a-real \
  -DGGML_CUDA=ON \
  -DGGML_NATIVE=ON \
  -DGGML_CCACHE=ON \
  -DGGML_BACKEND_DL=OFF \
  -DGGML_BLAS=OFF \
  -DGGML_CUDA_GRAPHS=ON \
  -DGGML_CUDA_FA=ON \
  -DGGML_CUDA_FA_ALL_QUANTS=OFF \
  -DGGML_CUDA_FORCE_MMQ=OFF \
  -DGGML_CUDA_FORCE_CUBLAS=OFF \
  -DGGML_CUDA_NCCL=ON \
  -DGGML_CUDA_COMPRESSION_MODE=size

flock -x /tmp/beellama-cuda-build.lock \
  flock -x /tmp/beellama-single-gpu.lock \
  cmake --build build --target llama-server -j20
```

The recorded build used shared ccache and the normal server UI provisioner. The provisioner could not download the tagged b11126 UI and used its latest-UI fallback. The benchmark calls the HTTP API directly, not the browser UI. Binary hashes identify the tested local build; a fresh build with different paths or UI assets need not produce identical binaries:

```text
llama-server:
2d0f27859186ae1f0e0ce846c5807f9dc9ce37a4a5bdfd4fc84f071065c9598b
libggml-cuda.so:
ec7849d9096068f2657fce07b5b3d72fb8356cb01d7074e69a98c47dcef0f31b
libllama.so:
7682fcf9aa0427aa119786ff2da04b1baa6c67bc8e8067d722f7fb47fbf3dea5
```

### Launch the server

Run from the checkout root. Keep other GPU tests and builds stopped. The two locks serialize cooperating build/test processes; they do not stop unrelated applications. Keep at least 500 MiB of available RAM and stop if total GPU memory exceeds 15,872 MiB. The recorded run stayed comfortably above the RAM floor and below the GPU ceiling.

Use a fresh shell without other `GGML_CUDA_MOE_*` tuning overrides. Leave `GGML_CUDA_MOE_FREQUENCY` unset to use the public default. The historical alias `early-router-flash` is only a name: this public revision contains no predictive early-router implementation.

```sh
flock -x /tmp/beellama-cuda-build.lock \
  flock -x /tmp/beellama-single-gpu.lock \
  timeout -k 5s 240s \
  env \
    SOURCE_COMMIT=b46f7f7a436f990932d3da3ec53380e2b9effc89 \
    COMPILE_OFF=1 \
    LLAMA_ATTN_ROT_DISABLE=1 \
    CUDA_VISIBLE_DEVICES=0 \
    LD_LIBRARY_PATH="$PWD/build/bin" \
  ./build/bin/llama-server \
    --offline \
    --model ./models/Qwen3.8-Flash-Next-GGUF/UD-Q3_K_XL/Qwen3.8-Flash-Next-UD-Q3_K_XL-00001-of-00003.gguf \
    --reasoning-budget 256 \
    --reasoning-budget-message "Now give the requested answer and finish all requested sections." \
    --spec-type none \
    -c 12288 \
    -b 4096 \
    -ub 512 \
    -np 1 \
    -t 12 \
    -ngl all \
    -fa on \
    -fit off \
    --load-mode none \
    --lazy-mode on \
    --moe-expert-cache-size 80 \
    -ctk q8_0 \
    -ctv q8_0 \
    -kvo \
    --cache-ram 0 \
    --jinja \
    --no-warmup \
    --experimental-logs \
    -n 1024 \
    --log-colors off \
    --alias early-router-flash \
    --host 127.0.0.1 \
    --port 24625 \
    -lv 3
```

In another terminal, check health before sending the one measured request. Do not send a warmup chat.

```sh
curl --fail http://127.0.0.1:24625/health
```

### Send the exact chat request

Save the following as `request.json`. Preserve the trailing `\n` in the user message. Do not add a system message or paste the prompt into a UI that supplies its own chat settings.

```json
{
  "temperature": 0.0,
  "top_p": 1.0,
  "min_p": 0.0,
  "presence_penalty": 0.0,
  "frequency_penalty": 0.0,
  "seed": 12345,
  "cache_prompt": false,
  "stream": true,
  "model": "early-router-flash",
  "max_tokens": 1024,
  "stream_options": {"include_usage": true},
  "messages": [
    {
      "role": "user",
      "content": "Act as the release operator. First reason through the deployment hazards, dependencies, and rollback criteria. Then explicitly finish reasoning and produce a final executable rollout plan dominated by shell commands and configuration snippets. Deploy the payments API to the blue canary pool, hold traffic at ten percent, verify latency and error budgets, and publish a signed go-or-rollback decision. Keep the reasoning brief enough to leave most of the response budget for the final plan. Include concrete scripts with error handling, configuration examples, and verification commands rather than only prose.\n"
    }
  ],
  "ignore_eos": false,
  "return_tokens": true
}
```

Send it to `/v1/chat/completions`, not `/completion`. The command saves the full streamed response, including the final usage/timing record:

```sh
curl --fail --silent --show-error --no-buffer \
  http://127.0.0.1:24625/v1/chat/completions \
  -H 'Content-Type: application/json' \
  --data-binary @request.json \
  --output response.sse \
  --write-out 'Request wall time: %{time_total} seconds\n'
```

The original runner timestamps the first and last nonempty `reasoning_content` or `content` chunks. It calculates TTFT from request start to the first such chunk, and decode speed as `(completion_tokens - 1) / (last_chunk_time - first_chunk_time)`. It counts both reasoning and answer generation, not only visible answer text. Curl's time-to-first-byte includes response headers and is **not** the same TTFT metric. Use the server's per-request timing below for a direct speed check without a custom client.

<details>
<summary>Measure the same client timing and output hashes with Python's standard library</summary>

Use this **instead of curl** for the measured request, not as a second request on an already-used server. Save it as `measure.py` next to the exact `request.json`, then run `python3 measure.py` after health succeeds. It sends one request and reports the same timing definition; it does not load another model, warm up, or retry.

```python
import hashlib
import json
import time
import urllib.request

with open("request.json", "rb") as request_file:
    body = request_file.read()
request = urllib.request.Request(
    "http://127.0.0.1:24625/v1/chat/completions",
    data=body,
    headers={"Content-Type": "application/json"},
)
stamps, content, reasoning = [], [], []
usage, finish, timings = None, None, None
started = time.perf_counter()
with urllib.request.urlopen(request, timeout=240) as response:
    for line in response:
        now = time.perf_counter()
        if not line.startswith(b"data:"):
            continue
        payload = line[5:].strip()
        if payload == b"[DONE]":
            break
        event = json.loads(payload)
        if event.get("usage"):
            usage = event["usage"]
        if event.get("timings"):
            timings = event["timings"]
        for choice in event.get("choices", []):
            delta = choice.get("delta", {})
            answer = delta.get("content") or ""
            thought = delta.get("reasoning_content") or ""
            if answer or thought:
                stamps.append(now)
            content.append(answer)
            reasoning.append(thought)
            if choice.get("finish_reason") is not None:
                finish = choice["finish_reason"]
ended = time.perf_counter()
assert usage and usage["prompt_tokens"] == 158, usage
assert usage["completion_tokens"] == 1024 and finish == "length", (usage, finish)
assert len(stamps) > 1 and any(content), "Missing generated text"
window = stamps[-1] - stamps[0]
print(json.dumps({
    "usage": usage,
    "finish_reason": finish,
    "ttft_seconds": stamps[0] - started,
    "decode_seconds": window,
    "decode_tok_s": (usage["completion_tokens"] - 1) / window,
    "request_wall_seconds": ended - started,
    "content_sha256": hashlib.sha256("".join(content).encode()).hexdigest(),
    "reasoning_sha256": hashlib.sha256("".join(reasoning).encode()).hexdigest(),
    "server_timings": timings,
}, indent=2))
```

This helper reproduces the measurement definition, not the original runner's resource guard. The curl route remains sufficient to reproduce the request and read server throughput. Treat sub-millisecond client timing differences as measurement noise, not a speedup.

</details>

### Verify the result

The recorded server reports:

```text
prompt eval time = 1657.69 ms / 158 tokens (10.49 ms per token, 95.31 tokens per second)
       eval time = 21767.86 ms / 1024 tokens (21.28 ms per token, 47.00 tokens per second)
      total time = 23425.55 ms / 1182 tokens

moe-grouped-decode: registered=48 covered=48 plan_calls=1023 plan_compiles=5 plan_reuses=1018 calls=49104 ready=49104 ready_min=1023 ready_max=1023 completed=49104 completed_min=1023 completed_max=1023 admitted_banks=147312 fallback=0 rollback=0 prepare_error=0 finish_error=0 h2d_banks=292737 h2d_bytes=223657574400
```

Check the final SSE usage for `prompt_tokens=158`, `completion_tokens=1024`, and `finish_reason="length"`. Confirm that all 48 groups execute and that fallback, rollback, prepare errors, and finish errors remain zero. Do not mistake the zeroed shutdown report for the preceding per-request report.

For an output comparison, concatenate each stream's text separately, encode it as UTF-8, and compute SHA-256:

```text
User prompt:
64759658f9c904e1fff03588f8a65b586f9f098c3b2e7d956adb1f56fe10cfeb
Answer content:
b6f509bedcdab739b071b42c666ca844b1acfacaec45172c2c3881c3c9cd13d1
Reasoning content:
18af1c0b8727d8c8790aefc38fcca3ee578ef12498db02b962d00d2f60a2e62e
```

Different hardware, kernels, builds, or prefill numerics can change the generated sequence even at temperature zero. If the output changes, report that alongside the speed instead of treating it as the identical workload. Monitor device memory with `nvidia-smi` and available RAM with `free -m`; OS file-cache pages occupy real RAM even when the monitor lists them as reclaimable cache.

After the request, stop the server with Ctrl-C and confirm the process exits and releases its GPU allocation. The recorded run cleared the process, port, and GPU without errors.

### Tune prefill separately

First reproduce the command above. Then change one setting at a time and record prompt tokens, `prompt eval` time, TTFT, decode speed, and peak memory. The changes below are tuning candidates, **not additional measured 47 tok/s configurations**.

1. **Use the intended prompt depth.** The measured 95.31 tok/s covers only 158 input tokens and includes short-request setup costs. To evaluate long-document prefill, send an actual long prompt. Increasing `-c` alone does not create one.
2. **Test a larger physical batch when the prompt can use it.** Try `-ub 1024`, then `-ub 2048`, keeping `-b 4096` initially. A 158-token prompt cannot fill even the existing 512-token microbatch, so increasing `-ub` alone has little reason to help this exact request. Larger prompts may benefit from larger matrix batches.
3. **Reserve workspace before spending all VRAM on cache slots.** If a larger microbatch cannot fit alongside cache80, test a smaller cache, such as 60, in a separate run. Larger batches increase the union of routed experts and staging demand. Do not assume the 14,384 MiB peak measured here also covers a deep prefill.
4. **Keep `-fa on`, `-ngl all`, and `-fit off` for this comparison.** Do not force a matrix kernel just because one kernel wins on another shape. The measured build leaves both forced-MMQ and forced-cuBLAS controls off.
5. **Track load time separately.** Sparse lazy PLE reads, page-cache history, and memory pressure can affect prompt processing and startup. Do not count model loading as TTFT, or quietly compare a reused prompt with a fresh one. Keep `cache_prompt=false` and use a fresh server for a clean single-request comparison.

For example, replace just the batch controls with:

```text
-b 4096
-ub 1024
```

Measure whether the larger batch helps a genuinely longer prompt. If you reduce cache size to make room, measure decode again: faster prefill can trade away generation speed.

### Tune decode separately

1. **Keep the working source mode.** Use `--load-mode none --lazy-mode on` here and confirm `covered=48`. Whole-model mmap changes the cold expert source path and can lose grouped decode. Lazy PLE mappings do not, by themselves, mean the expert banks use that mmap fallback.
2. **Spend spare VRAM on useful expert residency.** Compare cache60 with cache80 at the same prompt, output budget, KV type, and context capacity. More slots can reduce demand transfers, but the benefit depends on the generated routing pattern. At cache80 this model still holds only 80 of 512 experts per group; it is not fully resident.
3. **Leave frequency-aware replacement enabled initially.** The public grouped planner uses decaying frequency with LRU tie-breaking. It changes which unused expert to evict, not which expert the model selects. For a policy control, set `GGML_CUDA_MOE_FREQUENCY=0` before launching; remove it to return to the default. Do not confuse this with predictive prefetch.
4. **Do not increase `-ub` to accelerate one-token NP1 decode.** It mainly changes prompt/multi-row work and workspace. Keep `-ub 512` while testing cache sizes so that prefill changes do not obscure the comparison.
5. **Keep Q8 KV for an exact reproduction.** F16 KV uses more VRAM and can change kernel costs and output. It may help or hurt at another depth; test it as a separate configuration rather than promising a universal speedup. Likewise, a larger allocated context leaves less room for expert slots.
6. **Measure parallelism separately.** NP4/NP8 requests create a larger combined expert working set and share GPU, host-link, and memory bandwidth. Report both per-request latency and aggregate throughput. This NP1 run establishes neither parallel scaling nor a 47 tok/s rate per parallel client.
7. **Leave drafting off for the baseline.** MTP needs its own draft-state budget and acceptance-rate test on the drafting branch. It is not active in this result.

At high residency, additional slots cannot remove GPU-resident matrix-vector work, attention, recurrent work, or PLE row-access latency. Stop increasing the cache when measured gains flatten or the largest intended prompt leaves too little workspace.

### Why another machine may run slower

The following mechanisms come from earlier Flash Next Nsight Systems, Nsight Compute, and perf investigations on this machine. Those investigations used other cache sizes, builds, or prompts; they identify real costs but do **not** assign exact percentages to this unprofiled cache80 run.

| Possible limit | Evidence and practical check |
| --- | --- |
| Host-to-GPU expert transfers | An earlier NCU gather sample read approximately 6.53 MB from system memory in 130.88 microseconds, about 49.9 GB/s. The machine ran an active Gen5 x16 link in that investigation. A slower or narrower link can expose more transfer time. Check the negotiated link under load, cache misses, and transfer work; low GPU utilization alone does not prove PCIe saturation. |
| GPU memory bandwidth and quantized math | Earlier large Q8 weight-MMVQ samples read device memory at approximately 685-704 GB/s. These are weight operations, not automatically Q8 KV conversion. A lower-bandwidth GPU can remain slower even when expert transfers shrink. Check GPU model, clocks, power/thermal limits, and quantization before blaming the cache. |
| System-RAM pressure | This public run approaches the capacity of a 64 GB system. Reclaim, zram compression/recovery, or paging on another machine can stall progress. Check available RAM during load and generation, not only after the model reports ready. |
| SSD / lazy PLE access | Perf directly located file-backed faults inside `per_layer_token_embd.weight` during CPU row reads/dequantization. Sparse SSD reads can be latency-sensitive even at low MB/s. Use local NVMe storage; compare fault/read activity and page-cache state. The evidence does not establish bulk SSD-bandwidth saturation. |
| CPU work and scheduling | The lazy PLE row path performs CPU work even though routed expert matrix multiplication runs on CUDA. A slower CPU, fewer suitable threads, background work, or a power-limited laptop can increase gaps between GPU work. Start from 12 threads on this CPU; benchmark thread counts on yours. |
| Different execution path | Whole-model mmap, unavailable registered host sources, an unsupported graph, or a route set that cannot fit can prevent grouped execution. Inspect the per-request `moe-grouped-decode` counters. `registered=48` alone is not proof; this run also has `covered=48` and 49,104 completed calls. |
| Different workload | Long context, different prose/code, quantization, reasoning length, generated tokens, and parallel requests change attention and expert reuse. Match the exact request before comparing headline rates. |
| Profiling or competing processes | Earlier cache80 captures slowed substantially under Nsight and showed submission-time outliers not reproduced by lighter probes. Do not compare an instrumented result with this unprofiled headline. Keep builds and other GPU workloads out of the timing window. |

These findings explain why a card with the same VRAM capacity may not match the RTX 5070 Ti. They do not supply a reliable speed multiplier for a 1050 Ti, laptop GPU, or PCIe 3.0 machine.

**Do not “fix” this by forcing the whole 26.82 GiB PLE table into RAM.** This machine lacks that headroom. An earlier controlled loader-option comparison also failed to establish a meaningful decode gain from direct I/O and loaded more slowly. Keep the demonstrated loading mode unless a separate measurement justifies changing it.

Start diagnosis with the exact public revision, prompt/token counts, source mode, grouped counters, loaded/peak GPU memory, available RAM, and unprofiled server timings. Only then add a focused trace for the unexplained gap. A GPU-utilization screenshot cannot distinguish sparse disk faults, transfers, CPU scheduling, and GPU math on its own.

### Why this replaces the 53 tok/s headline

The older 12-token-prompt / 512-token-output test reached about 53 tok/s, but its generated tail repeated code fences. That makes it a poor representative coding/deployment benchmark. One historical binary also included then-uncommitted changes. This page now uses the **clean public-source 47.00 tok/s run**, its substantive prompt, complete request, and measured hardware instead. Do not present the retired 53 tok/s number as expected speed for this workload.

[16 GB setup guide](16GB-VRAM-Setup) - [Owner-verified evidence](Owner-Verified-Benchmark-Evidence) - [Home](Home)
