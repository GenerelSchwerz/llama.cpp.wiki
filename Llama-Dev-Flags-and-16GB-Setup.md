# `llama/dev` flags and 16 GB setup

`llama/dev` inherits every [`llama/main` flag](Llama-Main-Flags-and-16GB-Setup) and adds one public flag at commit `4d60222d6`.

> [!NOTE]
> **BACKEND SUPPORT VARIES:** `--live-context-workspace` is not CUDA-only. Compact masks currently have CPU and CUDA consumers; other backends keep dense masks.

## Added flag

| Flag | Default | Meaning and constraints |
| --- | --- | --- |
| [Live-context workspace](Live-Context-Workspace): `--live-context-workspace`, `--no-live-context-workspace` | Off | Size supported attention compute workspace from the padded live physical KV extent instead of reserving the complete configured context immediately. The reservation grows as the live context grows. Unsupported contexts retain full-context sizing. |

<details>
<summary>Environment-variable alias</summary>

`LLAMA_ARG_LIVE_CONTEXT_WORKSPACE`

</details>

## Automatic compact masks

[Compact causal masks](Compact-Causal-Masks) have no flag. With Flash Attention enabled, the runtime selects them only when an ordered single-stream causal prefix is sufficient and every participating backend supports the representation. It otherwise uses the normal dense mask.

Disabling `--live-context-workspace` does not disable compact masks. The two features reduce different parts of attention overhead.

## Recommended 16 GB setup

For a model whose weights and chosen KV type fit, start with both workspace controls:

This general example omits fixed CPU thread and affinity controls. Tune those for your CPU. Retune context, batch, ubatch, parallelism, GPU placement, and KV types for the model and available memory.

```sh
./build/bin/llama-server \
  --model /path/to/model.gguf \
  --host 127.0.0.1 --port 8080 \
  -ngl auto -fit on \
  -c 65536 -b 8192 -ub 512 -np 1 \
  -fa on -ctk q8_0 -ctv q8_0 -kvo \
  --phase-aware-workspace \
  --live-context-workspace \
  --jinja
```

Leave 1 to 2 GiB of real VRAM headroom. Live-context sizing lowers early reservation, but the workspace can grow as the sequence approaches the configured limit.

### Isolate the new behavior

For a direct comparison against `llama/main`, keep the command unchanged and toggle only:

```text
--live-context-workspace
```

Compact masks may still engage in both runs because they are automatic on `llama/dev`. Compare `llama/dev` with and without the flag to isolate live workspace; compare the two branch builds to measure the full development delta.

### When KV itself does not fit

Live-context workspace does not reduce persistent KV. Add the inherited host/partial KV controls only when needed:

```text
--no-kv-offload
--kv-cpu-pinned
--kv-gpu-layers 0
--recurrent-state-offload
--phase-aware-workspace
--live-context-workspace
```

If VRAM remains available, raise `--kv-gpu-layers` in small steps. See the [llama/main setup](Llama-Main-Flags-and-16GB-Setup#move-attention-kv-to-system-ram) for the placement tradeoff.

## Confirm the selected behavior

At normal log verbosity, a live-context reservation reports the reserved token shape and KV extent while the context grows. An unsupported context warns that live-context sizing is unavailable and uses full-context reserve.

Compact masks are an internal automatic path. Do not infer their use only from lower memory; use profiling or debug-level graph inspection when exact path attribution matters.

## Validation order

1. Run the same model and request with live-context sizing disabled.
2. Enable it and compare coherent output, startup VRAM, prompt peak, and decode speed.
3. Repeat near the intended context depth so workspace growth is included.
4. Test a later prompt turn, which may require workspace regrowth.
5. Repeat at the intended parallelism. A single-stream compact-mask result does not predict a multi-stream workload.

[Branch overview](Llama-Dev) - [Inherited llama/main flags](Llama-Main-Flags-and-16GB-Setup) - [4/8/12/16 GB hardware guides](Hardware-Setup-Guides) - [Feature index](Feature-Index) - [Home](Home)
