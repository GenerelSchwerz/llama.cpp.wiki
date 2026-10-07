# Benchmarks

Start with the most recent comparison. Each report identifies its source revisions, model files, workload, memory placement, output checks, and limits. Rates from different workloads are not directly comparable.

## Current comparisons

| Date | Report | What it measures |
| --- | --- | --- |
| October 7, 2026 | [Generic hybrid vs original Strata](Generic-Hybrid-MoE#comparison-with-original-strata) | Flash Next with an 8K prompt/2,048 outputs; separate cache/head configurations, plus Ornith, Gemma, Nemotron and DeepSeek serving evidence. |
| September 26, 2026 | [Stock llama.cpp vs MoE cache](Short-Prompt-MoE-Comparison-2026-09-26) | Nine model/quant pairs, short prompts, 1,024-token request cap, roughly half-expert cache residency, stock peak VRAM above the fork's in every pair. |
| September 23, 2026 | [FreeToken vs MoE cache Qwen3.6](FreeToken-vs-MoE-Cache-Qwen3.6-2026-09-23) | Short and filled 64k prompts, matched `-ub 1024` control, and MTP-2/MTP-3. |

## Reproduction and supporting evidence

- [Notable Qwen3.8 Flash Next runs](Notable-Runs) link exact prompts, source and model hashes, commands, output checks, and telemetry.
- [Owner-verified evidence](Owner-Verified-Benchmark-Evidence) supports the VRAM setup guides with dated run records. These are workload-specific measurements, not current stock/fork comparison rates.
- [Coverage still needed](Benchmark-Future-Coverage) lists untested model and hardware cases.
