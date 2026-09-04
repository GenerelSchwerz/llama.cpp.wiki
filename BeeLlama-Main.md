# `beellama/main`

[`beellama/main`](https://github.com/GenerelSchwerz/llama.cpp/tree/beellama/main) is the GenerelSchwerz extension of BeeLlama. It is separate from `llama/main` and is not simply `llama/main` with more flags.

> [!NOTE]
> **Backend requirement:** This branch is not CUDA-only. Its fork-added placement and workspace controls use available backend capabilities. BeeLlama features such as KVarN have their own backend support and build requirements; follow the normal BeeLlama documentation for the selected backend.

Audited wiki baseline: `4b86269fdf` on 2026-09-03. This branch is based on BeeLlama `v0.4.3` (`ba27edad2a`) and does not currently include every later change from BeeLlama `main`.

## Normal BeeLlama features

KVarN and other low-bit KV formats, precision tails, DFlash, reasoning controls, model presets, KLD tools, and their ordinary usage come from BeeLlama. Use the normal BeeLlama documentation for those features:

- [BeeLlama feature guide](https://github.com/Anbeeld/beellama.cpp/blob/main/docs/beellama-features.md)
- [BeeLlama argument reference](https://github.com/Anbeeld/beellama.cpp/blob/main/docs/beellama-args.md)
- [BeeLlama repository](https://github.com/Anbeeld/beellama.cpp)

For behavior matching this fork's exact BeeLlama base, use the [`v0.4.3` feature guide](https://github.com/Anbeeld/beellama.cpp/blob/v0.4.3/docs/beellama-features.md) and [`v0.4.3` argument reference](https://github.com/Anbeeld/beellama.cpp/blob/v0.4.3/docs/beellama-args.md). The current BeeLlama guides may describe newer options not yet present here.

## Changes added by this fork

This fork adds memory-placement and workspace controls around the BeeLlama base:

- [Pinned host allocation](Pinned-Host-KV) for CPU-resident target KV.
- Independent partial GPU residency for [target](Partial-Target-KV-Residency) and [separate-draft](Independent-Draft-KV-Residency) KV layers.
- [Independent recurrent-state placement](Recurrent-State-Placement).
- [Phase-aware](Phase-Aware-Workspace) and [live-context](Live-Context-Workspace) workspace sizing.
- An [independent physical ubatch](Independent-Draft-Ubatch) for a separate draft context.
- [Capped MTP recurrent-state planes](Capped-MTP-Recurrent-Planes) and [sparse recurrent snapshots](Sparse-Recurrent-Snapshots).
- [Canonical accelerator quantization](Canonical-Host-KV-Quantization) for supported host-resident standard KV.
- A [feature/performance validation toolkit](Feature-Performance-Validation), [CUDA VMM allocation telemetry](CUDA-VMM-Allocation-Telemetry), and a [perplexity output-capacity fix](Perplexity-Full-Batch-Capacity).

The fork-only CLI surface and 16 GB guidance are documented on [BeeLlama fork flags and 16 GB setup](BeeLlama-Main-Flags-and-16GB-Setup).

## Why these changes exist

Long contexts and speculative decoding add allocations beyond model weights. Host KV can save persistent VRAM, partial KV placement lets a user trade device memory against transfer cost, and phase/live workspace controls reduce conservative transient reservations. The MTP controls bound draft workspace and rollback state when full-depth allocation is too expensive.

These controls complement BeeLlama's cache formats. They do not replace or redefine KVarN, DFlash, reasoning, presets, or other normal BeeLlama behavior.

## Expected effects

- Pinned host KV can reduce persistent VRAM use, but host-device traffic can reduce speed.
- Raising the target or draft KV GPU-layer count spends VRAM to reduce that traffic.
- Phase-aware and live-context workspace can reduce transient VRAM reservation. Savings depend on graph shape and live context depth.
- A smaller separate-draft ubatch can reduce draft workspace at the cost of draft prefill throughput.
- Capping MTP recurrent planes saves rollback state, but deep rejections can require replay.

These are placement and allocation tradeoffs, not universal speed improvements. Measure the chosen BeeLlama configuration before and after adding them.

## Compatibility

- Normal BeeLlama feature and backend limits still apply. Consult the normal BeeLlama guides above.
- Host KV, partial residency, separate draft contexts, and MTP have different allocation paths. Test each enabled combination with the intended model and backend.
- Run the built binary's `--help` before deployment. It is authoritative for the checked-out commit.

## Start here

Use the normal [BeeLlama repository](https://github.com/Anbeeld/beellama.cpp) and [feature guide](https://github.com/Anbeeld/beellama.cpp/blob/main/docs/beellama-features.md) for build requirements and ordinary BeeLlama configuration. To build this fork instead, select its branch:

```sh
git clone --branch beellama/main https://github.com/GenerelSchwerz/llama.cpp.git
cd llama.cpp
cmake -B build -DGGML_CUDA=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 20
./build/bin/llama-server --help
```

Add BeeLlama-specific build switches, such as KVarN support, according to the normal BeeLlama documentation.

[Fork-only flags and 16 GB setup](BeeLlama-Main-Flags-and-16GB-Setup) - [Hardware guides](Hardware-Setup-Guides) - [Feature index](Feature-Index) - [Home](Home)
