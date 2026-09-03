# `llama/main`

[`llama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/llama/main) is the conservative base of this fork family. It regularly absorbs upstream llama.cpp while retaining a small set of reviewed memory and speculative-decoding controls.

> [!NOTE]
> **Backend requirement:** These fork controls are not CUDA-only. Device placement and pinned-host behavior still require support from the selected backend; unsupported memory layouts ignore or reject the relevant option as documented.

Audited wiki baseline: `bb3da59904` on 2026-09-03.

## What it adds

- Pinned host storage for a CPU-resident attention KV cache while supported attention operations continue to run on the accelerator.
- Independent placement of recurrent state for hybrid attention/recurrent models.
- Partial target KV residency, expressed as a number of attention-KV layers kept on the GPU.
- Independent draft-model KV residency.
- Independent physical ubatch sizing for a separate draft context.
- Phase-aware target/MTP compute workspace allocation.
- A configurable MTP recurrent-state plane cap with deterministic GPU replay for deeper rejected suffixes on supported CUDA graphs.
- Canonical accelerator quantization when a standard quantized KV cache is stored on the host.

The complete fork-only CLI surface is on [Llama Main flags and 16 GB setup](Llama-Main-Flags-and-16GB-Setup).

## Why these changes exist

Long contexts and speculative decoding can reserve substantial VRAM outside model weights. Upstream's ordinary all-device or all-host placement is not always the best use of a fixed 16 GB budget. This branch separates storage policy from execution policy and allows target KV, draft KV, recurrent state, and transient workspace to be tuned independently.

The default path remains conservative. The new storage, workspace, and MTP-cap controls are opt-in. A user who supplies none of them gets the normal branch behavior.

## Expected results

This branch is primarily about fitting useful contexts and drafting configurations, not promising a universal throughput multiplier.

- Pinned CPU KV reduces persistent VRAM use but adds host/device traffic. The cost grows with context and can reduce decode speed.
- Keeping more KV layers on the GPU spends VRAM to reduce that traffic.
- Phase-aware workspace can lower generation-phase transient residency, especially with integrated MTP, but prompt processing still needs the configured prompt geometry.
- Capping MTP recurrent planes lowers persistent rollback-state allocation. A rejection beyond the retained horizon causes GPU replay and can reduce throughput.
- Using none of these options is the performance baseline when the complete workload already fits.

Treat memory saved and speed lost or gained as model-specific measurements. Validate at the intended context, parallelism, and draft depth.

## Compatibility and limits

- Pinned CPU KV is most useful with accelerator operation offload still enabled. `--no-op-offload` selects a different CPU execution route.
- Partial KV residency applies to standard and direct hybrid caches. Unsupported specialized caches ignore it rather than silently changing their internal layout.
- A separately owned draft cache can have its own residency count. Shared KV follows the actual owner.
- Capped MTP replay currently requires graph and backend support for sparse recurrent snapshots. Unsupported layouts fail during setup.
- `--phase-aware-workspace` changes allocation lifetime, not model arithmetic, cache precision, or sampling.

## Start here

```sh
git clone --branch llama/main https://github.com/GenerelSchwerz/llama.cpp.git
cd llama.cpp
cmake -B build -DGGML_CUDA=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 20
./build/bin/llama-server --help
```

Then choose a [16 GB configuration](Llama-Main-Flags-and-16GB-Setup#recommended-16-gb-setups).

[Back to Home](Home)
