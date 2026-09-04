# `beellama/main` fork flags and 16 GB setup

This page covers only the user-facing controls added by the GenerelSchwerz fork after its BeeLlama `v0.4.3` base. It does not duplicate normal BeeLlama flags.

> [!NOTE]
> **Backend requirement:** These fork-added flags are not CUDA-only, but their placement effects require support from the selected backend and memory layout. KVarN and other normal BeeLlama features have separate backend requirements in the BeeLlama guides below.

For KVarN and other KV formats, precision tails, DFlash, reasoning controls, presets, KLD, build options, and ordinary server usage, use the normal BeeLlama documentation:

- [Current BeeLlama argument reference](https://github.com/Anbeeld/beellama.cpp/blob/main/docs/beellama-args.md)
- [Current BeeLlama feature guide](https://github.com/Anbeeld/beellama.cpp/blob/main/docs/beellama-features.md)
- [Argument reference for this fork's `v0.4.3` base](https://github.com/Anbeeld/beellama.cpp/blob/v0.4.3/docs/beellama-args.md)
- [Feature guide for this fork's `v0.4.3` base](https://github.com/Anbeeld/beellama.cpp/blob/v0.4.3/docs/beellama-features.md)

The current BeeLlama documentation can be newer than this fork. The checked-out binary's `--help` is authoritative.

## Flags added by this fork

| Flag | Default | Meaning |
| --- | --- | --- |
| [Pinned host KV](Pinned-Host-KV): `--kv-cpu-pinned`, `--no-kv-cpu-pinned` | Off | Use pinned host buffers for CPU-resident target KV. This is useful with `--no-kv-offload`, but can add transfer cost. |
| [Recurrent-state placement](Recurrent-State-Placement): `--recurrent-state-offload`, `--no-recurrent-state-offload` | Off | Keep supported recurrent state on the accelerator independently of host-resident attention KV. |
| [Partial target KV residency](Partial-Target-KV-Residency): `--kv-gpu-layers N` | `0` | With host target KV, keep the first `N` independently owned attention-KV layers on the accelerator. `N` must be nonnegative. |
| [Independent draft KV residency](Independent-Draft-KV-Residency): `--spec-draft-kv-gpu-layers N`, `--kv-gpu-layers-draft N` | Inherit target | Set GPU-resident KV layers independently for a separate draft context. `N` must be nonnegative. |
| [Phase-aware workspace](Phase-Aware-Workspace): `--phase-aware-workspace`, `--no-phase-aware-workspace` | Off | Resize supported prompt and generation compute workspaces and share compatible sequential target/MTP backing. |
| [Live-context workspace](Live-Context-Workspace): `--live-context-workspace`, `--no-live-context-workspace` | Off | Grow supported attention workspace with the padded live KV extent instead of reserving full-context execution space immediately. |
| [Capped MTP recurrent planes](Capped-MTP-Recurrent-Planes): `--spec-mtp-rs-planes N` | `0` | Cap total MTP target recurrent planes. `0` means draft maximum plus one. An explicit value must be from 2 through draft maximum plus one; smaller caps can replay deep rejections. |
| [Independent draft ubatch](Independent-Draft-Ubatch): `--spec-draft-ubatch-size N`, `--ubatch-size-draft N`, `-ubd N` | Inherit target | Set the physical ubatch for a separate draft context. MTP requires this to be omitted, `0`, or equal to the target ubatch. |

<details>
<summary>Environment-variable aliases</summary>

- `--kv-cpu-pinned`: `LLAMA_ARG_KV_CPU_PINNED`
- `--recurrent-state-offload`: `LLAMA_ARG_RECURRENT_STATE_OFFLOAD`
- `--kv-gpu-layers`: `LLAMA_ARG_KV_GPU_LAYERS`
- `--spec-draft-kv-gpu-layers`: `LLAMA_ARG_SPEC_DRAFT_KV_GPU_LAYERS`
- `--phase-aware-workspace`: `LLAMA_ARG_PHASE_AWARE_WORKSPACE`
- `--live-context-workspace`: `LLAMA_ARG_LIVE_CONTEXT_WORKSPACE`
- `--spec-mtp-rs-planes`: `LLAMA_ARG_SPEC_MTP_RS_PLANES`
- `--spec-draft-ubatch-size`: `LLAMA_ARG_SPEC_DRAFT_UBATCH`

</details>

[Canonical host-KV quantization](Canonical-Host-KV-Quantization) and [sparse recurrent snapshots](Sparse-Recurrent-Snapshots) are automatic supporting features. Developer-only additions are documented at [Feature/performance validation](Feature-Performance-Validation), [CUDA VMM telemetry](CUDA-VMM-Allocation-Telemetry), and [Perplexity full-batch capacity](Perplexity-Full-Batch-Capacity).

## How these fit normal BeeLlama usage

Choose the base model, KV format, precision tail, DFlash, reasoning, and server configuration from the normal BeeLlama guides. Then add only the fork controls needed for the memory constraint. Do not assume a fork control makes every workload faster.

## Recommended 16 GB add-ons

These are additions to a working normal BeeLlama command, not complete server commands.

### Reduce conservative workspace reservation

Start with:

```text
--phase-aware-workspace
--live-context-workspace
```

Enable them one at a time when diagnosing a model or backend. Their benefit grows when reserved context is much larger than the live sequence or when prompt and generation workspace peaks differ.

### Move target KV to host memory

If model weights and the chosen normal BeeLlama KV format still exceed 16 GB VRAM, add:

```text
--no-kv-offload
--kv-cpu-pinned
--kv-gpu-layers 0
--recurrent-state-offload
```

This prioritizes VRAM savings. If device headroom remains, try `--kv-gpu-layers 4`, then `8`, and measure again. More GPU-resident KV can reduce transfer work but consumes additional VRAM.

### Separate draft model

For a separate draft context, begin with:

```text
--spec-draft-ubatch-size 128
--spec-draft-kv-gpu-layers 0
--phase-aware-workspace
```

Increase the draft KV GPU-layer count only when memory permits. Select and configure the actual drafting method using the normal BeeLlama argument reference.

### MTP

Start with phase-aware workspace and the normal target ubatch:

```text
--phase-aware-workspace
```

Only cap rollback storage if MTP recurrent state is a material part of the VRAM budget. For example:

```text
--spec-mtp-rs-planes 3
```

A smaller cap can cause replay after deeper rejection. For MTP, omit `--spec-draft-ubatch-size` or set it exactly equal to the target ubatch.

## Validation order

1. Establish correct output and performance with a normal BeeLlama configuration.
2. Enable one fork workspace control and repeat the same prompt and generation.
3. Add host KV only if VRAM still does not fit, then raise `--kv-gpu-layers` in small steps.
4. Configure a separate draft context or MTP only after the target-only run is understood.
5. Check output, peak VRAM, prompt speed, and generation speed at the intended context depth.

[Branch overview](BeeLlama-Main) - [4/8/12/16 GB hardware guides](Hardware-Setup-Guides) - [Feature index](Feature-Index) - [Home](Home)
