# `llama/main` flags and 16 GB setup

This page lists the user-facing CLI additions carried by audited `llama/main` commit `5903044bc` relative to the upstream commit merged into this fork. Ordinary llama.cpp options are documented by [upstream](https://github.com/ggml-org/llama.cpp). Follow a feature name for its complete behavior, implementation links, backend scope, and PR history.

> [!NOTE]
> **Backend requirement:** These flags are not CUDA-only. Accelerator placement and pinned-host effects depend on the selected backend and memory layout. Do not assume a GPU-specific placement option is supported merely because the flag parses.

## Fork-added flags

| Flag | Default | Meaning and constraints |
| --- | --- | --- |
| [Pinned host KV](Pinned-Host-KV): `--kv-cpu-pinned`, `--no-kv-cpu-pinned` | Off | Use pinned host buffers for CPU-resident KV when available. Combine with `--no-kv-offload`; supported attention work can still execute on the accelerator while reading host KV. |
| [Recurrent-state placement](Recurrent-State-Placement): `--recurrent-state-offload`, `--no-recurrent-state-offload` | Off | Place fixed recurrent R/S state independently from attention KV. Under `--no-kv-offload`, enabling this keeps supported recurrent state on the accelerator. |
| [Partial target KV residency](Partial-Target-KV-Residency): `--kv-gpu-layers N` | `0` | With `--no-kv-offload`, keep the first `N` independently owned attention-KV layers on the GPU. `N` must be non-negative. Unsupported specialized caches ignore the option. |
| [Independent draft KV residency](Independent-Draft-KV-Residency): `--spec-draft-kv-gpu-layers N`, `--kv-gpu-layers-draft N` | Inherit target | Override KV residency for a separately owned draft context. Shared KV follows its actual owner. `N` must be non-negative. |
| [Phase-aware workspace](Phase-Aware-Workspace): `--phase-aware-workspace`, `--no-phase-aware-workspace` | Off | Resize supported compute workspaces between prompt and generation phases. A later prompt regrows the prompt reservation. |
| [Capped MTP recurrent planes](Capped-MTP-Recurrent-Planes): `--spec-mtp-rs-planes N` | `0` | Set total target recurrent-state planes for `draft-mtp`, including current state. `0` allocates `--spec-draft-n-max + 1`; an explicit cap must be in `2..draft-max + 1`. A deep rejection can trigger deterministic replay. |
| [Independent draft ubatch](Independent-Draft-Ubatch): `--spec-draft-ubatch-size N`, `--ubatch-size-draft N`, `-ubd N` | `0` | Set the physical ubatch for a separate draft context. `0` inherits the target. MTP requires `0` or the exact effective target ubatch; a negative value is rejected. |

<details>
<summary>Environment-variable aliases</summary>

- `--kv-cpu-pinned`: `LLAMA_ARG_KV_CPU_PINNED`
- `--recurrent-state-offload`: `LLAMA_ARG_RECURRENT_STATE_OFFLOAD`
- `--kv-gpu-layers`: `LLAMA_ARG_KV_GPU_LAYERS`
- `--spec-draft-kv-gpu-layers`: `LLAMA_ARG_SPEC_DRAFT_KV_GPU_LAYERS`
- `--phase-aware-workspace`: `LLAMA_ARG_PHASE_AWARE_WORKSPACE`
- `--spec-mtp-rs-planes`: `LLAMA_ARG_SPEC_MTP_RS_PLANES`
- `--spec-draft-ubatch-size`: `LLAMA_ARG_SPEC_DRAFT_UBATCH`

</details>

Source: [`common/arg.cpp` on `llama/main`](https://github.com/GenerelSchwerz/llama.cpp/blob/llama/main/common/arg.cpp) and the [MTP replay contract](https://github.com/GenerelSchwerz/llama.cpp/blob/llama/main/docs/speculative.md#capped-mtp-recurrent-planes).

[Canonical host-KV quantization](Canonical-Host-KV-Quantization) and [sparse recurrent snapshots](Sparse-Recurrent-Snapshots) are automatic supporting features without separate CLI switches.

## Important inherited controls

These upstream controls are not introduced by this fork, but they determine what the new options do:

- `--kv-offload` / `--no-kv-offload` selects device or host persistent KV storage.
- `--op-offload` / `--no-op-offload` independently controls whether supported operations over host tensors may execute on the accelerator.
- `-ctk` / `-ctv` selects target KV representation.
- `-ngl`, `-c`, `-b`, `-ub`, `-np`, and `-fa` control model placement and workload geometry.
- `--spec-type`, `--spec-draft-model`, and `--spec-draft-n-max` select and size speculative decoding.

Pinned host storage is not CPU attention. Do not add `--no-op-offload` unless CPU execution is intentional.

## Recommended 16 GB setups

All commands are starting points for one 16 GB NVIDIA GPU and 12 CPU threads. Replace the model path and lower context or GPU layers if the model does not fit.

### General high-throughput server

Use this first when model weights and a Q8 KV cache fit:

```sh
./build/bin/llama-server \
  --model /path/to/model.gguf \
  --host 127.0.0.1 --port 8080 \
  -ngl auto -fit on \
  -c 65536 -b 8192 -ub 512 -np 1 -t 12 \
  -fa on -ctk q8_0 -ctv q8_0 -kvo \
  --phase-aware-workspace \
  --jinja
```

`--phase-aware-workspace` is optional. Remove it for a direct comparison with ordinary full workspace reservation.

### Move attention KV to system RAM

Use this when KV, rather than model weights, prevents the desired context from fitting:

```sh
./build/bin/llama-server \
  --model /path/to/model.gguf \
  --host 127.0.0.1 --port 8080 \
  -ngl auto -fit on \
  -c 65536 -b 4096 -ub 512 -np 1 -t 12 \
  -fa on -ctk q8_0 -ctv q8_0 \
  --no-kv-offload --kv-cpu-pinned \
  --kv-gpu-layers 0 \
  --recurrent-state-offload \
  --phase-aware-workspace \
  --jinja
```

For a pure attention model, `--recurrent-state-offload` has nothing to retain. If VRAM remains available, try `--kv-gpu-layers 4`, then `8`, and measure decode again. More resident layers use more VRAM and usually reduce host traffic.

### MTP memory control

First test MTP with the default full recurrent allocation:

```sh
./build/bin/llama-server \
  --model /path/to/mtp-capable-model.gguf \
  --spec-type draft-mtp \
  --spec-draft-n-max 4 \
  --phase-aware-workspace \
  -ngl auto -fit on \
  -c 65536 -b 4096 -ub 512 -np 1 -t 12 \
  -fa on -ctk q8_0 -ctv q8_0 --jinja
```

If recurrent rollback storage is the limiting allocation, add `--spec-mtp-rs-planes 3`. This is a memory/speed trade: rejected suffixes deeper than the direct retained horizon require replay. Leave `--spec-draft-ubatch-size` unset for MTP unless it exactly equals the target ubatch.

### Separate draft model

For a separate draft model, independent placement can keep target KV on the GPU while moving draft KV to host memory:

```text
--spec-draft-model /path/to/draft.gguf
--spec-draft-ubatch-size 128
--spec-draft-kv-gpu-layers 0
```

This may save VRAM but can make the draft too slow to be profitable. Measure accepted tokens per target evaluation and end-to-end output throughput.

## Tuning order

1. Confirm coherent output with all fork-added flags disabled.
2. Select KV precision and context.
3. Enable `--phase-aware-workspace` and compare peak VRAM and later-turn behavior.
4. If still over budget, move KV to pinned host memory.
5. Raise `--kv-gpu-layers` only while measured VRAM headroom remains.
6. Add speculative decoding last, then compare end-to-end throughput rather than raw draft acceptance.

[Branch overview](Llama-Main) - [4/8/12/16 GB hardware guides](Hardware-Setup-Guides) - [Feature index](Feature-Index) - [Home](Home)
