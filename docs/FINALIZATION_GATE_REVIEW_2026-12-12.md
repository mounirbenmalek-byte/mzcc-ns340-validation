# MZCC-TR — Finalization gate review (2026-12-12)

## Executive decision

The repeated NS-3.40 validation campaign has strong reproducibility evidence, but the project is **not yet certified for an official scientific release**. Keep the experimental branch isolated and keep `main` unchanged until provenance, independent reproduction, manuscript review, and release packaging gates are closed.

This document is the current consolidation point for the next work phase. It does not replace R12, private Drive archives, or the Windows working tree.

## Verified experimental milestone

- Run 100 completed successfully (workflow ID `48940439799`).
- The Run 100 evidence ZIP was downloaded and passed ZIP integrity checks: 1,966 files, 149,112,436 uncompressed bytes; SHA-256 `983d87e4ae718376f4703ca92712840750e5523d6e54d932270c388b0186dbe0`.
- Paired STATIC and S1/S2/S3 mobility summary hashes match Runs 91, 94, and 97 byte-for-byte.
- Run 100 passed NS-3.40 configure/build, native OLSR HELLO/ZCDI serialization, packet-backed MZCC-1H acceptance, selected-peer failure/alternate-peer acceptance, paired 10-seed STATIC comparison, and S1/S2/S3 mobility campaign.
- Run 103 is a documentation-triggered repeat of the configured workflow, not a new experimental design. At this review it had passed build, HELLO/ZCDI, MZCC-1H, and selected-peer failover acceptance; the paired 10-seed step was running. Mobility and evidence upload were pending. Do not report Run 103 as complete until its final conclusion and artifact are inspected.

## Correct scientific interpretation

### Paired STATIC failover (Run 100)

- One-peer: 4,194 transactions; 99.1416% pooled checksum-validated success; 4,163 origin fallback requests; 0 peer deliveries; mean latency 367.124 ms.
- Alternate-peer (up to three attempts): 4,201 transactions; 99.1193% pooled checksum-validated success; 389 origin fallback requests; 3,778 peer deliveries; mean latency 365.614 ms.
- Origin fallback dependence was substantially reduced in this tested STATIC configuration.
- Pooled delivery success was marginally lower in alternate-peer mode; do not claim improved overall reliability.
- The small mean latency difference does not establish a statistically significant latency improvement.

### Mobility (Run 100)

The S1/S2/S3 campaign includes 15 runs, five seeds per profile, and 6,437 requests. Pooled checksum-validated success was 97.35% (S1 97.762%, S2 97.623%, S3 96.878%). There is no matched one-peer mobility control. Report this as descriptive observed recovery behavior only, not comparative superiority under mobility.

### Historical U15-R6 cooperative ON/OFF evidence

The archived statistics have been independently recalculated and the archive integrity audit reports all 282 manifest entries matching. The reported zone hit ratio was 36.9603% ON versus 13.5586% OFF; adjusted Wilcoxon p=0.015625. Peer responses increased and origin responses/cache misses decreased significantly after Holm correction. Latency and overhead differences were not significant; timeout reduction was not significant after correction.

Important limitation: exact U15-R6 source → build → executable → run lineage remains unresolved. The historical ON/OFF executable hashes differ and the OFF report documents a guard-only patch. Do not present this as a proven single-binary runtime-toggle experiment or claim verified treatment isolation.

## Provenance status

- V61 campaign source fingerprints: verified against campaign metadata.
- F02B1 V2 and V3/C10 diagnostic patch chains: reconstructed from the V61 baseline; patch and runner/helper digests match recorded plans.
- Independent standalone F02B1 production source snapshot: not established. Preserve the verified baseline-plus-patch-chain representation; do not relabel V61 as recovered F02B1.
- U15-R6 exact source/build/run provenance: unresolved.
- Private Drive and Windows working-tree inventory: not complete in this public repository.
- R12: reported as a verified ZIP backup of the currently consolidated working materials, but not an exhaustive backup of private Drive and Windows archives.

## Architecture and implementation cautions

The target MZCC-TR architecture is fully distributed: each node makes local decisions; OLSR provides routing/neighbor information; HELLO/ZCDI carries bounded one-hop metadata; MPRs are routing relays only.

