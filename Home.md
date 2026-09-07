# GenerelSchwerz llama.cpp fork wiki

<p align="center">
  <a href="https://discord.gg/ZWD8TbHXxs"><img src="images/OptLlama-Community.png" alt="OptLlama - Local LLMs. Higher potential." width="560"></a>
</p>

<h2 align="center"><a href="https://discord.gg/ZWD8TbHXxs">Join the OptLlama Discord</a></h2>

<p align="center">Get setup help, share results, and discuss local LLM performance with the community.</p>

This repository carries five maintained user-facing branches. They serve different goals and do not all share the same lineage. The [fork feature index](Feature-Index) gives every GenerelSchwerz addition its own page with backend scope, implementation links, and available design or review PRs.

> [!IMPORTANT]
> **CUDA required for MoE caching:** `moe-cache` and `moe-cache-drafting` require an NVIDIA GPU with a CUDA build for their expert-cache and grouped-execution features. Do not select those branches for MoE caching on a non-CUDA backend. `llama/main`, `llama/dev`, and `beellama/main` do not have a blanket CUDA requirement; individual accelerator features still depend on backend support.

## Choose a branch

| Branch | Use it when | Main additions | Documentation |
| --- | --- | --- | --- |
| [`llama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/llama/main) | You want the conservative upstream-tracking branch. | [Pinned host KV](Pinned-Host-KV), partial [target](Partial-Target-KV-Residency)/[draft](Independent-Draft-KV-Residency) KV residency, [phase-aware workspace](Phase-Aware-Workspace), and [bounded MTP state](Capped-MTP-Recurrent-Planes). | [Overview](Llama-Main) - [flags and 16 GB setup](Llama-Main-Flags-and-16GB-Setup) |
| [`llama/dev`](https://github.com/GenerelSchwerz/llama.cpp/tree/llama/dev) | You want newer attention-memory work before it is promoted to `llama/main`. | Everything in `llama/main`, plus [compact causal masks](Compact-Causal-Masks) and [live-context workspace](Live-Context-Workspace). | [Overview](Llama-Dev) - [flags and 16 GB setup](Llama-Dev-Flags-and-16GB-Setup) |
| [`beellama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/beellama/main) | You want normal BeeLlama features plus this fork's memory controls. | BeeLlama's feature set with this fork's KV/workspace/MTP controls and [validation toolkit](Feature-Performance-Validation). Normal BeeLlama usage is documented upstream. | [Overview](BeeLlama-Main) - [fork flags and 16 GB setup](BeeLlama-Main-Flags-and-16GB-Setup) |
| [`moe-cache`](https://github.com/GenerelSchwerz/llama.cpp/tree/moe-cache) | **CUDA required.** A CUDA MoE model is larger than VRAM and CPU MoE execution is the bottleneck. | [GPU expert caching](CUDA-MoE-Expert-Cache), [cached prefill](Cached-MoE-Prefill), [grouped target decode](Grouped-MoE-Decode), and [diagnostics](MoE-Cache-Diagnostics). | [Overview](MoE-Cache) - [flags and 16 GB setup](MoE-Cache-Flags-and-16GB-Setup) |
| [`moe-cache-drafting`](https://github.com/GenerelSchwerz/llama.cpp/tree/moe-cache-drafting) | **CUDA required.** You want speculative decoding on top of the grouped CUDA MoE cache. | [Grouped drafting](Grouped-MoE-Drafting), [retained MTP state](Retained-MTP-State), [graph variants](Speculative-MoE-Graph-Variants), and [independent draft-cache sizing](Independent-Draft-MoE-Cache). | [Overview](MoE-Cache-Drafting) - [flags and 16 GB setup](MoE-Cache-Drafting-Flags-and-16GB-Setup) |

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

For the staged stock-versus-fork performance study, see the [benchmark comparison showcase](Benchmark-Comparison-Showcase). It defines the direct/contextual evidence labels, the 15.5 GiB process ceiling, and the per-model report structure.

For tuned headline results, see [Notable runs](Notable-Runs). The first spotlight shows Qwen3.8 Flash Next at about 53.4 tok/s on the owner's 16 GB GPU, including the exact shallow-context server configuration. These showcase results are separate from the realistic starting points and broader evidence in the hardware guides.

## Choose by hardware

Use the [hardware setup guides](Hardware-Setup-Guides) for cross-branch starting points and measured MoE evidence:

- [4 GiB VRAM](4GB-VRAM-Setup)
- [8 GB VRAM](8GB-VRAM-Setup)
- [12 GB VRAM](12GB-VRAM-Setup)
- [16 GB VRAM](16GB-VRAM-Setup)
- [Owner-verified benchmark evidence](Owner-Verified-Benchmark-Evidence), including prompt depth, output length, prefill, decode, and loaded/peak VRAM

The 4, 8, and 12 GB entries are measured memory fits on the owner's 16 GB GPU, not physical-card validations. Community reports are kept in a separate section on each hardware page.

## Browse by feature

Use the [complete fork feature index](Feature-Index) when you know the capability rather than the branch. Each page states where the implementation lives on every branch that carries it and links relevant fork PRs without copying normal upstream documentation.
