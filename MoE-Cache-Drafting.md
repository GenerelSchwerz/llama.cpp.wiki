# `moe-cache-drafting`

[`moe-cache-drafting`](https://github.com/GenerelSchwerz/llama.cpp/tree/moe-cache-drafting) extends [`moe-cache`](MoE-Cache) so speculative decoding can use the grouped CUDA MoE cache path instead of dropping draft, MTP, and target-verification work onto the established cached path.

> [!IMPORTANT]
> **CUDA REQUIRED:** The grouped MoE drafting, MTP, and target-verification cache paths require an NVIDIA GPU and a build made with `-DGGML_CUDA=ON`. Do not use this branch for MoE-cache acceleration on a non-CUDA backend. Ordinary speculative decoding remains available through `llama/dev` without these cache paths.

Audited wiki baseline: `a9ab8bdff` on 2026-09-04. It includes the ungated grouped-layout compatibility fix published on `moe-cache` as commit `71bc85d0e`.

> [!IMPORTANT]
> **NON-MMAP LOADING REQUIRED FOR MOE-CACHE DRAFTING:** Speculative decoding with an enabled expert cache only works with a load mode that does not use mmap for the expert source. Set `--load-mode none` explicitly. Do not use `mmap`, `mmap+mlock`, or leave `auto` to select mmap. This applies to MTP, separate-model drafting, and n-gram target verification. Pinned L2 does not make mmap compatible with required grouped execution.

## What it adds

- [Grouped cached execution](Grouped-MoE-Drafting) for certified draft, MTP, and target-verification graphs.
- A host-staged grouped strategy for speculative batches wider than direct slot capacity.
- Separate target, [draft](Draft-Context-Namespace), and MTP namespaces.
- [Multiple retained speculative CUDA graph variants](Speculative-MoE-Graph-Variants).
- [Atomic target-verification spans](Atomic-Speculative-Verification) across microbatch splitting.
- [Per-sequence and zero draft-depth handling](Per-Sequence-Draft-Limits).
- [Retained one-step MTP state](Retained-MTP-State), batched accepted-suffix updates, and release cleanup.
- [Independent expert-cache sizing](Independent-Draft-MoE-Cache) for a separately loaded MoE draft model.

The branch does not add a new drafting algorithm. It adapts the existing [`llama/dev`](Llama-Dev) speculative methods to the MoE cache execution model.

## Drafting-method coverage

| Existing method | What this branch changes |
| --- | --- |
| `draft-mtp` | The MTP context and target verification can use certified grouped MoE execution. Integrated MTP uses the target model's cached expert weights. |
| `draft-simple`, `draft-eagle3`, `draft-dflash`, `draft-dspark` | Target verification can use grouped execution. A separately loaded MoE draft model can have its own expert-cache size. A dense draft model does not need an expert cache. |
| `ngram-simple`, `ngram-map-k`, `ngram-map-k4v`, `ngram-mod`, `ngram-cache` | N-gram lookup remains unchanged; its target verification batches can use grouped MoE execution. There is no separate draft-model cache. |
| `none` | Behavior is the inherited `moe-cache` target path. |

The actual drafting modes, sidecar formats, acceptance settings, and sampling controls come from the branch's [`llama/dev`](Llama-Dev) base. Use the built binary's `--help` and the [server documentation](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/tools/server/README.md) for those inherited options.

## Required grouped behavior

On CUDA, enabling an expert cache for a speculative MoE context requires the grouped path for certified draft, MTP, and verification work. Invalid row structure, incomplete expert coverage, unsupported kernels, stale ownership, or failed grouped resource preparation stops that decode instead of silently changing to another MoE execution tier.

This fail-closed rule makes unsupported models and graph shapes visible. Set the relevant cache size to `0` to use normal model placement for that context. The target and a separately loaded draft model can be configured independently.

## Expected results

Speculative throughput depends primarily on acceptance, draft cost, target-verification shape, route diversity, and cache traffic:

- Depth one can improve throughput when its extra MTP step is cheap and acceptance is high.
- Larger draft depths are not automatically faster. More draft work, wider verification batches, rejections, or extra expert transfers can erase the gain.
- Retained MTP state reduces repeated work after accepted tokens, but it does not improve a low acceptance rate.
- Parallel sequences increase the number of simultaneous routed rows. The host-staged strategy preserves grouped correctness when direct slot capacity is insufficient, but it can transfer more data.
- A small draft model that fits in VRAM is usually best left on the normal full-GPU path while only the target uses the expert cache.

No universal speed ratio is claimed. Compare against the same target, drafter, prompt, output length, sampling, context depth, cache sizes, and parallelism with speculation disabled.

## Compatibility and limits

- CUDA only for the expert-cache paths. Other backends retain their normal execution.
- It inherits the model-layout, quantization, multi-GPU, LoRA, and tensor-override limits documented for [`moe-cache`](MoE-Cache).
- Its cached speculative path requires non-mmap expert loading: use `--load-mode none`. The base cache's mmap fallback is available only with speculation disabled (`--spec-type none`), not for required grouped draft, MTP, or target-verification work.
- Required grouped execution still needs complete expert manifests and supported native CUDA kernels for every cached expert bank in the graph.
- Row- and tensor-split sharding of one cached expert tensor is not implemented. Normal layer-split ownership can use device-local caches.
- Server slot save and restore are not supported while speculative decoding is enabled.
- Cache statistics are aggregate process counters, so parallel requests are not strictly attributed per request.

## Start here

```sh
git clone --branch moe-cache-drafting https://github.com/GenerelSchwerz/llama.cpp.git
cd llama.cpp
cmake -B build -DGGML_CUDA=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 20
./build/bin/llama-server --help
```

Configure and validate the target-only cache first using [MoE Cache flags and 16 GB setup](MoE-Cache-Flags-and-16GB-Setup), then add speculation using [MoE Cache Drafting flags and 16 GB setup](MoE-Cache-Drafting-Flags-and-16GB-Setup). The [feature index](Feature-Index#grouped-moe-drafting) links each implementation separately.

[4/8/12/16 GB hardware guides](Hardware-Setup-Guides) - [Owner-verified benchmarks](Owner-Verified-Benchmark-Evidence) - [Feature index](Feature-Index) - [Back to Home](Home)
