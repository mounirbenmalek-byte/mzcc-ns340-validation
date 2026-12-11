# Run 71/72 origin-fallback failure analysis

Date: 2026-12-11  
Repository: `mounirbenmalek-byte/mzcc-ns340-validation`  
Branch: `feature/peer-response-fault-injection`  
Commit under test: `97ba9bd0a22fc54b07c0c8165ff16703f425408f`  
Evidence source: GitHub Actions artifacts 16542149649 (Run 71) and 16543253812 (Run 72).

## 1. Reproducible CI outcome

Both runs compiled ns-3.40 and MZCC successfully, passed the standalone ZCDI codec tests, request-trace validator tests, script syntax checks, native OLSR HELLO/ZCDI smoke test, and the baseline packet-backed MZCC-1H scenario. Both failed only at the forced peer-response suppression / origin-fallback acceptance step.

Run 72 (seed 1, 50 nodes, S1 mobility, 90 s, 15 s warm-up, 2 KiB objects, 800-byte segments, packet mode, native ZCDI):

| Measure | Result |
|---|---:|
| Request traces | 8,534 rows |
| Distinct request transactions | 1,607 |
| Trace validator | PASS (structural only) |
| Runtime nodes started/stopped | 50 / 50 |
| Coordinator events | 0 |
| Injected peer-response drops | 17,259 |
| Peer requests | 1,607 |
| Origin fallback requests | 1,607 |
| Checksum-validated origin deliveries | 1,491 |
| Failed timeouts | 110 |
| Cancelled | 6 |
| Peer deliveries | 0 |
| Origin fallback success rate | 92.78% |

The 95% gate therefore failed correctly. Do not relabel this run as passing.

## 2. FlowMonitor correlation

The simulation assigns addresses sequentially from `10.1.1.0/24`; node 0 is `10.1.1.1`, so node i maps to `10.1.1.(i+1)`.

The request-direction UDP flow (client node to origin `10.1.1.1:9999`) shows severe loss for a small group of nodes. These observations correlate with the per-node failed-timeout counts:

| Node | Client IP | Failed timeouts | Request packets TX | RX at origin | FlowMonitor lost |
|---:|---|---:|---:|---:|---:|
| 47 | 10.1.1.48 | 37 | 121 | 4 | 106 |
| 33 | 10.1.1.34 | 14 | 70 | 21 | 44 |
| 1 | 10.1.1.2 | 13 | 83 | 30 | 48 |
| 3 | 10.1.1.4 | 13 | 90 | 42 | 45 |
| 4 | 10.1.1.5 | 10 | 77 | 35 | 41 |
| 26 | 10.1.1.27 | 7 | 81 | 50 | 30 |
| 30 | 10.1.1.31 | 7 | 65 | 28 | 17 |
| 36 | 10.1.1.37 | 7 | 65 | 43 | 22 |

The FlowMonitor loss counts and trace timeout counts are not expected to be identical: FlowMonitor counts IP packets (including retries and response segments), while the application trace counts request transactions. They are correlated evidence, not a one-to-one mapping.

## 3. Interpretation

The bounded retry patch sends up to three origin requests, 750 ms apart, inside a 4-second transaction deadline. Run 72 confirms that every peer-attempted transaction entered the origin-fallback path. However, repeated unicast attempts cannot recover when the route from a requester to the origin is unavailable or severely lossy during the attempt window.

The strongest observed signal is the client-to-origin request direction: for node 47, only 4 of 121 UDP request packets were received at the origin, with 106 marked lost; node 33 shows 21 received of 70, with 44 lost. This supports a route/reachability failure hypothesis for a significant share of failed requests. It does not, by itself, prove that OLSR is the sole cause; mobility, topology partitions, queueing, MAC contention, and route convergence remain possible contributors.

The existing forced-suppression scenario deliberately disables **all** cache-peer responses. It therefore tests origin-only fallback under MANET mobility, not reliable cooperative inter-cache failover. A 95% all-request success threshold is not scientifically justified for this topology until reachability is controlled or measured.

## 4. Required next experiment design

Do not weaken the 95% threshold simply to turn CI green. Split the evidence into distinct tests:

1. **Origin-only fallback control:** use a controlled connected topology (or a static, verified-connected scenario) and retain the 95% checksum-validated delivery gate. Record request receipt at the origin and response receipt at the requester.
2. **S1 mobility reachability characterization:** retain the current all-peer-suppression test as a stress measurement. Report success, timeout, and origin-reachability rates separately; do not demand 95% when the origin path is absent.
3. **Cooperative peer failover:** add test-only selective suppression of the selected peer, not all peers. Keep other valid holders eligible and implement/verify sequential alternate-peer attempts before origin fallback. This is the test aligned with the central Reliable Cooperative Inter-cache Delivery contribution.
4. **Request-level telemetry:** distinguish `peer_attempt_sent`, `peer_response_received`, `origin_request_sent`, `origin_request_received`, `origin_response_received`, `peer_retry_sent`, and terminal state, with requester identity preserved so sender and origin events can be correlated.
5. **Multi-seed validation:** only after the above deterministic controls are correct, run paired seeds and mobility variants.

## 5. Release boundary

- The source build and baseline packet-backed smoke test pass on this commit.
- The all-peer-suppression origin-only fallback acceptance test fails the 95% threshold (92.78%).
- The current test does not yet demonstrate alternate-peer retry after a selected peer fails.
- PR #12 must remain Draft and unmerged. No release tag or publication-readiness claim is justified.

Artifact 16543253812 SHA-256: `dcc7f50546ac27b19f76dc592909f80a664c06381c2da4c782a29dd1f43294f2`.
