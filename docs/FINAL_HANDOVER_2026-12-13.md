# MZCC-TR — finalization handover (2026-12-14)

## Executive decision

The public validation/evidence package has progressed materially:

- Run 108 completed the bounded controlled alternate-peer failover and S1/S2/S3 mobility campaigns on the curated public snapshot.
- Run 112 completed successfully after the documentation consolidation.
- Run 118 completed successfully with ns-3.40 + MZCC compilation and native OLSR HELLO/ZCDI serialization smoke validation.
- TR-GATE-01 Run 12 passed its deterministic three-node, request-linked peer-delivery acceptance assertions on a separate feature branch.

This is **not yet a certified final scientific release of the historical private MZCC-TR implementation**. Keep the public curated snapshot, historical private V61/F02B1, and U15-R6 evidence lineages distinct.

## Repository state

- Repository: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation
- Documentation consolidation PR #13: merged.
- Finalization handover PR #15: merged on 2026-12-14 (merge commit `b5fef9b40531138e6b33d3c67d9a16390f67769b`); the updated handover and supplemental TR-GATE-01 evidence are now on public `main`.
- Private research repository manuscript PR #3: merged on 2026-12-14 (merge commit `e589bb6961c101db345e0c136d7d0996cbbe67f7`); the v0.2 manuscript is now on private `main` as a working draft, not a submission-ready paper.
- Request-trace harness PR #14: merged.
- Run 108: successful controlled alternate-peer and mobility validation; see [Run 108 report](RUN_108_VALIDATION_AND_RELEASE_DECISION_2026-12-12.md).
- Run 112: successful bounded public NS-3.40 validation; [workflow](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49156773379).
- Run 118: successful compile, codec checks and native HELLO/ZCDI serialization smoke test; [workflow](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49164998750).
- Run 492 on PR #15 head: successful bounded public ns-3.40 + MZCC compile and codec/native HELLO smoke checks; [workflow](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49200057202). Artifact 16712682923 (14,119 bytes), SHA-256 `a1173f077d44de2857d5cb1b1afc283583d3a875c7cacd12cf71dfcaaafc0558`.
- Post-merge main validation: [Run 49212711592](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49212711592) completed successfully on commit `01b32f807b58bd619ee6f1da9ec8edaab09933ae`. All steps passed, including ns-3.40 + MZCC compilation and the native HELLO/ZCDI serialization smoke test (`PASS`, payload bytes 17). The paired trace-harness workflow [49212711661](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49212711661) also passed. Artifact 16718092828 (14,137 bytes), SHA-256 `c419afdbf1b4f85168764d819dc82cd187c035f16ec15fe452b6f5ee9500a2c7`. The build emitted three non-fatal unused-variable warnings and no compile errors. An earlier redundant main rerun, 49212338082, remains separate and is not needed to establish the later successful main-branch result.
- TR-GATE-01 Run 12: successful narrow deterministic peer-delivery gate; [workflow](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49166564359) and [evidence artifact](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49166564359/artifacts/16698811480).
- TR-GATE-01 was executed on branch `feat/tr-gate-01-deterministic-20261213`, commit `7d9bcad7114398c17590bd30a41d6361e0bccc7c`. This branch is not merged into main and is diverged from current main. Treat the result as supplemental branch-run evidence, not as proof that the current main source contains the gate implementation.
- No formal GitHub Release is published.

## What is now demonstrated

1. Historical R4 evidence-package integrity and recorded SHA-256 manifest checks, within the limits stated in [FINAL_RELEASE_STATUS_R4.md](FINAL_RELEASE_STATUS_R4.md).
2. Statistical reproduction and structural receiver-trace reconciliation described in the R4 report.
3. Run 108 controlled alternate-peer failover and mobility results on the curated public snapshot.
4. Run 112, Run 118 and Run 492 bounded public NS-3.40 build/smoke validation (Run 492's artifact checksum and non-fatal warnings are recorded above).
5. TR-GATE-01: one deterministic three-node request was recorded as delivered from peer node 1 to requester node 2; the trace recorded valid deterministic payload integrity and no origin request. The merged trace had five rows, one request, zero coordinator events, and no validator errors or warnings. See [supplemental TR-GATE-01 evidence](TR_GATE_01_SUPPLEMENTAL_ACCEPTANCE_2026-12-13.md).

## What remains uncertified

1. Exact U15-R6 source-to-build-to-binary-to-run provenance.
2. Exact historical private V61/F02B1 source tree and executable lineage.
3. A reproducible build and execution of the exact historical private source revision.
4. Exhaustive reconciliation of private Google Drive and Windows archives; the R12 package was not an exhaustive copy of those private archives.
5. Manuscript finalization and independent scientific review.
6. Licensing/privacy review and a formally tagged release.

The R4 report's limitations remain in force: candidate V61 is not automatically the exact U15-R6 implementation; historical dependencies and source lineage are not fully certified; some overhead is estimated; and trace consistency alone does not prove all end-to-end reliability claims.

## Fixed architecture to preserve

- Fully distributed MANET caching: no zone coordinator, cluster head, elected leader, or central cache authority.
- Each node makes local caching and cooperation decisions.
- OLSR remains the routing protocol.
- HELLO/ZCDI carries bounded one-hop cache/demand metadata.
- OLSR MPRs are routing relays only, not cache coordinators.
- ns-3.40 is the required simulator version.
- Do not conflate MZCC-1H public acceptance tests, E32, DZAR/DZAR-V2, V61, F02B1, and U15-R6.

## Minimum remaining closure sequence

1. Keep Run 108 and TR-GATE-01 Run 12 as separate, correctly scoped evidence.
2. If the deterministic gate code is to be maintained in main, port only the reviewed gate changes onto a fresh branch from current main; do not merge the diverged branch wholesale. Re-run the gate on that branch.
3. Reconcile and freeze the exact private source revision, dependencies, and archive manifest. Explicitly record anything unavailable from Drive/Windows rather than claiming completeness.
4. Build that exact private tree with ns-3.40 and archive source hashes, toolchain identity, build logs, executable hash, and run provenance.
5. Finalize the manuscript using only supported claims. Report the non-significant latency/overhead findings and the historical provenance limitations without overstating the results.
6. Complete licensing/privacy review, freeze the exact release commit, tag it, and publish code, manifests, evidence, and limitations.

## Time estimate

The one-day accelerated closeout target is 2026-12-15 05:26 CET. This is a deadline for producing a reviewable release candidate, not a guarantee that unresolved private archive provenance or co-author approval can be completed without the required access and decisions.


The public bounded validation and narrow deterministic peer-delivery gate are complete. Remaining closure is primarily historical provenance, manuscript and release governance. A one-day finish is realistic only if the private source/archive material is immediately available and the manuscript is already near-final; otherwise allow several focused working days. This is a planning estimate, not a verified completion guarantee.

## Release statement

**Current classification: consolidated public validation and evidence handover, with the deterministic TR-GATE-01 acceptance requirement demonstrated on a separate branch. Not yet a certified final scientific release of the historical private MZCC-TR implementation.**
