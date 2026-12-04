# E39 protocol — MZCC-TR vs MZCC-1H

## Objective

Test whether the fully distributed one-hop MZCC architecture improves end-to-end service performance over the legacy coordinator-based MZCC architecture under matched NS-3.40 packet-level conditions.

## Operational definitions

- **MZCC-TR:** legacy coordinator-based MZCC represented by `POLICY_MZCC_LRU`. Each zone elects a coordinator; the coordinator aggregates zone demand/holder information.
- **MZCC-1H:** fully distributed `POLICY_MZCC_1H`. Nodes advertise local Top-K ZCDI through native OLSR HELLO; no zone coordinator is elected for this policy.

The comparison does not modify the private historical MZCC-TR repository. The public validation branch contains the controlled NS-3.40 experiment harness only.

## Matched design

- NS-3.40 only; pristine upstream checkout plus the repository's pinned OLSR HELLO/ZCDI patch.
- 50 nodes; S1/S2/S3 mobility presets.
- 10 paired seeds per mobility scenario (seeds 1–10).
- 180 s simulation, 60 s warm-up.
- Cache capacity 10; catalogue 1,000; object size 8 KiB.
- Request rate 1.0 request/s/node; Zipf beta 0.8.
- Top-K 20; alpha 0.4; sliding window W=30 s; theta=0.1.
- Native OLSR HELLO/ZCDI enabled; packet-backed UDP request/response measurement.
- Packet cooperation and single-responder selection enabled for both modes.
- DZAR, one-hop LFU, temporal ZCDI aggregation, adaptive grace and holder-priority disabled.

Total: 3 mobility scenarios × 10 seeds × 2 architectures = 60 simulations.

## Primary and secondary outcomes

Primary:
- Mean packet-backed UDP response RTT.
- Packet responses and packet timeouts.

Secondary:
- Global and zone hit ratios.
- Control overhead (including OLSR/ZCDI control cost).
- ZCDI staleness.
- Targeted, fallback-cache and origin response-path RTTs.

## Statistical method

For each scenario, pair MZCC-TR and MZCC-1H by identical seed. Report mean paired difference and two-sided 95% Student-t confidence interval (df=9). Do not pool mobility scenarios to hide scenario-specific regressions. Report all three scenarios separately.

## Validity gates

The analyzer requires exactly 60 unique summary CSV rows and 60 FlowMonitor XML traces, and checks the policy identity, experiment identity, seed, mobility and fixed parameters in every row. Any mismatch or missing trace invalidates the campaign; no partial dataset is accepted as a complete E39 result.

## Interpretation

A statistically significant RTT reduction is not sufficient by itself if packet responses decline, timeouts rise, or control overhead materially increases. No winner is declared by the script. Final selection requires reproducible paired evidence and a balanced assessment of latency, delivery, cache effectiveness and overhead.
