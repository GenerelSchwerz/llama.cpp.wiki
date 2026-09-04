# Live-context workspace

Live-context sizing reserves supported attention compute buffers from the padded live physical KV extent instead of the complete configured context at startup. It is useful when `-c` is much larger than the sequence currently in use.

## Control and growth

Enable it with `--live-context-workspace`. The reservation begins from a conservative supported extent and grows geometrically as the live cache grows, capped by configured capacity. Later turns can therefore increase VRAM. Unsupported memory layouts, no-allocation/fit contexts, or cases without a trustworthy live extent retain normal full-context reservation and report that the optimization is unavailable.

This changes transient workspace only. Model weights and persistent KV remain unchanged. It composes with [phase-aware workspace](Phase-Aware-Workspace) and the automatic [compact causal mask](Compact-Causal-Masks), but none of those controls substitutes for the others.

> [!NOTE]
> **Backend scope:** Logical sizing is backend-generic. Physical tail release depends on allocator behavior. CUDA VMM can expose the clearest driver-level reduction; another backend may keep a reusable pool even after the logical plan shrinks.

## Branch implementations

| Branch | Implementation |
| --- | --- |
| `beellama/main` | [`src/llama-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/src/llama-context.cpp), [`src/llama-memory.h`](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/src/llama-memory.h) |
| `llama/dev` | [`src/llama-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/llama/dev/src/llama-context.cpp), [`src/llama-memory.h`](https://github.com/GenerelSchwerz/llama.cpp/blob/llama/dev/src/llama-memory.h) |
| `moe-cache` | [`src/llama-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/src/llama-context.cpp), [`src/llama-memory.h`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/src/llama-memory.h) |
| `moe-cache-drafting` | [`src/llama-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/src/llama-context.cpp), [`src/llama-memory.h`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache-drafting/src/llama-memory.h) |

It is intentionally absent from `llama/main`; use `llama/dev` when this experimental control is required.

Design history: [PR 8 for the BeeLlama line](https://github.com/GenerelSchwerz/llama.cpp/pull/8) and [PR 40 for `llama/dev`](https://github.com/GenerelSchwerz/llama.cpp/pull/40).

[Feature index](Feature-Index) - [llama/dev setup](Llama-Dev-Flags-and-16GB-Setup)
