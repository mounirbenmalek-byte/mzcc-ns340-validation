# MZCC-TR consolidation status — 2026-12-11

## Current validated evidence

### Source recovery and baseline
- V61 source provenance was verified against the recorded before/after SHA-256 fingerprints.
- The F02B1 reconstruction was reproduced from the V61 baseline and archived patch fingerprints; both V2 and V3/C10 patch pairs matched their recorded hashes.
- This reconstruction evidence is historical provenance work. It does not by itself certify that every later public curated source snapshot is identical to the historical campaign source.

### Public NS-3.40 validation
- Run 79: passed compilation, native OLSR HELLO/ZCDI serialization, packet-backed MZCC-1H acceptance and selected-peer alternate-peer failover acceptance.
- Run 80: passed paired 10-seed one-peer versus three-attempt alternate-peer campaign.
- Run 81: passed the public NS-3.40 bounded validation workflow again.
- Run 80 artifact was downloaded and inspected. It contains 20 experiment folders (10 seeds × 2 modes), per-node traces for 50 nodes, merged request traces, packet summary CSVs and FlowMonitor XML files.

### Paired 10-seed STATIC results (Run 80)

| Metric | One-peer | Alternate-peer (3 attempts) |
|---|---:|---:|
| Pooled transactions | 4,194 | 4,201 |
| Checksum-validated delivery success | 99.14% | 99.12% |
| Peer deliveries | 0 | 3,778 |
| Origin fallback requests | 4,163 | 389 |
| Mean zone hit ratio | 58.28% | 99.08% |
| Mean response latency | 367.12 ms | 365.61 ms |
| Mean application control rate per node | 16.113 B/s | 16.219 B/s |

Paired analysis:
- Origin fallback requests decreased by 90.65%; paired 95% CI for alternate minus baseline: −385.86 to −368.94 requests per seed; exact Wilcoxon p=0.001953.
- Zone hit ratio increased by 40.80 percentage points; paired 95% CI: +39.87 to +41.72 points; exact Wilcoxon p=0.001953.
- Overall delivery success did not significantly differ (−0.0206 percentage points; 95% CI −0.1442 to +0.1030; Wilcoxon p=0.9102).
- Mean latency did not significantly differ (−1.51 ms; 95% CI −7.91 to +4.88; Wilcoxon p=0.5566).
- Application control rate increased by 0.66%; not statistically significant (paired 95% CI −0.062 to +0.274 B/s/node; Wilcoxon p=0.2754).

Interpretation: in this connected STATIC topology, alternate-holder attempts strongly reduce origin dependence and increase cache-served deliveries. They do not establish a statistically significant improvement in total delivery success or latency. The result is not a general MANET reliability claim.

## Active mobility gate

The isolated branch `experiment/mobility-failover-validation` adds a trace/summary validator and an S1/S2/S3 selected-peer failure campaign:
- 5 matched seeds per mobility profile;
- 50 nodes per run;
- selected first-peer response suppression;
- up to three peer attempts before origin fallback;
- structural request-trace validation, delivery/checksum counts, retries, origin fallback, latency and application-control measurements.

GitHub Actions Run 83 is the mobility campaign workflow. At the time of this status record, it has passed checkout, prerequisites, codec tests, request-trace validator unit tests, script syntax validation, ns-3.40 fetch and source staging; the ns-3.40/MZCC compile step is running. No S1/S2/S3 result is claimed until the workflow and its uploaded artifact have been inspected.

Run 82 is a repeated paired-campaign workflow on the preceding branch; it is not a new scientific result unless its artifact differs or provides a reproducibility check.

## Release decision

**Not yet a final scientific release.** Keep the mobility branch isolated and do not merge to `main` until:
1. Run 83 passes and its raw artifact is inspected;
2. S1/S2/S3 mobility outcomes and limitations are documented;
3. source provenance and production code review are complete;
4. final package contents and reproducibility instructions are checked.

## Public access

- Repository: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation
- Mobility branch: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/tree/experiment/mobility-failover-validation
- Run 80 paired evidence: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48852030222
- Run 83 mobility validation: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48858797962
- Download current public curated source snapshot: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/archive/refs/heads/experiment/mobility-failover-validation.zip

The ZIP link is GitHub's source archive for this branch. It is not a bundle of the private Drive archives or all raw experiment artifacts; those are retained separately in their GitHub Actions artifacts and original project storage.
