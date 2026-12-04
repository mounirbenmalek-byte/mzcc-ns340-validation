# E40 protocol — DZAR symmetric-neighbor filter ablation

## Research question

Does requiring a currently symmetric OLSR one-hop neighbor before targeting a ZCDI-advertised holder improve or harm end-to-end content delivery?

## Arms

- LINK_FILTER_OFF: E19, linkAwareDzar=0. DZAR may target a fresh ZCDI holder candidate even if the OLSR neighbor tuple is not currently symmetric.
- LINK_FILTER_ON: E32, linkAwareDzar=1. DZAR targets only a fresh candidate whose main address is currently listed as a symmetric OLSR neighbor.

Both arms retain the same candidate freshness TTL, native OLSR HELLO/ZCDI, packet transport, cache and traffic settings. Fixed grace is 150 ms; adaptive grace, temporal ZCDI aggregation, holder-priority and alternative ZCDI variants are disabled.

## Matched design

- NS-3.40 only; pristine upstream checkout plus pinned native HELLO/ZCDI patch.
- 50 nodes; mobility S1, S2 and S3.
- Paired seeds 1–10 in both arms.
- 180 s simulation; 60 s warm-up.
- Cache=10; catalogue=1000; object size=8 KiB.
- Request rate=1.0 request/s/node; Zipf beta=0.8.
- Top-K=20; alpha=0.4; W=30 s; theta=0.1.
- Single responder and packet cooperation enabled.
- Total: 3 scenarios × 10 seeds × 2 arms = 60 simulations.

## Outcomes

Primary: packet-backed UDP response RTT, completed responses, and timeouts.

Diagnostic: targeted requests, targeted responses, grace fallbacks, expired candidate rejections, non-symmetric candidate rejections, and targeted/fallback/origin response-path RTTs.

## Statistical analysis

Pair identical seeds within each mobility scenario. Report mean paired difference and two-sided 95% Student-t confidence interval (df=9). Do not pool scenarios. The analyzer fails closed unless all 60 CSV rows and all 60 FlowMonitor traces exist and each row matches its frozen parameter set.

## Decision rule

Do not remove the symmetric-link filter solely because it increases targeted attempts. Promote filter-off only if response RTT and delivery improve without material timeout or overhead regression. Retain filter-on if filter-off increases unreachable-target failures or degrades service. If intervals overlap materially, classify the result as inconclusive and do not promote either mode.

## Scope

E40 is a mechanism ablation, not a new MZCC architecture claim. The historical MZCC-TR repository remains untouched.