# E38 diagnostic — DZAR link-aware behavior

## Dataset integrity

E38 run 47390340854 completed successfully on 2026-12-04. The uploaded artifact contains 60 one-row CSV summaries and 60 FlowMonitor XML traces across S1/S2/S3, paired seeds 1–10. The analyzer completed and wrote e38_paired_summary.md and e38_acceptance.txt.

## Primary paired result: MZCC-1H minus link-aware DZAR

| Scenario | Mean RTT delta (ms) | 95% CI | Interpretation |
|---|---:|---:|---|
| S1 | +13.761 | [+0.895, +26.627] | DZAR faster; significant paired difference |
| S2 | +6.660 | [-7.418, +20.738] | Inconclusive |
| S3 | -7.010 | [-19.144, +5.124] | Inconclusive |

Positive delta means the no-DZAR MZCC-1H arm has a higher mean RTT than DZAR.

The no-DZAR arm passed the predeclared non-inferiority screens for responses, timeouts, hit ratio and overhead, but failed the 10 ms RTT non-inferiority screen because of S1. Do not claim that DZAR is universally superior: the effect is scenario-specific.

## DZAR path diagnostics

Aggregated across the ten seeds in each scenario:

| Scenario | Target attempts | Target responses | Target-response rate | Grace fallback / target attempts |
|---|---:|---:|---:|---:|
| S1 | 7,164 | 2,803 | 39.13% | 93.17% |
| S2 | 7,746 | 2,317 | 29.91% | 96.70% |
| S3 | 7,454 | 2,403 | 32.24% | 94.94% |

The fixed grace is 150 ms. The targeted-response RTT means are around 339–395 ms depending on scenario, while fallback-cache response RTT means are around 499–523 ms. Targeted responses may still arrive after discovery fallback starts; the first complete accepted response wins. Thus a grace timeout is not equivalent to a failed targeted response.

The candidate non-symmetric rejection counter is high, but it counts rejected candidate observations across requests, not unique candidate nodes. It must not be interpreted directly as a percentage of unreachable nodes. Candidate expiry and candidate eligibility require separate inspection.

## E37 cross-check

The E37 holder-priority campaign did not show a benefit. Holder-priority increased mean RTT by about 5–13 ms in each scenario, with confidence intervals crossing zero, and slightly reduced the hit ratio. Do not promote holder-priority as a fix based on current evidence.

## Next controlled experiment: E40

E40 isolates the link-aware symmetric-neighbor eligibility gate:

- E19: DZAR with linkAwareDzar=0.
- E32: DZAR with linkAwareDzar=1.
- Both use identical fixed grace=150 ms and the E38 traffic/cache/ZCDI settings.
- Three mobility scenarios, ten paired seeds, 60 simulations total.
- Primary outcomes: packet-backed UDP RTT, responses, timeouts.
- Diagnostics: targeted response rate, grace fallback rate, expired and non-symmetric candidate rejections.

This experiment determines whether the link-aware candidate filter is excluding useful holders or protecting against stale/unreachable holders. No change to the production candidate-selection logic should be promoted until E40's paired evidence is available.