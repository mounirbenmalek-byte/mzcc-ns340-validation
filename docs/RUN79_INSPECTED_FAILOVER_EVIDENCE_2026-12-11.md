# Run 79 — inspected failover evidence

Date: 2026-12-11  
Workflow run: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48851310298  
Artifact: `public-ns340-smoke-evidence` (downloaded and inspected)

## Result

Run 79 passed the complete CI workflow, including ns-3.40/MZCC compilation, native OLSR HELLO/ZCDI serialization, packet-backed MZCC-1H smoke, and selected-peer failure/alternate-peer failover acceptance.

The uploaded artifact was downloaded and its CSV traces and packet summaries were inspected. The failover folder is present in the artifact.

## Controlled STATIC alternate-peer scenario

| Metric | Observed |
|---|---:|
| Nodes started / stopped | 50 / 50 |
| Request transactions | 428 |
| Trace rows | 3,494 |
| Selected-peer response drops | 390 |
| Peer request attempts | 1,248 |
| Alternate-peer retry events | 415 |
| Peer responses / deliveries | 385 |
| Origin fallback requests | 44 |
| Origin deliveries | 41 |
| Cancelled transactions | 2 |
| Failed timeouts | 0 |
| Coordinator events | 0 |
| Checksum-validated deliveries | 426 / 428 |
| Success rate | 99.53% |

Success rate: (385 peer deliveries + 41 origin deliveries) / 428 transactions = 99.5327%.

The workflow's trace validator and acceptance assertions passed. The CSV evidence contains 50 runtime-start and 50 runtime-stop markers. The failover packet summary records 390 injected selected-peer response drops.

## Separate S1 packet smoke

The same artifact contains a separate S1 mobility packet smoke. It must not be conflated with the STATIC failover acceptance scenario. Its summary records 1,645 request transactions: 892 peer deliveries, 103 origin deliveries, 610 failed timeouts and 40 cancellations. This is a mobility stress result, not a failover acceptance failure.

## Interpretation

The inspected artifact supports a positive controlled-topology witness that after suppressing the first selected peer response, the requester can attempt alternate advertised holders and complete checksum-validated delivery, with origin fallback retained.

This remains a single-seed controlled STATIC-topology result. It is not a statistical reliability claim and does not establish general S1/S2/S3 MANET performance.

## Next gate

Run 80 performs the paired 10-seed comparison between a one-peer baseline and the three-peer-attempt mode. Its output must be inspected before drawing comparative conclusions. Mobility campaigns and overhead/latency analysis remain required.
