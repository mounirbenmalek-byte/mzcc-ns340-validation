# MZCC-TR finalization checklist — 2026-12-11

## Release position

**Configured CI validation campaign: passed through Run 97 and repeat-validated. Final reproducible scientific release: not yet certified.**

The project has a verified V61/F02B1 reconstruction record, a paired STATIC failover comparison, and a descriptive S1/S2/S3 mobility failover campaign. These results are documented separately and must not be conflated.

## Completed gates

- [x] V61 source fingerprints checked against campaign metadata.
- [x] F02B1 diagnostic patch chain reconstructed from V61 baseline; V2 and V3/C10 patch digests and runner/helper fingerprints matched.
- [x] Public NS-3.40 build and native OLSR HELLO/ZCDI serialization checks passed.
- [x] Packet-backed MZCC-1H acceptance and selected-peer suppression/failover acceptance passed.
- [x] Run 80 paired STATIC experiment completed: 10 matched seeds, 20 runs.
- [x] Run 80 raw evidence artifact inspected.
- [x] Run 86 and Run 91 mobility experiments completed: S1/S2/S3, five seeds/profile each, 15 runs per campaign, 6,437 requests per campaign; Run 91 raw artifact downloaded and inspected.
- [x] Run 91 full validation repeated successfully; raw artifact downloaded, ZIP integrity checked, and mobility summary byte-matched Run 86.
- [x] Run 94 full validation repeated successfully; raw artifact downloaded, ZIP integrity checked, and paired plus mobility summaries byte-matched Run 91.
- [x] Run 97 full validation completed successfully; 1,966-entry evidence artifact downloaded and ZIP-checked; paired and mobility summaries byte-matched Runs 91/94.
- [x] Run 100 full validation completed successfully; 1,966-file evidence artifact downloaded and ZIP-checked; paired and mobility summaries byte-matched Runs 91/94/97.
- [x] README corrected to reflect that Run 86 passed and to state the paired-mobility limitation.
- [x] Consolidated evidence, source-provenance audit and mobility results documented.

## Evidence summary

### Paired STATIC comparison — Run 80

- Origin fallback requests reduced by 90.65%; exact Wilcoxon p=0.001953.
- Zone hit ratio increased by 40.80 percentage points; exact Wilcoxon p=0.001953.
- Total checksum-validated delivery success: 99.14% vs 99.12%, no significant difference.
- Mean latency: 367.12 ms vs 365.61 ms, no significant difference.
- Application control traffic increased by 0.66%, not significant.

Interpretation: alternate-peer attempts reduce origin dependence in the tested STATIC setup. Do not claim a general improvement in reliability or latency.

### Descriptive mobility campaign — Run 86

| Profile | Runs | Requests | Pooled delivery success | Failed timeouts |
|---|---:|---:|---:|---:|
| S1 (0.5–2 m/s) | 5 | 2,145 | 97.76% | 29 |
| S2 (2–8 m/s) | 5 | 2,146 | 97.62% | 33 |
| S3 (8–20 m/s) | 5 | 2,146 | 96.88% | 44 |

Across all profiles: 15 runs, 6,437 requests, 97.35% pooled delivery success, 106 failed timeouts and 60 cancellations.

This is an injected-failure mobility campaign without a paired one-peer mobility control group. It demonstrates the recovery path's observed behavior under these configured profiles; it does not establish comparative superiority under mobility.

## Remaining blockers before a final scientific release

1. **Source lineage / source audit:** the public curated source snapshot is not yet fully reconciled byte-for-byte with the historical V61/F02B1 campaign source. The source-level audit also identifies legacy ZC election code and baseline integration questions. Do not label all policies coordinator-free without a configuration-specific invariant test.
2. **Comparative mobility evidence:** if the paper claims mobility gains attributable to alternate-peer retry, run a paired one-peer versus alternate-peer mobility experiment with matched seeds and identical workload/fault injection. If no such experiment is run, restrict the paper's claim to descriptive mobility behavior.
3. **Reproducible full package:** assemble the actual ns-3.40 dependency/source snapshot or a precise retrieval recipe, curated MZCC source, all raw artifacts available from Drive/GitHub, campaign configs, analysis scripts, manifests and SHA-256 checksums. The public branch ZIP alone is not this complete archive.
4. **Independent clean reproduction:** follow the instructions from a clean environment and capture the exact commit, compiler, ns-3.40 revision, commands, run IDs and artifact digests.
5. **Release review:** after blockers are resolved, freeze a candidate commit, rerun the clean workflow, review the diff and only then create a versioned GitHub release or merge to main.

## Current GitHub state

- Public repository: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation
- Experimental branch: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/tree/experiment/mobility-failover-validation
- Run 80 paired STATIC evidence: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48852030222
- Run 86 completed mobility evidence: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48859759292
- Run 89 is a later repeat of the branch workflow; it is not a replacement for Run 86's inspected mobility artifact unless its artifact is independently inspected.
- The production `main` branch has not been modified by this finalization pass.

## Download boundaries

The branch source ZIP contains the public curated repository snapshot. It does not contain all private Drive archives, Windows-local material, the full ns-3.40 source tree, or every historical raw experiment artifact. Those items must be collected from their authoritative locations before claiming a complete archival backup.

## Final decision

Keep the experimental branch isolated. The evidence milestone is substantial, but a final scientific release must remain **pending** until source provenance, full-package completeness and clean reproduction are demonstrated. Do not fabricate missing historical sources or overwrite the archived originals.


## Run 97 update (2026-12-12)

Run 97 completed successfully. Artifact SHA-256: `897f5d88cec2b4e93db8fb5d87460d9d9262775d2af2d5edbebdcb61d167b353`. It contains 1,966 entries and passed ZIP integrity testing. Paired STATIC summary SHA-256: `5febedaba1339ef558b6ac9e0e2359d12387b7d63568d2b82596892bea6f9795`; mobility summary SHA-256: `db89469ac0e2bcdbd037571ed27fb39ced14d16cb18571845625fb8dffed0c53`. Both match Runs 91/94 byte-for-byte. Detailed data and cautious interpretation are in [Run 97 report](RUN97_FINAL_VALIDATION_AND_EVIDENCE_2026-12-12.md).

Run 97 closes the current configured CI campaign, not all release gates. Historical source-lineage reconciliation, complete private Drive/Windows inventory, independent clean reproduction and manuscript review remain outstanding. `main` remains unchanged.


## Run 100 update (2026-12-12)

Run 100 completed successfully at workflow [48940439799](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48940439799), commit `51da031abec48a089a81417aad2d720d197f2ee9`. Its 11,711,933-byte evidence archive was downloaded and ZIP-tested; SHA-256: `983d87e4ae718376f4703ca92712840750e5523d6e54d932270c388b0186dbe0`. It contains 1,966 files (149,112,436 uncompressed bytes). Paired STATIC summary SHA-256 remains `5febedaba1339ef558b6ac9e0e2359d12387b7d63568d2b82596892bea6f9795`; mobility summary SHA-256 remains `db89469ac0e2bcdbd037571ed27fb39ced14d16cb18571845625fb8dffed0c53`. Both match Runs 91/94/97 byte-for-byte. See [Run 100 report](RUN100_REPEAT_VALIDATION_2026-12-12.md).

Run 102 was triggered by the documentation commit and is currently in progress at the NS-3.40 configure/compile step. This is an automatic workflow rerun, not a new scientific campaign. No result is claimed until it completes.

The CI repeatability milestone is strong. Release gates remain source lineage reconciliation, full private Drive/Windows archive inventory, independent clean reproduction and manuscript/release review. `main` remains unchanged and no official GitHub Release exists.
