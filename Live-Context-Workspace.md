# Live-context workspace

Live-context sizing reserves supported attention compute buffers from the padded live physical KV extent instead of the complete configured context at startup. It is useful when `-c` is much larger than the sequence currently in use.

## Control and growth

Enable `--live-context-workspace`; the default is off. The reservation starts small and grows geometrically with live KV, up to configured capacity. Unsupported contexts keep full-context sizing and log why.

This changes transient workspace only. Model weights and persistent KV remain unchanged. It composes with [phase-aware workspace](Phase-Aware-Workspace) and the automatic [compact causal mask](Compact-Causal-Masks), but none of those controls substitutes for the others.

> [!NOTE]
> **Backend scope:** Logical sizing is backend-generic. Physical tail release depends on allocator behavior. CUDA VMM can expose the clearest driver-level reduction; another backend may keep a reusable pool even after the logical plan shrinks.

## Branch implementations

| Branch | Implementation |
| --- | --- |
| `beellama/main` | [`src/llama-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/src/llama-context.cpp), [`src/llama-memory.h`](https://github.com/GenerelSchwerz/llama.cpp/blob/beellama/main/src/llama-memory.h) |
| `llama/dev` | [`src/llama-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/llama/dev/src/llama-context.cpp), [`src/llama-memory.h`](https://github.com/GenerelSchwerz/llama.cpp/blob/llama/dev/src/llama-memory.h) |
| `moe-cache` | [`src/llama-context.cpp`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/src/llama-context.cpp), [`src/llama-memory.h`](https://github.com/GenerelSchwerz/llama.cpp/blob/moe-cache/src/llama-memory.h) |

Use `llama/dev` when you need this experimental control; `llama/main` does not include it.

Design history: [PR 8 for the BeeLlama line](https://github.com/GenerelSchwerz/llama.cpp/pull/8) and [PR 40 for `llama/dev`](https://github.com/GenerelSchwerz/llama.cpp/pull/40).

[Feature index](Feature-Index) - [llama/dev setup](Llama-Dev-Flags-and-16GB-Setup)
