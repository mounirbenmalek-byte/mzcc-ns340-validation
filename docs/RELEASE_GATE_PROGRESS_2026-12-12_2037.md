# MZCC-TR release-gate progress — 2026-12-12 20:37 +01

This is a conservative evidence map for Issue #10. It records only checks visible in the public repository and completed CI evidence. It does not certify the release or replace the acceptance matrix.

## Frozen evidence reference

- Source branch: `experiment/mobility-failover-validation`
- Reviewed source snapshot: `src/mzcc-cache-app.cc` SHA-256/Git blob `62d17cbb94a91d121458c7c7f1ccfaffa113b0cc`; header blob `533057bddeafbd90b3202490d25ac25ed3cba299`.
- Run 106: `49003571444`, SUCCESS, all workflow steps passed.
- R14: outer ZIP and package manifests verified; archive remains separate from historical R12/R13.
- Production `main` remains unchanged.

## Acceptance matrix status

| Gate | Current evidence | Status |
|---|---|---|
| CF-01 coordinator-free startup | Run 106 packet-backed MZCC-1H acceptance trace is passed through `validate_delivery_trace.py`; validator rejects any `zc_election`, `zc_announce`, or `zc_heartbeat` event. This applies to the tested MZCC-1H profile, not every policy. | PASS — bounded profile |
| CF-02 local cache hit | Not separately isolated and reported as an acceptance scenario in Run 106. | NOT EVIDENCED |
| RD-01 fresh symmetric holder | Peer deliveries are exercised, but a dedicated symmetric-neighbor assertion is not separately evidenced. | PARTIAL |
| RD-02 stale holder | No dedicated forced stale-holder injection result located. | OPEN |
| RD-03 asymmetric/unusable link | No dedicated forced asymmetric-link acceptance result located. | OPEN |
| RD-04 lost peer response | Run 106 suppresses selected peer responses and requires successful alternate-peer delivery and a minimum controlled-topology success rate. | PASS — tested fault scope |
| RD-05 peer unreachable | No distinct route-removal/unreachable-peer injection result located. | OPEN |
| RD-06 mobility/partition | S1/S2/S3 campaign with selected-peer response suppression passed. A network partition-specific assertion is not evidenced. | PARTIAL |
| RD-07 duplicate replies | No duplicate-packet injection result located. | OPEN |
| RD-08 late replies | No late-response-after-terminal injection result located. | OPEN |
| RD-09 corrupt/truncated payload | Payload integrity is validated for successful deliveries; no explicit corruption/truncation injection result located. | PARTIAL |
| RD-10 no peer available | No dedicated empty/expired inventory injection result located. | OPEN |
| RD-11 fallback failure | No simultaneous peer and origin/discovery failure injection result located. | OPEN |
| ST-01 treatment isolation | Paired 10-seed one-peer vs alternate-peer campaign uses the same workflow/source/workload with `maxPeerAttempts` as the treatment setting. This is scoped to the public paired campaign, not historical U15-R6. | PASS — public campaign |
| ST-02 metric reconciliation | Request trace validation and campaign validators passed in Run 106; archived U15-R6 aggregates were independently reconciled in R14 audit. | PASS — declared scopes |
| ST-03 wire-overhead accounting | Existing source distinguishes estimates from measured application-control bytes; complete wire-level accounting is not established by Run 106. | PARTIAL |
| ST-04 independent reproducibility | CI repeatability is demonstrated; a separate clean independent environment/operator reproduction has not been supplied. | OPEN |

## Source and baseline findings

1. `m_noZC` defaults to false. `POLICY_MZCC_LRU`, `POLICY_MZCC_LFU`, and `POLICY_ZC_BASELINE` may schedule ZC election unless `m_noZC` is set. The coordinator-free certification scope must therefore be restricted to MZCC-1H (or an explicitly tested no-ZC configuration), not generalized to every policy.
2. `cooperative-cache-baseline.h` abstractions are not visibly called through their declared interface in the inspected application implementation. Do not claim those classes are active baselines without a separate integration/equivalence proof.
3. The public packet-mode tests validate bounded UDP content-delivery behavior. Native HELLO/ZCDI serialization success is not proof of all end-to-end protocol paths.
4. U15-R6 ON/OFF executable hashes differ and the exact source/build/executable/run chain remains unresolved. Preserve those results as historical evidence with this limitation.
5. F02B1 exact production source recovery remains 0/3; do not relabel the V61 candidate or diagnostic patch chain as a recovered F02B1 production snapshot.

## Release decision

**NOT READY for scientific release certification.** The available evidence supports a bounded MZCC-1H coordinator-free acceptance result and selected-peer alternate-peer failover in the tested public campaign. The remaining RD fault cases, independent reproduction, private archive inventory, historical provenance, and manuscript review are still release blockers.

## Next actions, in order

1. Keep R12/R13/R14 immutable; complete the private Drive/Windows inventory outside this public repository.
2. Add isolated request-linked fault injections for RD-02, RD-03, RD-05, RD-07, RD-08, RD-09, RD-10, and RD-11, preserving raw traces for every run.
3. Freeze a source/build manifest and run an independent clean NS-3.40 reproduction.
4. Resolve or explicitly exclude U15-R6/F02B1 historical claims from the manuscript.
5. Complete manuscript review and only then prepare a release candidate.

No source behavior is changed by this progress report. No new experiment is claimed. Do not merge the experimental branch into `main` based on this report.
