# `llama/dev`

[`llama/dev`](https://github.com/GenerelSchwerz/llama.cpp/tree/llama/dev) is the integration branch between [`llama/main`](Llama-Main) and the MoE cache branches. It contains every `llama/main` fork control plus newer attention-workspace changes that are still being qualified before promotion.

> [!NOTE]
> **Backend requirement:** `llama/dev` is not CUDA-only. Live-context workspace sizing is backend-generic where the memory layout supports it. Compact causal masks are implemented for CPU and CUDA at this audited tip; unsupported accelerators keep the dense mask.

Audited wiki baseline: `4d60222d6` on 2026-09-04. It contains the current `llama/main` feature set and the same CPU/CUDA/Vulkan sparse GDN snapshot support.

## What it adds

- Automatic [compact causal attention masks](Compact-Causal-Masks) for eligible Flash Attention graphs.
- Opt-in [live-context workspace sizing](Live-Context-Workspace) from the padded live KV extent instead of the configured maximum context.
- Live-context workspace support for standard attention, direct hybrid attention/recurrent memory, and ISWA hybrid memory.
- Conservative fallback to the ordinary dense mask or full-context workspace when eligibility cannot be proven.

All [pinned KV](Pinned-Host-KV), partial [target](Partial-Target-KV-Residency)/[draft](Independent-Draft-KV-Residency) placement, [phase-aware workspace](Phase-Aware-Workspace), [draft ubatch](Independent-Draft-Ubatch), and [capped MTP](Capped-MTP-Recurrent-Planes) controls come from `llama/main`. See [llama/main flags and 16 GB setup](Llama-Main-Flags-and-16GB-Setup) for their CLI surface.

## Compact causal masks

An ordinary causal attention mask scales with both the number of query tokens and the physical KV extent. For a simple ordered causal prefix, the same visibility boundary can be represented by one compact index per query row. `llama/dev` uses that compact representation automatically when the runtime, cache, graph, and backend all certify that it is equivalent.

The compact path is intentionally narrow. It declines cases such as multiple active streams, sliding-window attention, ALiBi, gaps or reordered KV cells, model-specific mask edits, and unsupported accelerator backends. Those cases retain the ordinary dense mask. There is no user-facing switch for compact masks.

## Live-context workspace

`--live-context-workspace` changes compute-buffer reservation, not persistent KV allocation. Supported attention graphs initially reserve against a small padded live KV extent and grow geometrically as the active context grows, up to the configured context capacity. This can avoid paying the maximum-context attention workspace cost before the sequence reaches that depth.

The option composes with `--phase-aware-workspace`: one sizes by live KV extent, while the other separates prompt and generation token-shape peaks. Either option can cause the scheduler backing to be resized as the workload changes.

## Expected results

- The largest memory savings are expected when configured context is much larger than the current live sequence.
- Compact masks can reduce mask allocation and host-to-device mask traffic for eligible single-stream causal attention.
- Persistent model weights and KV storage do not shrink. Use KV quantization or host/partial KV placement for those allocations.
- Workspace can grow during a long request or later turn, so startup VRAM is not the eventual peak.
- Resizing and graph changes can have a cost. Neither feature is a universal throughput improvement.

No fixed memory or speed ratio is claimed. Measure startup, prompt peak, deep-context decode, and later-turn regrowth with the same model and workload.

## Compatibility and limits

- Compact causal-prefix masks have CPU and CUDA implementations at this audited tip. Other accelerator backends use the dense path unless they expose compatible support.
- Compact masks require Flash Attention and a provably simple causal prefix. Dense masks remain the correctness path for other shapes.
- Live-context sizing requires a supported attention memory implementation. Unsupported or no-allocation contexts retain full-context reservation and emit a warning.
- Parallel and multi-sequence workloads normally need richer mask structure and may receive less benefit than a single ordered sequence.
- This is a development branch. Use `llama/main` when these additional workspace changes are not needed.

## Start here

```sh
git clone --branch llama/dev https://github.com/GenerelSchwerz/llama.cpp.git
cd llama.cpp
cmake -B build -DGGML_CUDA=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 20
./build/bin/llama-server --help
```

Continue with [llama/dev flags and 16 GB setup](Llama-Dev-Flags-and-16GB-Setup).

[Hardware guides](Hardware-Setup-Guides) - [Feature index](Feature-Index) - [Back to Home](Home)
