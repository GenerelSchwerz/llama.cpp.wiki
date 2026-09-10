# GenerelSchwerz llama.cpp fork wiki

<p align="center">
  <a href="https://discord.gg/ZWD8TbHXxs"><img src="images/OptLlama-Community.png" alt="OptLlama - Local LLMs. Higher potential." width="560"></a>
</p>

<h2 align="center"><a href="https://discord.gg/ZWD8TbHXxs">Join the OptLlama Discord</a></h2>

<p align="center">Get setup help, share results, and discuss local LLM performance with the community.</p>

GenerelSchwerz llama.cpp extends llama.cpp with practical memory controls, CUDA MoE acceleration, speculative decoding work, and reproducible performance evidence for constrained hardware. Five maintained branches let you choose between conservative upstream tracking, newer memory work, BeeLlama integration, and specialized CUDA MoE paths.

## Start here

| Goal | Best starting point |
| --- | --- |
| Choose the right code line | Compare the [five maintained branches](#choose-a-branch). |
| Fit a model to your GPU | Open the [hardware setup guides](Hardware-Setup-Guides) for 4, 8, 12, and 16 GB configurations. |
| Run a large MoE model with Docker | Use the [Docker Compose large-model guide](Docker-Compose-for-Large-MoE-Models) to build the fork and mount GGUF shards from the host. |
| Tune MoE cache or load flags | Read the [MoE cache flags and setup guide](MoE-Cache-Flags-and-16GB-Setup) first, including the grouped-decode tradeoff between `--load-mode none` and mmap. |
| Check a performance claim | Review the [owner-verified evidence ledger](Owner-Verified-Benchmark-Evidence) with workload, memory, and profiling details. |
| Compare stock and fork behavior | Use the [benchmark comparison showcase](Benchmark-Comparison-Showcase). |
| Reproduce a public-build result | Visit [Notable runs](Notable-Runs): Qwen3.8 Flash Next at 47.00 tok/s, with the exact prompt, launch commands, and hardware. |
| Find a specific capability | Browse the [complete feature index](Feature-Index). |

> [!IMPORTANT]
> **CUDA required for MoE caching:** Choose `moe-cache` or `moe-cache-drafting` only when an NVIDIA GPU and CUDA build will run the expert-cache and grouped-execution paths. For other backends, start with `llama/main`, `llama/dev`, or `beellama/main`, then confirm the backend requirements for each accelerator feature.

## Choose a branch

Choose the least experimental branch that provides the capabilities you need. This keeps updates, debugging, and configuration easier to reason about.

| Branch | Best fit | What it adds | Documentation |
| --- | --- | --- | --- |
| [`llama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/llama/main) | Conservative upstream tracking | [Pinned host KV](Pinned-Host-KV), partial [target](Partial-Target-KV-Residency) and [draft](Independent-Draft-KV-Residency) KV residency, [phase-aware workspace](Phase-Aware-Workspace), and [bounded MTP state](Capped-MTP-Recurrent-Planes) | [Overview](Llama-Main) - [flags and 16 GB setup](Llama-Main-Flags-and-16GB-Setup) |
| [`llama/dev`](https://github.com/GenerelSchwerz/llama.cpp/tree/llama/dev) | Newer attention-memory work before promotion | Everything in `llama/main`, plus [compact causal masks](Compact-Causal-Masks) and [live-context workspace](Live-Context-Workspace) | [Overview](Llama-Dev) - [flags and 16 GB setup](Llama-Dev-Flags-and-16GB-Setup) |
| [`beellama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/beellama/main) | BeeLlama with this fork's memory controls | BeeLlama features plus KV, workspace, MTP, and [validation](Feature-Performance-Validation) controls from this fork | [Overview](BeeLlama-Main) - [fork flags and 16 GB setup](BeeLlama-Main-Flags-and-16GB-Setup) |
| [`moe-cache`](https://github.com/GenerelSchwerz/llama.cpp/tree/moe-cache) | **CUDA required.** MoE models that exceed VRAM while CPU expert execution limits decode | [GPU expert caching](CUDA-MoE-Expert-Cache), [cached prefill](Cached-MoE-Prefill), [grouped target decode](Grouped-MoE-Decode), and [diagnostics](MoE-Cache-Diagnostics) | [Overview](MoE-Cache) - [flags and 16 GB setup](MoE-Cache-Flags-and-16GB-Setup) |
| [`moe-cache-drafting`](https://github.com/GenerelSchwerz/llama.cpp/tree/moe-cache-drafting) | **CUDA required.** Speculative decoding on the grouped CUDA MoE cache | [Grouped drafting](Grouped-MoE-Drafting), [retained MTP state](Retained-MTP-State), [graph variants](Speculative-MoE-Graph-Variants), and [independent draft-cache sizing](Independent-Draft-MoE-Cache) | [Overview](MoE-Cache-Drafting) - [flags and 16 GB setup](MoE-Cache-Drafting-Flags-and-16GB-Setup) |

## Understand the branch lineage

The `llama/main` family builds capability in layers. `beellama/main` follows a separate BeeLlama-derived lineage.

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

Do not move commits, state files, binaries, or feature assumptions between `beellama/main` and the `llama/main` family without checking compatibility first.

## Tune with evidence

- Use `--load-mode none` when tuning the CUDA MoE cache so grouped decode remains available. Choose mmap and its optional pinned L2 only when system RAM cannot hold the complete cold expert source; mmap uses the slower cached decode path, and L2 does not restore grouped execution.
- Check the branch's llama.cpp base before assuming GGUF or backend compatibility. Fork-only cache layouts and experimental CUDA paths may support a narrower matrix.
- Budget model weights, KV cache, compute workspace, recurrent state, draft models, and MoE expert pools separately. A model that fits in system RAM may still exceed VRAM.
- Establish deterministic output before tuning performance. Change one memory or execution control at a time.
- Benchmark the workload you intend to serve. Architecture, quantization, populated context, batch geometry, GPU, host memory, and storage all affect throughput.
- Run the exact binary's `--help` after every update. Each wiki page names its audited branch tip, while development continues beyond that snapshot.

The [upstream llama.cpp documentation](https://github.com/ggml-org/llama.cpp) remains the reference for standard options and supported model architectures. This wiki focuses on the fork's additions, measured behavior, and setup choices.

## Explore results

The wiki separates practical expectations from tuned showcase results:

- [Owner-verified benchmark evidence](Owner-Verified-Benchmark-Evidence) records prompt depth, output length, prefill, decode, loaded and peak VRAM, source revisions, and validation status.
- [Benchmark comparison showcase](Benchmark-Comparison-Showcase) organizes the staged stock-versus-fork study around direct and contextual evidence under a 15.5 GiB process ceiling.
- [Notable runs](Notable-Runs) highlights exceptional configurations without presenting them as universal defaults.

## Choose by hardware

Use the [hardware setup guides](Hardware-Setup-Guides) to turn the measured evidence into a conservative first configuration.

| Available VRAM | Setup guide |
| ---: | --- |
| 4 GiB | [4 GiB VRAM setup](4GB-VRAM-Setup) |
| 8 GB | [8 GB VRAM setup](8GB-VRAM-Setup) |
| 12 GB | [12 GB VRAM setup](12GB-VRAM-Setup) |
| 16 GB | [16 GB VRAM setup](16GB-VRAM-Setup) |

The owner measured the 4, 8, and 12 GB memory envelopes on a 16 GB GPU. Treat them as process-usage targets, not physical-card validations. Each guide keeps community reports separate from owner-verified results.

## Browse by feature

Open the [complete fork feature index](Feature-Index) when you know the capability but not the branch. The index maps each GenerelSchwerz addition to its implementation, backend scope, carrying branches, and available design or review PRs.
