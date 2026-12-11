# Run 86 — selected-peer failover under S1/S2/S3 mobility

Date: 2026-12-11  
Workflow: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48859759292  
Artifact: `public-ns340-smoke-evidence` (11,711,942 bytes; downloaded and inspected)

## Validation status

**Run 86 passed.** All workflow steps succeeded:
- standalone ZCDI codec tests;
- request-trace validator unit tests;
- ns-3.40 configuration and MZCC compilation;
- native OLSR HELLO/ZCDI serialization;
- packet-backed MZCC-1H acceptance;
- selected-peer failure and alternate-peer failover acceptance;
- paired 10-seed STATIC comparison;
- S1/S2/S3 selected-peer failure campaign;
- evidence artifact upload.

The downloaded artifact contains 15 mobility runs (5 seeds for each of S1, S2 and S3), 50 per-node request traces per run, packet summary CSVs, FlowMonitor XMLs and the generated `mobility_failover_summary.json`. The mobility validator completed successfully.

## Mobility experiment

All runs use 50 nodes, ns-3.40, packet mode, native ZCDI, one responder, injected suppression of the selected peer response, and up to three peer attempts before origin fallback. The mobility speed profiles are:
- S1: 0.5–2 m/s;
- S2: 2–8 m/s;
- S3: 8–20 m/s.

Five seeds (1–5) were executed per profile. The workflow verifies 50 runtime-start and 50 runtime-stop markers per run, complete per-node traces, a packet summary, trace consistency, and nonzero injected selected-peer failures.

## Results

| Metric | S1 | S2 | S3 |
|---|---:|---:|---:|
| Runs | 5 | 5 | 5 |
| Requests | 2,145 | 2,146 | 2,146 |
| Peer deliveries | 1,802 | 1,826 | 1,804 |
| Origin deliveries | 295 | 269 | 275 |
| Failed timeouts | 29 | 33 | 44 |
| Cancelled | 19 | 18 | 23 |
| Pooled delivery success | 97.76% | 97.62% | 96.88% |
| Injected selected-peer drops | 1,886 | 1,897 | 1,891 |
| Peer retry events | 1,925 | 1,978 | 1,925 |
| Origin requests | 442 | 429 | 495 |
| Mean application latency | 382.71 ms | 395.87 ms | 401.93 ms |
| Mean packet response RTT | 885.54 ms | 901.24 ms | 890.82 ms |
| Mean MZCC control rate | 12.67 B/s/node | 14.09 B/s/node | 15.02 B/s/node |
| Mean zone hit ratio | 97.80% | 98.32% | 98.13% |

Across all 15 runs: 6,437 requests; 5,432 peer deliveries; 839 origin deliveries; 106 failed timeouts; 60 cancellations. Pooled delivery success (peer + origin deliveries / requests) is 97.35%.

## Interpretation and limits

The mobility campaign demonstrates that the implementation compiles and executes the selected-peer suppression/alternate-peer recovery path under all three configured mobility profiles. It records successful peer delivery, origin fallback, latency, application control traffic and failed timeouts.

The pooled success rate is 97.35% under the tested injected-failure conditions. Performance degrades modestly from S1 to S3, with failed timeouts increasing from 29 to 44 per five-run group. These are descriptive results from five seeds per profile.

**This is not a paired baseline-versus-alternate-peer mobility comparison.** Therefore, this campaign alone cannot attribute differences in success, latency or overhead to the retry mechanism, nor establish statistical superiority under mobility. The statistically paired 10-seed evidence remains the STATIC comparison documented in [Run 80](RUN80_PAIRED_MULTI_SEED_RESULTS_2026-12-11.md).

## Release gate

The S1/S2/S3 execution gate is now passed. Remaining release work is source-level review of the public curated snapshot, reconciliation of its provenance with the archived V61/F02B1 lineage, final reproducibility instructions, and assembly/checksum of a complete distributable package. Do not describe the entire historical research archive as included in the public source ZIP.
