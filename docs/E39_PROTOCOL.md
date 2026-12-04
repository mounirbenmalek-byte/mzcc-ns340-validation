# E39 — Status correction and scope

## Important correction

The earlier draft of this protocol incorrectly described MZCC-TR as a coordinator-based architecture. That description is not supported by the project's fixed architecture. The project definition is fully distributed: no Zone Coordinator, elected leader, cluster head, or central cache authority. OLSR MPRs are routing relays only.

Therefore, E39 as currently coded is **not** a valid comparison of a coordinator-based MZCC-TR architecture against MZCC-1H.

## What the existing E39 code actually compares

- `E39_TR` selects the `MZCC_LRU` cache policy.
- `E39_1H` selects the `MZCC_1H` cache policy.
- The current harness runs both with native OLSR HELLO/ZCDI and packet-backed UDP measurement.

This is a cache-policy / implementation-mode comparison inside the public validation snapshot. It must not be described as a comparison between centralized and distributed architectures, nor used to claim that MZCC-1H removes a coordinator from MZCC-TR.

## Execution status and decision

No E39 campaign has been run. In accordance with the project's closure decision, the E39 workflow remains manual and is **not authorized to launch** as part of routine finalization.

Use the already completed E32/E38/E40 evidence for the claims those experiments actually support. If the manuscript requires a direct baseline comparison, report the absence of a completed matched E39 campaign as a limitation rather than inventing or extrapolating results.

## Fixed architecture reminder

MZCC-TR is fully distributed. Each node makes local caching and cooperation decisions. OLSR performs routing and neighbor/link discovery; HELLO/ZCDI distributes bounded one-hop metadata. There is no cache coordinator.

NS-3.40 is the sole simulator version for this research.