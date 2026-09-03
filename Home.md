# GenerelSchwerz llama.cpp fork wiki

This repository carries five maintained user-facing branches. They serve different goals and do not all share the same lineage.

> [!IMPORTANT]
> **CUDA required for MoE caching:** `moe-cache` and `moe-cache-drafting` require an NVIDIA GPU with a CUDA build for their expert-cache and grouped-execution features. Do not select those branches for MoE caching on a non-CUDA backend. `llama/main`, `llama/dev`, and `beellama/main` do not have a blanket CUDA requirement; individual accelerator features still depend on backend support.

## Choose a branch

| Branch | Use it when | Main additions | Documentation |
| --- | --- | --- | --- |
| [`llama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/llama/main) | You want the conservative upstream-tracking branch. | Pinned CPU KV, partial target/draft KV residency, phase-aware workspace, independent draft ubatch sizing, and bounded MTP recurrent-state storage. | [Overview](Llama-Main) - [flags and 16 GB setup](Llama-Main-Flags-and-16GB-Setup) |
| [`llama/dev`](https://github.com/GenerelSchwerz/llama.cpp/tree/llama/dev) | You want newer attention-memory work before it is promoted to `llama/main`. | Everything in `llama/main`, plus automatic compact causal masks and opt-in live-context workspace sizing. | [Overview](Llama-Dev) - [flags and 16 GB setup](Llama-Dev-Flags-and-16GB-Setup) |
| [`beellama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/beellama/main) | You want normal BeeLlama features plus this fork's memory controls. | BeeLlama's feature set with added pinned and partial KV placement, phase/live workspace sizing, and MTP memory controls. Normal BeeLlama usage is documented upstream. | [Overview](BeeLlama-Main) - [fork flags and 16 GB setup](BeeLlama-Main-Flags-and-16GB-Setup) |
| [`moe-cache`](https://github.com/GenerelSchwerz/llama.cpp/tree/moe-cache) | **CUDA required.** A CUDA MoE model is larger than VRAM and CPU MoE execution is the bottleneck. | GPU LRU expert caching, sparse expert transfers, cached prefill, grouped target decode, and detailed opt-in diagnostics. | [Overview](MoE-Cache) - [flags and 16 GB setup](MoE-Cache-Flags-and-16GB-Setup) |
| [`moe-cache-drafting`](https://github.com/GenerelSchwerz/llama.cpp/tree/moe-cache-drafting) | **CUDA required.** You want speculative decoding on top of the grouped CUDA MoE cache. | Grouped draft/MTP execution and target verification, retained MTP state, graph-variant reuse, and independent draft-model cache sizing. | [Overview](MoE-Cache-Drafting) - [flags and 16 GB setup](MoE-Cache-Drafting-Flags-and-16GB-Setup) |

## Branch relationship

```text
ggml-org/llama.cpp
    |
    +-- llama/main
            |
            +-- llama/dev
                    |
                    +-- moe-cache
                            |
                            +-- moe-cache-drafting

BeeLlama lineage
    |
    +-- beellama/main
```

`beellama/main` is a separate BeeLlama-derived branch. Do not assume that a commit, state file, binary, or feature available there is interchangeable with the `llama/main` family.

## Common expectations

- GGUF compatibility begins with the branch's llama.cpp base, but fork-only cache layouts and experimental CUDA paths can have narrower backend coverage.
- A model fitting in system RAM is not the same as a model fitting in VRAM. Model weights, KV cache, compute workspace, recurrent state, draft models, and MoE expert pools all consume different allocations.
- Start with deterministic output checks before tuning. Change one memory or performance control at a time.
- Throughput depends on model architecture, quantization, context depth, batch geometry, GPU, host memory, and storage. Results from one model are not universal.
- Run the exact binary's `--help` after every update. The wiki describes the audited branch tips listed on each page, while branches continue to move.

The upstream llama.cpp documentation remains the reference for ordinary options and supported model architectures: [ggml-org/llama.cpp](https://github.com/ggml-org/llama.cpp).
