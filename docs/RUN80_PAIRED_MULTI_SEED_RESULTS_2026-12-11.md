# Run 80 — paired 10-seed failover results

Date: 2026-12-11  
Workflow: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48852030222  
Artifact SHA-256: `675c173649f9ce10ce978455947871ba1d5f7d3272884b4aaa8d42d95afdc2d7`

## Validation and evidence integrity

Run 80 completed successfully. The workflow passed the ns-3.40/MZCC build, ZCDI codec tests, request-trace validator tests, native OLSR HELLO/ZCDI checks, packet-backed MZCC-1H acceptance, single-seed alternate-peer acceptance, and the paired 10-seed campaign.

The downloaded artifact was independently inventoried:
- 20 experiment directories: 10 paired seeds × 2 modes;
- every directory contains 50 per-node request-event CSV files;
- every directory contains one merged trace, one packet summary CSV and one FlowMonitor XML;
- every trace has 50 runtime-start and 50 runtime-stop markers;
- no missing or malformed run folders were found by the inventory check.

## Experimental design

Both modes use the same STATIC 50-node, 100 m × 100 m topology and matched seeds 1–10. The first selected peer response is suppressed in both modes.

- One-peer baseline: `maxPeerAttempts=1`; after the selected peer failure, the requester falls back to the origin.
- Alternate-peer: `maxPeerAttempts=3`; the requester may try up to two additional distinct advertised holders before origin fallback.

This isolates the value of trying alternate holders before using the origin.

## Main results

| Metric | One-peer baseline | Alternate-peer (3 attempts) |
|---|---:|---:|
| Transactions (pooled) | 4,194 | 4,201 |
| Checksum-validated success | 99.14% | 99.12% |
| Peer deliveries | 0 | 3,778 |
| Origin fallback requests | 4,163 | 389 |
| Mean zone hit ratio | 58.28% | 99.08% |
| Mean application control rate per node | 16.113 B/s | 16.219 B/s |
| Mean response latency | 367.12 ms | 365.61 ms |

Across the 10 paired seeds, alternate-peer mode reduced origin fallback requests by 90.65% (mean reduction 377.4 requests per seed; paired 95% CI for alternate minus baseline: −385.86 to −368.94; exact two-sided Wilcoxon p=0.001953).

Zone hit ratio increased by 40.80 percentage points (paired 95% CI: +39.87 to +41.72 points; exact two-sided Wilcoxon p=0.001953).

Overall delivery success remained above 99% in both modes and did not differ significantly (paired mean difference −0.0206 percentage points; 95% CI −0.1442 to +0.1030 points; Wilcoxon p=0.9102). In this connected static topology, origin fallback already provides high delivery success; the key measured benefit is that alternate-peer recovery serves requests from caches instead of sending them to the origin.

Mean latency did not differ significantly (−1.51 ms; 95% CI −7.91 to +4.88 ms; Wilcoxon p=0.5566). Application-layer control traffic increased by 0.106 B/s/node on average (+0.66% relative to baseline), but this difference was not significant (95% CI −0.062 to +0.274 B/s/node; Wilcoxon p=0.2754). The existing `totalOverheadBps` field was identical in both modes for all seeds; it should not be used as evidence that alternate-peer retries have zero overhead. The application control byte/datagram counters are the relevant measurements for this comparison.

## Interpretation

The 10-seed controlled experiment supports the specific claim that sequential alternate-holder attempts substantially reduce origin fallback and increase cache-served deliveries after the first selected peer response is suppressed. It does not show a statistically significant increase in overall delivery success or a latency improvement in this static topology.

This is not yet a general MANET reliability claim. Mobility conditions can break routes to alternate holders and to the origin. The next required validation is to repeat the selected-peer failure experiment under S1, S2 and S3 mobility, report route-related failures separately, and assess latency and control overhead.

## Release status

This is a validated experimental result, not a final production release. Keep the branch isolated. Do not merge into `main` or claim publication readiness until the mobility campaign and final source review are complete.
