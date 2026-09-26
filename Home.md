# GenerelSchwerz llama.cpp fork

<p align="center">
  <a href="https://discord.gg/ZWD8TbHXxs"><img src="images/OptLlama-Community.png" alt="OptLlama - Local LLMs. Higher potential." width="560"></a>
</p>

<h2 align="center"><a href="https://discord.gg/ZWD8TbHXxs">Join the OptLlama Discord</a></h2>

This fork adds memory controls, CUDA MoE acceleration, speculative decoding work, and reproducible benchmark evidence to llama.cpp.

**Latest benchmark:** [September 26 stock vs MoE-cache comparison](Short-Prompt-MoE-Comparison-2026-09-26) tests nine model/quant pairs with current fork flags, a short prompt, and stock peak VRAM above the fork's in every reported pair. See the [benchmark archive](Benchmark-Comparison-Showcase) for earlier and longer-context work.

## Start here

| Goal | Guide |
| --- | --- |
| Compare stock and fork builds | [Latest benchmark: September 26](Short-Prompt-MoE-Comparison-2026-09-26) |
| Choose a branch | [Branch table](#choose-a-branch) |
| Build the CUDA MoE cache | [`moe-cache`](MoE-Cache) |
| Configure every MoE flag | [MoE flags and setup](MoE-Cache-Flags-and-16GB-Setup) |
| Run on native Windows | [Windows WDDM setup](Windows-WDDM-Partial-Pinning) |
| Build with Docker Compose | [Docker Compose for large MoE models](Docker-Compose-for-Large-MoE-Models) |
| Choose a VRAM target | [4, 8, 12, and 16 GB guides](Hardware-Setup-Guides) |
| Reproduce this fork's performance | [Notable runs](Notable-Runs) |
| Compare FreeToken and the MoE cache | [Qwen3.6 direct comparison](FreeToken-vs-MoE-Cache-Qwen3.6-2026-09-23) |
| Find one fork feature | [Feature index](Feature-Index) |

> [!IMPORTANT]
> **CUDA REQUIRED FOR MOE CACHING:** Use an NVIDIA GPU and build with `-DGGML_CUDA=ON`. Other branches and ordinary llama.cpp placement can use their supported non-CUDA backends.

> [!IMPORTANT]
> **WINDOWS USERS:** Read [Windows WDDM setup](Windows-WDDM-Partial-Pinning) before enabling the MoE cache. Use matched fork DLLs and set a host-pinning budget that Windows actually grants.

## Choose a branch

| Branch | Choose it for | Main additions | Docs |
| --- | --- | --- | --- |
| [`llama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/llama/main) | Conservative upstream tracking | Pinned host KV, partial target/draft KV residency, phase-aware workspace, bounded MTP state | [Overview](Llama-Main) - [flags](Llama-Main-Flags-and-16GB-Setup) |
| [`llama/dev`](https://github.com/GenerelSchwerz/llama.cpp/tree/llama/dev) | Newer memory work | Everything above, plus compact causal masks and live-context workspace | [Overview](Llama-Dev) - [flags](Llama-Dev-Flags-and-16GB-Setup) |
| [`beellama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/beellama/main) | BeeLlama plus fork memory controls | BeeLlama features, fork KV/workspace controls, MTP validation | [Overview](BeeLlama-Main) - [flags](BeeLlama-Main-Flags-and-16GB-Setup) |
| [`moe-cache`](https://github.com/GenerelSchwerz/llama.cpp/tree/moe-cache) | CUDA MoE development | GPU expert cache, grouped decode, drafting, MTP, overlap, prefetch, partial host pinning | [Overview](MoE-Cache) - [flags](MoE-Cache-Flags-and-16GB-Setup) |

```text
ggml-org/llama.cpp
    |
    +-- llama/main
            |
            +-- llama/dev
                    |
                    +-- moe-cache

BeeLlama
    |
    +-- beellama/main
```

Do not mix commits, state files, executables, or shared libraries between the BeeLlama and llama.cpp lineages.

## Tune safely

1. Run the exact binary's `--help` after each update.
2. Start with `--load-mode none` when the cold expert source fits system RAM.
3. Use [bounded host pinning](MoE-Host-Sources-and-Partial-Pinning) when the platform cannot pin the complete source.
4. Budget model weights, KV, workspace, recurrent state, draft models, and expert-cache pools separately.
5. Confirm coherent output before measuring speed.
6. Record prompt depth, generated tokens, parallelism, prefill, decode, loaded VRAM, and peak VRAM.

The [upstream llama.cpp documentation](https://github.com/ggml-org/llama.cpp) remains the authority for standard llama.cpp options. This wiki covers fork additions and measured configurations.

[Feature index](Feature-Index) - [Hardware guides](Hardware-Setup-Guides) - [Evidence](Owner-Verified-Benchmark-Evidence) - [Discord](https://discord.gg/ZWD8TbHXxs)
