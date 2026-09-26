# Short-prompt MoE comparison, September 26, 2026

This is a new single-request comparison of [stock llama.cpp](https://github.com/ggml-org/llama.cpp) and the [MoE-cache fork](https://github.com/GenerelSchwerz/llama.cpp) on one RTX 5070 Ti (16 GB). It updates the flags and request policy from the [older benchmark suite](Benchmark-Comparison-Showcase); it does not replace that suite's long-context measurements. The fork targets roughly half of each model's experts as GPU cache slots. Stock was placed so its **measured peak GPU memory is higher** than the fork's for every reported pair.

These are **one-run observations**, not repeat medians or quality-matched speed claims. Both sides used the same GGUF, short prompt within each pair, sampling settings, F16 K/V cache, one slot, and 1,024-token request cap. Cache placement changes the numerical path, so generated tokens can differ. Output review checked for substantive, relevant text, including reasoning; it did not establish task correctness. A length stop can cut off an otherwise coherent answer. DeepSeek stopped naturally before the cap.

## Measured results

Decode rates are server-reported generated tokens per second. Peak VRAM is the highest sampled GPU memory usage during the server lifecycle, in MiB; the idle baseline was approximately 18 MiB. `Slots` is the fork's `--moe-expert-cache-size`, not a layer count. `Stock CPU` is stock's `--n-cpu-moe`. All stock peaks exceed their fork partners.

| Model | Experts / fork slots | Stock CPU | Stock peak | Fork peak | Stock decode | Fork decode | Generated tokens, stock / fork | Output note |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| [Qwen3.6 35B Q4_K_M](Benchmark-Qwen3.6-Q4_K_M) | 256 / 128 | 19 | 11,751 | 11,443 | 64.08 | 146.77 | 1,024 / 1,024 | Visible, relevant text; both length-capped |
| [Qwen3.6 28B REAP Q4_K_M](Benchmark-Qwen3.6-Q4_K_M) | 205 / 102 | 19 | 9,923 | 9,687 | 64.68 | 152.95 | 1,024 / 1,024 | Visible, relevant text; both length-capped |
| [Gemma 4 Q4_0](Benchmark-Gemma4-Q4_0) | 128 / 64 | 14 | 9,303 | 9,081 | 56.09 | 151.24 | 1,024 / 1,024 | Visible, relevant text; both length-capped |
| [Ornith I-Compact](Benchmark-Ornith-1.5-35B-A3B-APEX-I-Compact) | 256 / 128 | 19 | 9,475 | 9,285 | 70.53 | 162.95 | 1,024 / 1,024 | Visible, relevant text; both length-capped |
| [GPT-OSS 20B MXFP4](Benchmark-GPT-OSS-20B-MXFP4) | 32 / 14 | 13 | 6,401 | 6,367 | 41.82 | 111.83 | 1,024 / 1,024 | Relevant reasoning and visible text; different channel proportions |
| [DeepSeek Coder V2 Lite Q4_K_M](Benchmark-DeepSeek-Coder-V2-Lite-Q4_K_M) | 64 / 32 | 13 | 7,319 | 7,059 | 34.28 | 36.68 | 897 / 866 | Natural EOS; output lengths differ |
| [Nemotron 3.5 Lightning Q4_K_M](Benchmark-Nemotron-3.5-Lightning-30B-A3B-Q4_K_M) | 128 / 64 | 26 | 14,147 | 13,469 | 55.74 | 108.60 | 1,024 / 1,024 | Visible, relevant text; both length-capped; VRAM gap 5.03%; fork cleanup error after response |
| [LFM2.5 Q5_K_M](Benchmark-LFM2.5-8B-A1B-Q5_K_M) | 32 / 16 | 12 | 3,935 | 3,797 | 88.48 | 226.37 | 1,024 / 1,024 | Substantive reasoning, no final answer before cap; fork cleanup error after response |
| [LFM2.5 Q3_K_M](Benchmark-LFM2.5-8B-A1B-Q5_K_M) | 32 / 16 | 12 | 2,847 | 2,799 | 120.52 | 276.68 | 1,024 / 1,024 | Substantive reasoning, no final answer before cap; fork cleanup error after response |

The stock/fork VRAM gaps are 0.5–3.7% except Nemotron's 5.03%. The [older suite's](Benchmark-Comparison-Showcase#how-to-read-the-results) close threshold is 5%, so Nemotron is a **near match**. DeepSeek's different completion lengths and GPT-OSS's different reasoning/content split make their rates observational. The same caution applies to all rows: this gate checks obvious degeneration, not equal answer quality. Short-prompt prefill is too small to support a useful prefill claim.

## Exact setup

| Item | Value |
| --- | --- |
| Stock source | [`ggml-org/llama.cpp` `84e76d8a23162eca70490da131945ebec1f09bf4`](https://github.com/ggml-org/llama.cpp/commit/84e76d8a23162eca70490da131945ebec1f09bf4) |
| Fork source | [`GenerelSchwerz/llama.cpp` `3e35048`](https://github.com/GenerelSchwerz/llama.cpp/commit/3e35048) (includes the Gemma placement-provenance fix) |
| GPU | RTX 5070 Ti, 16 GB; one benchmark server at a time |
| Common server geometry | `-c 4096 -b 2048 -ub 512 -np 1 -n 1024 --load-mode none --no-warmup -fa on -t 12 -ctk f16 -ctv f16 -kvo --fit off --jinja --reasoning off -ngl all --cache-ram 0 --spec-type none --log-colors off` |
| Lazy mode | `--lazy-mode on`, except Gemma `--lazy-mode off`; neither choice activates PLE prefetch for these non-PLE models |
| Fork additions | `--moe-expert-cache-size SLOTS --moe-early-router --ple-prefetch --backend-sampling --decode-overlap --decode-boundary-overlap --phase-aware-workspace --experimental-logs` |
| Stock placement | `--n-cpu-moe STOCK_CPU` from the table; no fork-only flags |
| Fork inherited placement | `--n-cpu-moe 20` for Qwen 35B, Gemma and DeepSeek; `12` for Qwen 28B; `30` for Ornith; `24` for Nemotron; absent for GPT-OSS and LFM. The positive expert cache takes precedence over this setting for expert tensors. |
| Request | Streaming `/v1/chat/completions`, temperature `0`, top-p `1`, min-p `0`, seed `12345`, `cache_prompt=false`, `max_tokens=1024`, `ignore_eos=false`; one request per server |

The main prompt asked for a payments API blue-canary rollout with hazards, rollback criteria, scripts, a ten-percent traffic hold, and a signed decision. Its SHA-256 is `64759658f9c904e1fff03588f8a65b586f9f098c3b2e7d956adb1f56fe10cfeb`. Both LFM quants used the shorter prompt “Write a Python implementation of an in-memory least-recently-used (LRU) cache without using collections.OrderedDict or functools.lru_cache.” Its SHA-256 is `3074e9cbbc60e36492ebcf1ee84f019baef69f6f430f763e2f0c3ca6550156ac`. Stock and fork used identical prompt bytes within each pair. The LFM prompt change is why LFM rates should not be compared directly with the other models' rates.

To reproduce a row, select its linked GGUF, use the common server geometry with the row's stock or fork placement and the corresponding additions above, then issue the stated chat request. The [older model pages](Benchmark-Comparison-Showcase#model-reports) provide GGUF download URLs and SHA-256 values; all nine local GGUF hashes were checked again before publication and match those pages. The retained local captures include the full commands, request JSON, streamed response, summary, server log, GPU samples, and teardown status. Every reported request completed with `status=ok`, and the runner cleared its owned process, port, and GPU use. Nemotron and both LFM fork servers then reported `CUDA error: invalid resource handle` during stream destruction; their responses and timings had already been captured. Those three rows retain their generation evidence and their **teardown-unclean** status.

### Teardown follow-up audit

An isolated, **uncommitted** worktree at the exact benchmark source `3e350485` identified a double-owned CUDA stream: early-router `workspace.stream` was also placed in a helper context's `streams[device][0]`, so both destructors tried to destroy it. The patch marks that stream as borrowed, skips its destruction by the helper, and clears helper contexts before the owning workspace outside the parent CUDA lock. The CUDA server build passed. This is a local fix under test, not a change to the published benchmark source or to the rows above.

A separate LFM Q3 smoke using the same early-router, cache, and overlap flags is retained locally at `moe-cache-tests/results/router-stream-teardown-fix-20260926/full1024/`. It generated 1,024 tokens; the server log records grouped `completed=22506`, `fallback=0`, and early-router pairs. The operator reported a clean SIGINT exit status 0, and the retained server log has no CUDA error. The response has substantive `reasoning_content` but empty final `content` and stopped at the token limit. **This smoke supports the teardown fix only; it is not a replacement output-quality or throughput measurement.** The original Nemotron and LFM captures remain teardown-unclean and their published rates have not been remeasured with this patch. The source fix has not been committed or pushed.

## Feature evidence and limits

- Each reported fork log says decode overlap was **enabled with backend sampling**. Its cache log also records nonzero grouped decode. The CLI flags alone would not prove either path: an earlier finite reasoning-budget trial made overlap ineligible, so those trial rates are excluded here.
- Qwen 35B/28B, Gemma, Ornith, and GPT-OSS logged active early-router setup. LFM and Nemotron logged an advisory early-router fallback due to unaccounted graph-derived scratch. DeepSeek did not log early-router activation. Their flags were accepted, but those rows must not be cited as early-router gains.
- `--ple-prefetch` was requested, but these nine GGUFs do not exercise Flash Next PLE. No PLE speed effect is claimed. `--decode-boundary-overlap` and `--phase-aware-workspace` were requested; this capture set has no separate per-feature timing isolation.
- This series used no speculative decoding, `--ignore-eos`, long-context load, concurrency-four work, or Nsight profiling. A speed difference here is the combined effect of placement and enabled fork paths. It does not isolate any one flag.

### Optional Qwen3.8 Flash Next GSQ-RCO

The local IQ3_XXS GGUF declares 512 experts. Half would be `--moe-expert-cache-size 256`. Its 144 expert tensors contain about 39.97 GiB of quantized expert data, so a half-size cache would need about **19.98 GiB for expert payload alone**, exceeding this GPU's 15.9 GiB before KV, workspace, and other weights. That optional model was not run at the requested half-expert residency. A smaller cache would test a materially different target and needs a separately labeled experiment.
