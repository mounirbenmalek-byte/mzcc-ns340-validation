# MZCC-TR — finalization handover (2026-12-13)

## Executive decision

The documentation consolidation has been merged into `main`. The public repository has successful bounded NS-3.40 validation evidence, including Run 108 and Run 111. This is **not** a certified final scientific release of the historical private MZCC-TR implementation.

Do not describe the public validation snapshot as the historical private V61/F02B1 source tree or as the exact U15-R6 executable lineage.

## Repository state

- Repository: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation
- Documentation consolidation PR #13: merged on 2026-12-13.
- Merge commit: `dac3b15c39203faa251e866b8e9b809ccf13d061`.
- Run 108: successful bounded packet-backed failover and S1/S2/S3 mobility validation on the curated public snapshot.
- Run 111: successful public NS-3.40 compile/codec/HELLO smoke validation (as previously observed).
- Run 112: successful on 2026-12-13. The public curated snapshot compiled with ns-3.40, native OLSR HELLO/ZCDI serialization passed with a 17-byte payload, and the bounded evidence artifact was uploaded. This is a compile/codec smoke test, not the private V61/F02B1 build or TR-GATE-01.
- No formal GitHub Release is published.

## What is complete

1. Historical R4 evidence package integrity and its recorded SHA-256 manifest checks.
2. Statistical reproduction and structural receiver-trace reconciliation described in `docs/FINAL_RELEASE_STATUS_R4.md`.
3. Run 108 controlled alternate-peer and mobility results documented in `docs/RUN_108_VALIDATION_AND_RELEASE_DECISION_2026-12-12.md`.
4. Documentation update merged into the default branch.
5. Request-trace acceptance harness added on the follow-up feature branch; its unit-test workflow passed after fixing event-specific validation and coordinator-event rejection.

## What is not certified

1. Exact U15-R6 source-to-build-to-binary-to-run provenance.
2. Exact historical private V61/F02B1 source tree and executable lineage.
3. A successful build and execution of the private historical TR-V1 tree.
4. TR-GATE-01: deterministic three-node, request-linked peer-to-peer content delivery, with proof that the requester receives the correct payload from a peer and does not use the origin for that transaction.
5. Manuscript readiness and final independent scientific review.
6. A tagged, formally published scientific release.

The R4 report records unresolved source provenance, missing dependencies in the candidate V61 tree, no new ns-3.40 build in the R4 packaging environment, and limitations in what trace reconciliation proves. Preserve those caveats. The new public TR-GATE branch is a bounded deterministic acceptance scenario and does not automatically certify the separate private V61/F02B1 lineage.

## Fixed architecture to preserve

- Fully distributed MANET caching: no zone coordinator, cluster head, elected leader, or central cache authority.
- Each node makes local caching and cooperation decisions.
- OLSR remains the routing protocol.
- HELLO/ZCDI carries bounded one-hop cache/demand metadata.
- OLSR MPRs are routing relays only, not cache coordinators.
- ns-3.40 is the required simulator version.
- Do not conflate MZCC-1H public acceptance tests, E32, DZAR/DZAR-V2, V61, F02B1, and U15-R6.

## Minimum remaining closure sequence

1. Record the final outcome of Run 112; do not rerun it if it passes.
2. Freeze and identify the exact private TR-V1 source revision and all required dependencies.
3. Build that exact tree with ns-3.40 and archive the build log, compiler/toolchain identity, source hashes, and executable hash.
4. Complete and pass the deterministic three-node TR-GATE-01 workflow on the feature branch; verify a request-linked peer payload and no origin fetch for that transaction.
5. If TR-GATE-01 fails, fix the implementation and rerun only this gate.
6. Complete the manuscript using only supported claims, explicitly retaining non-significant latency/overhead findings and provenance limitations.
7. Perform licensing/privacy review, tag the exact release commit, and publish a release with code, manifest, evidence, and limitations.

## Time estimate

- If the exact private source tree is buildable and TR-GATE-01 passes without a code fix: approximately 6–10 focused engineering hours plus manuscript/release review; realistically one working day for a prepared team.
- If TR-GATE-01 exposes an implementation defect or the private source lineage must be reconstructed: 2–4 additional working days or more.
- The 24-hour target is a planning objective, not a verified completion guarantee.

## Release statement

**Current release classification: consolidated public validation and evidence handover. Not yet a certified final scientific release of the private MZCC-TR implementation.**

This distinction is required for reproducibility and scientific integrity.