However, the public source audit found legacy Zone Coordinator election/heartbeat/announcement code. The coordinator-free claim must be tied to explicit policies/configurations (for example MZCC-1H/DZAR or a verified no-ZC setting) and guarded by an acceptance test proving no election events execute. Do not generalize the claim to every policy by default.

The abstract cooperative baseline classes in `cooperative-cache-baseline.h` were not found integrated through their advertised interface in the inspected application source. Do not claim those classes implement the active baseline until integration or equivalence is verified.

Keep the evidence scopes distinct:
- Native OLSR HELLO/ZCDI serialization success is a serialization test.
- Packet-backed MZCC-1H and selected-peer failover acceptance are bounded delivery tests.
- Multi-seed STATIC comparison is comparative evidence for that configured topology.
- S1/S2/S3 campaign is descriptive mobility evidence.
- U15-R6 is historical paired cooperative ON/OFF evidence with unresolved executable lineage.

## Pull request / branch boundary

- PR #11 (reliable-delivery instrumentation) remains Draft and unmerged into `main`.
- PR #12 (peer-response fault injection / alternate-peer validation) remains Draft and targets PR #11's feature branch.
- Run 103 is running on `experiment/mobility-failover-validation`.
- The production `main` branch remains unchanged at the reviewed head.
- Do not merge the experimental failover branch wholesale into `main`; it contains a validation snapshot and should not silently replace the production baseline.

## Remaining closure gates — ordered

1. **Finish Run 103 review.** Wait for its final conclusion; inspect its artifact, ZIP integrity, raw CSVs, and summary hashes. A cancelled or timed-out run is not a pass.
2. **Freeze source candidates.** Record exact commit IDs and SHA-256 manifests for the candidate MZCC sources, OLSR patch, scripts, and ns-3.40 revision. Preserve historical archives read-only.
3. **Reconcile private archives.** Inventory R12, Google Drive, and Windows project folders; produce a duplicate-aware manifest with source location, size, timestamp, and SHA-256. Do not claim exhaustive backup until every expected location is checked.
4. **Close source/runtime lineage.** Map each claimed result to exact source revision, patches, compiler/toolchain, ns-3.40 commit, executable/build, run command, seed, and raw artifact. Explicitly quarantine U15-R6 claims whose chain cannot be reconstructed.
5. **Independent clean reproduction.** From a clean environment, retrieve the frozen sources, build NS-3.40, run the bounded acceptance suite, and reproduce the relevant summaries. Record all commands and environment versions.
6. **Coordinator-free invariant.** Add or run an explicit configuration-level test proving no ZC election/heartbeat/announce path is executed for the claimed distributed policy.
7. **Manuscript preparation and audit.** Use only evidence with a documented provenance chain. Separate measured findings from hypotheses; report null/non-significant outcomes and limitations. Complete related-work verification, citations, methods, statistical analysis, and reproducibility statement.
8. **Release review.** Check license compatibility, third-party NS-3 licensing, secrets/private data, README accuracy, archive completeness, and artifact retention. Freeze a candidate tag only after independent reproduction and review.

## Manuscript claim boundary

The defensible central contribution is **fully distributed cooperative inter-cache delivery with bounded one-hop cache/demand awareness and alternate-peer recovery**, subject to configuration-specific coordinator-free verification.

The current data support:
- substantially reduced origin fallback dependence in the tested paired STATIC setup;
- observed peer deliveries following selected-peer suppression in the bounded acceptance scenario;
- descriptive delivery/recovery behavior under S1/S2/S3 mobility;
- repeatability of the configured workflow across Runs 91/94/97/100.

The current data do not support:
- a general improvement in overall delivery reliability;
- a statistically demonstrated latency improvement from alternate-peer retry;
- comparative superiority under mobility;
- exact reproduction of U15-R6 from the current public source snapshot;
- certification of every MZCC policy as coordinator-free.

## Release status

**Experimental CI milestone: substantially complete and repeatedly successful.**  
**Documentation consolidation: updated by this review.**  
**Official scientific release: BLOCKED pending gates 1–8 above.**  
**Main branch: unchanged.**

No new simulation campaign is requested by this document. Run additional experiments only if the manuscript makes a claim that cannot be supported by the existing matched data, and only after the exact source/configuration has been frozen.
