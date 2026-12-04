# E40 results — DZAR symmetric-neighbor filter ablation

## Dataset and execution

Original E40 workflow run: 47406342295. NS-3.40 build, native OLSR HELLO/ZCDI smoke test, and all 60 simulations completed successfully. The workflow was marked failed only because the analyzer's CSV glob expected `E19_MZCC_DZAR_seed...` / `E32_MZCC_DZAR_LINK_AWARE_seed...`, while the simulator actually writes `E19_seed...` / `E32_seed...`. The artifact was retained.

Artifact 15883983567 was inspected: 60 one-row CSV summaries and 60 FlowMonitor XML traces. Every CSV was validated against its expected scenario, seed, experiment, policy and frozen parameter set. The corrected analyzer was run against the downloaded artifact and passed.

## Primary outcome: packet-backed UDP mean response RTT

Delta is Filter OFF minus Filter ON; negative favors OFF. Positive favors ON.

| Scenario | Filter OFF (ms) | Filter ON (ms) | OFF − ON (95% CI) |
|---|---:|---:|---:|
| S1 | 487.396 | 461.982 | +25.414 [10.315, 40.513] |
| S2 | 516.524 | 497.949 | +18.575 [3.886, 33.265] |
| S3 | 512.448 | 486.554 | +25.894 [18.031, 33.757] |

The symmetric-neighbor filter (ON) reduces mean response RTT in all three mobility scenarios; all paired 95% confidence intervals for OFF−ON are strictly positive.

## Delivery and cache outcomes

- S1: ON averages 20.1 more packet responses per seed; paired CI for OFF−ON is [-40.385, 0.185], so the difference is inconclusive.
- S2: ON averages 6.8 more packet responses per seed; paired CI is [-43.279, 29.679], inconclusive.
- S3: ON averages 20.5 more packet responses per seed; paired CI is [-40.776, -0.224], favoring ON.
- S3 packet timeouts are lower with ON by 59.8 per seed on average (OFF−ON 95% CI [15.606, 103.994]).
- S3 global hit ratio is higher with ON by about 0.00987 (OFF−ON 95% CI [-0.01756, -0.00219]).
- Control overhead differences are very small (around 0.002–0.037 bps per node by scenario) and not practically large, though the paired CI in S1 is slightly positive for OFF.

## Mechanism diagnostics

Targeted response / targeted request rates:

| Scenario | Filter OFF | Filter ON |
|---|---:|---:|
| S1 | 30.16% | 39.13% |
| S2 | 26.47% | 29.91% |
| S3 | 23.49% | 32.24% |

Grace-fallback / targeted-request rates:

| Scenario | Filter OFF | Filter ON |
|---|---:|---:|
| S1 | 95.35% | 93.17% |
| S2 | 97.39% | 96.70% |
| S3 | 97.10% | 94.94% |

Filter ON produces more targeted responses per targeted request and fewer grace fallbacks in every scenario. Its targeted-response RTT is also lower in every scenario. This is consistent with filtering out non-symmetric neighbor candidates that are less likely to deliver a timely response.

## Decision

Retain the symmetric-neighbor eligibility filter for DZAR. Do not pursue a filter-off variant: the ON configuration is faster across S1/S2/S3, improves the targeted response rate in all scenarios, and has favorable delivery indicators in S3 without a material control-overhead penalty.

**E40 is considered scientifically complete from the archived raw dataset.** The workflow's failure was an analyzer filename-pattern defect, not a simulation or compilation failure. No additional E40 simulation campaign is required. This is a mechanism decision only; it does not reverse the E38 finding that DZAR's benefit versus no-DZAR was scenario-dependent.