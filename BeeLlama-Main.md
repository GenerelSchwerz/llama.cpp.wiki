# `beellama/main`

`beellama/main` adds this fork's memory controls to BeeLlama `v0.4.3` (`ba27edad2a`). It does not descend from `llama/main`. Documented checkpoint: `4b86269fdf`.

> [!NOTE]
> **BACKEND SUPPORT VARIES:** Fork placement controls require a compatible backend. BeeLlama features such as KVarN keep their own build and backend requirements.

## BeeLlama features

Use BeeLlama's [`v0.4.3` feature guide](https://github.com/Anbeeld/beellama.cpp/blob/v0.4.3/docs/beellama-features.md) and [`v0.4.3` argument reference](https://github.com/Anbeeld/beellama.cpp/blob/v0.4.3/docs/beellama-args.md). Newer BeeLlama documentation may list options absent from this pinned base.

## Fork additions

- [Pinned host KV](Pinned-Host-KV)
- Partial [target](Partial-Target-KV-Residency) and [draft](Independent-Draft-KV-Residency) KV residency
- [Independent recurrent-state placement](Recurrent-State-Placement)
- [Phase-aware](Phase-Aware-Workspace) and [live-context](Live-Context-Workspace) workspace sizing
- [Independent draft ubatch](Independent-Draft-Ubatch)
- [Capped MTP recurrent planes](Capped-MTP-Recurrent-Planes) and [sparse snapshots](Sparse-Recurrent-Snapshots)
- [Canonical host-KV quantization](Canonical-Host-KV-Quantization)
- [Validation tools](Feature-Performance-Validation), [CUDA VMM telemetry](CUDA-VMM-Allocation-Telemetry), and [perplexity capacity correction](Perplexity-Full-Batch-Capacity)

These controls trade memory against transfers, workspace growth, or MTP replay. Benchmark the exact BeeLlama model and backend after enabling them.

## Build

```sh
git clone --branch beellama/main https://github.com/GenerelSchwerz/llama.cpp.git
cd llama.cpp
cmake -B build -DGGML_CUDA=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 20
./build/bin/llama-server --help
```

Add KVarN or other BeeLlama build switches from the version-matched BeeLlama guide.

[Fork flags and setup](BeeLlama-Main-Flags-and-16GB-Setup) - [Hardware guides](Hardware-Setup-Guides) - [Feature index](Feature-Index) - [Home](Home)
