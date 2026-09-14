# `moe-cache-drafting` retirement notice

The former `moe-cache-drafting` development branch has been merged into [`moe-cache`](MoE-Cache). Do not use the retired branch for new builds.

Use:

```sh
git clone --branch moe-cache https://github.com/GenerelSchwerz/llama.cpp.git
```

The canonical branch now carries target caching, grouped speculative verification, separate-model drafting, integrated MTP, retained MTP state, graph variants, and the Qwen4Exp-specific overlap and prefetch work. Experimental features remain opt-in; merging the code lines did not make every configuration release-qualified.

Existing links to immutable `moe-cache-drafting` commits remain valid as development history and benchmark provenance. For current behavior, use `moe-cache` at `741cb4854` or newer.

[MoE Cache overview](MoE-Cache) - [MoE Cache flags and setup](MoE-Cache-Flags-and-16GB-Setup) - [Grouped MoE drafting](Grouped-MoE-Drafting) - [Feature index](Feature-Index)
