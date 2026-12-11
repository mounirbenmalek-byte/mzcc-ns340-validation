# MZCC-TR source-level reliability and architecture audit — 2026-12-11

## Scope

Static review of the current public `src/mzcc-cache-app.cc`, `src/mzcc-cache-app.h`, and `src/cooperative-cache-baseline.h`. This is not a build, simulation, fault-injection, or U15-R6 provenance audit. No source code was changed by this review.

## Critical architecture distinction

The documented target architecture is fully distributed and coordinator-free. The public source still contains legacy Zone Coordinator (ZC) behavior:
- `m_noZC` defaults to `false`.
- For `POLICY_MZCC_LRU`, `POLICY_MZCC_LFU`, and `POLICY_ZC_BASELINE`, `StartApplication` schedules `RunZcElection` when `m_noZC` is false.
- `RunZcElection` broadcasts `MSG_ZC_ELECTION`, self-elects based on score, announces the role, sends heartbeats, and detects failure.
- `HandleZcAnnounce` updates coordinator state.
- `m_noZC`, `POLICY_MZCC_1H`, and `POLICY_MZCC_DZAR` suppress the election path.

Therefore the coordinator-free claim is valid only for the explicitly configured one-hop/distributed variants (or a correctly configured `m_noZC` run), not automatically for every MZCC policy. A future certified build should make the no-coordinator invariant explicit in configuration and acceptance tests, rather than relying on default policy selection.

## Cooperative baseline implementation

`cooperative-cache-baseline.h` defines `CoopCacheBase`, `CacheDataPolicy`, `CachePathPolicy`, `HybridCachePolicy`, and `ZCBaselinePolicy`. In the inspected `mzcc-cache-app.cc`, there are no references to `CoopCacheBase`, `OnDataForward`, `OnRequestForward`, or its `Lookup` interface. Instead, baseline handling is implemented directly inside `HandleContentRequest` and helper methods.

The packet-mode receiver recognizes cooperative policy IDs and can serve cached content when `m_packetCooperation` is enabled. This should not be presented as proof that the abstract baseline classes are integrated. Before baseline comparison claims, verify that each named baseline's operational behavior matches its cited algorithm and that all policies share equivalent transport, cache, workload, and measurement conditions.

## Measured transport vs synthetic application-level lookup

The source explicitly separates:
- `m_packetMode`: real UDP request/response, pending request state, timeout and measured requester RTT.
- Non-packet mode: application-level neighbor object lookup and synthetic latency assignments (for example 8–20 ms for a neighbor hit and synthetic origin-fetch latency).

The comment at `BeginPacketRequest` explicitly states that this optional measured UDP content transport is not yet native OLSR HELLO/ZCDI integration. Consequently, a successful native HELLO/ZCDI serialization smoke test does not establish end-to-end content-delivery reliability or measured packet-path performance.

## Targeted DZAR path and fallback

For `POLICY_MZCC_DZAR`, packet mode selects a fresh holder candidate; optional link-aware mode requires the candidate to appear as a symmetric OLSR neighbor. A selected target is sent a content request and a discovery fallback is scheduled after a grace interval. The no-candidate branch also starts fallback.

These code paths are useful candidates for fault-injection testing, but source inspection alone does not establish:
- delivery under stale-holder or asymmetric-link conditions;
- behavior under loss, mobility, partition, or simultaneous replies;
- whether fallback always completes before request timeout;
- correctness of duplicate suppression and late-response handling;
- end-to-end content integrity across all response modes.

A dedicated forced-fault test matrix is required before claiming reliable cooperative delivery.

## CI status at audit time

Run #28 on commit `071d07b1ec6ecd66bc5de17e5dca96df38916f31` passed configure/build and native HELLO/ZCDI smoke tests. This proves bounded build/serialization validation for that public snapshot only.

Run #33, triggered by documentation-only commit `f6e545a874566b6f796dc893867a0ffc8d00328f`, had passed codec tests, script syntax, ns-3.40 fetch, and source staging; compile was still in progress at inspection time. Run #32 was also in progress at that time. Recheck before release.

## Required next gates

1. Freeze a source revision for the coordinator-free target; assert no ZC election/heartbeat/announce code executes in acceptance tests.
2. Explicitly select and document the policy variant used in each experiment.
3. Decide whether to integrate the abstract baseline classes or remove/rename unused abstractions; do not imply they are active merely because their header is staged.
4. Run packet-mode delivery tests with cooperative ON/OFF under identical seeds and parameters, including object payload verification.
5. Inject stale holder, lost reply, unreachable/symmetric-neighbor loss, mobility/partition, timeout, duplicate reply, and fallback success/failure cases.
6. Capture per-request trace evidence: request ID, selected holder, response source, payload validation, timeout, fallback trigger, fallback result, and final terminal outcome.
7. Keep historical U15-R6 results separate from any new campaign until exact source/build/executable/run provenance is established.

## Verdict

The public snapshot has useful and partly validated implementation components, but it is not yet a certified coordinator-free reliable-delivery release. Preserve the existing archive and do not modify the source in place before freezing a clean candidate revision.
