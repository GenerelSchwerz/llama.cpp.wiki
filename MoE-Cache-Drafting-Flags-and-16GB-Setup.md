# `moe-cache-drafting` flags migration

The `moe-cache-drafting` branch is retired. Its cache, grouped drafting, independent draft-cache, MTP, overlap, and verification controls now ship together on [`moe-cache`](MoE-Cache).

Use the current binary's `--help` and the [MoE Cache flags and setup guide](MoE-Cache-Flags-and-16GB-Setup). Existing experimental flags remain disabled unless explicitly requested. In particular, selecting `moe-cache` does not automatically enable MTP, PLE prefetch, decode overlap, or decode-boundary overlap.

Historical commands and benchmark results that name `moe-cache-drafting` still identify the code used for those runs. New builds, bug reports, and performance reports must record `moe-cache` at `741cb4854` or newer.

[MoE Cache overview](MoE-Cache) - [PLE prefetch and decode overlap](PLE-Prefetch-and-Decode-Overlap) - [Grouped MoE drafting](Grouped-MoE-Drafting) - [Feature index](Feature-Index)
