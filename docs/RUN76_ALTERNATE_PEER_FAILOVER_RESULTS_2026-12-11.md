# Run 76 — alternate-peer failover acceptance results

Date: 2026-12-11  
Workflow: Public NS-3.40 bounded validation  
Run: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48847190492  
Source branch: `experiment/alternate-peer-failover`

## Outcome

Run 76 completed successfully. The workflow passed the ZCDI codec tests, request trace validator unit tests, patcher/staging syntax checks, ns-3.40 build, native OLSR HELLO/ZCDI serialization check, packet-backed MZCC-1H smoke, and selected-peer failure/alternate-peer failover acceptance step.

## Alternate-peer scenario (STATIC, seed 1)

Parameters: 50 nodes; 100 m × 100 m area; 250 m nominal radio range; 90 s simulation; 15 s warm-up; 0.2 requests/s/node; catalog 10; cache size 5; 2 KiB object; 800-byte segments; packet mode; native ZCDI; single responder; selected-peer response suppression enabled; all-peer suppression disabled.

| Metric | Run 76 |
|---|---:|
| Structurally validated trace rows | 3,494 |
| Request transactions | 428 |
| Terminal events | 428 |
| Runtime nodes started/stopped | 50 / 50 |
| Coordinator events | 0 |
| Injected selected-peer response drops | 390 |
| Peer request attempts | 1,248 |
| Transactions with alternate-peer retry | 387 |
| Successful peer deliveries associated with retry transactions | 385 |
| Origin fallback requests | 41 |
| Total peer deliveries | 385 |
| Total origin deliveries | 41 |
| Total checksum-validated deliveries | 426 |
| Total success rate | 99.53% |

Calculation: (385 + 41) / 428 = 99.5327%.

The workflow gate passed: positive selected-peer drops, positive alternate retry count, positive alternate-peer delivery count, and total checksum-validated success ≥95%.

## Interpretation and limitations

This is a positive single-seed controlled-topology acceptance witness that the implementation can recover from a suppressed first selected peer by reaching another advertised holder, while retaining origin fallback. It does not establish a general MANET reliability guarantee, nor does it quantify statistical confidence or performance across mobility conditions.

The main S1 packet-backed smoke in the same run is a separate baseline observation and must not be conflated with the STATIC failover acceptance result. The artifact summary for that baseline reports 1,645 transactions: 892 peer deliveries, 103 origin deliveries, 610 failed timeouts, and 40 cancelled. That baseline is not the failover test.

## Evidence packaging correction

The initial Run 76 artifact uploaded the S1 packet smoke folder but omitted the `mzcc-peer-failover-smoke` folder, despite the failover acceptance step passing. Run logs preserve the exact printed acceptance metrics above. A follow-up workflow commit adds the failover folder to the artifact upload paths so the per-node CSV traces, merged trace, summary CSV, and FlowMonitor XML can be independently inspected.

## Next validation

1. Inspect the complete Run 77 artifact including the failover scenario files.
2. Repeat the controlled failover test across multiple seeds, preserving identical topology and parameters.
3. Add S1/S2/S3 selected-peer suppression campaigns, reporting mobility reachability separately.
4. Compare baseline single-peer selection against sequential alternate-peer retry using paired seeds.
5. Measure added control/traffic overhead and latency, not only delivery success.
6. Keep the experiment branch isolated; do not merge or claim publication readiness before multi-seed and mobility evidence is reviewed.
