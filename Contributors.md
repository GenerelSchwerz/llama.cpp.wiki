# Contributors

This fork is developed and tested by people who contribute code, reviews, benchmarks, documentation, and access to hardware.

## Project lead

### [GenerelSchwerz](https://github.com/GenerelSchwerz)

Main developer and maintainer. Leads the fork's architecture, implementation, integration, releases, documentation, and performance validation.

## Major contributors

### [PiggiDragon](https://github.com/Piggidragon)

Major code and testing contributor. Merged contributions include:

- Qwen3.8 MTP and DSpark validation and fixes ([PR #3](https://github.com/GenerelSchwerz/llama.cpp/pull/3))
- Native quantized KV FlashAttention ([PR #4](https://github.com/GenerelSchwerz/llama.cpp/pull/4))
- CUDA build and configuration fixes ([PR #34](https://github.com/GenerelSchwerz/llama.cpp/pull/34))
- Benchmark controls for KV placement and workspace testing ([PR #70](https://github.com/GenerelSchwerz/llama.cpp/pull/70))
- Correct multi-stream scheduler range copies ([PR #77](https://github.com/GenerelSchwerz/llama.cpp/pull/77))
- Broader architecture coverage for rollback, quantization, and parallel sequences ([PR #94](https://github.com/GenerelSchwerz/llama.cpp/pull/94))

PiggiDragon also maintains ongoing work on host-KV transport, multi-GPU placement, speculative decoding, and native quantized FlashAttention. See [all submitted pull requests](https://github.com/GenerelSchwerz/llama.cpp/pulls?q=is%3Apr+author%3APiggidragon).

## Machine donors

The following people donated machines or remote machine access to GenerelSchwerz for testing that the project could not cover locally.

| Contributor | Hardware | What it enabled |
| --- | --- | --- |
| vetchahoo | Intel Core i9-14900K, NVIDIA GeForce RTX 5090 32 GB, 128 GB RAM, Windows | Windows CUDA builds and Qwen3.8 Flash Next, MTP, long-context, and MoE-cache validation |
| _Add contributor_ | _CPU, GPU, RAM, and operating system_ | _Validation or benchmark work_ |

Only add people here with their permission. Describe the hardware and the work it enabled so the credit remains useful.

## Contributing

Code, testing, reproducible benchmark reports, documentation corrections, and platform-specific validation are all useful. Open a pull request against the relevant fork branch and include enough evidence for someone else to reproduce the result.
