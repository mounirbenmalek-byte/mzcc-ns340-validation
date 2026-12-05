# MZCC finalization status — 2026-12-04

## Project closure decision

The project is now in finalization mode. Do not create new exploratory experiments, variants, or optimization branches. Do not launch E39 as currently defined. Only fix a defect that invalidates an already archived result or a reproducibility problem that blocks the manuscript.

## Fixed architecture and scope

- MZCC-TR is fully distributed: no Zone Coordinator, cluster head, elected leader, or central cache authority.
- OLSR provides routing and neighbor/link discovery; OLSR MPRs are routing relays only.
- HELLO/ZCDI distributes bounded one-hop cache/demand metadata.
- NS-3.40 is the only simulator version.
- The private historical MZCC repository remains untouched; this public validation repository is the reproducibility snapshot.

## Evidence inventory and decisions

### E32 matched pilot — run 47205720378

- Successful 10-seed paired pilot, S1 only, 90 s simulation, 50 nodes.
- Compares E21 (DZAR without link-aware candidate filter) with E32 (link-aware symmetric-neighbor filter).
- Mean end-to-end RTT: E21 715.466 ms; E32 688.391 ms; paired difference E32−E21 = −27.075 ms, 95% CI [−46.523, −7.626].
- Responses, timeouts and overhead did not show a statistically clear difference; hit-ratio estimate was slightly lower for E32 in this pilot.
- Treat as preliminary S1 evidence; E40 is the broader final evidence.

### E36 — ZCDI temporal aggregation, run 47322407537

- Successful workflow and archived 60 CSV + 60 FlowMonitor traces.
- TEMPORAL and LATEST summary metrics are exactly identical in S1/S2/S3: no measured RTT, response, timeout, hit-ratio, staleness, or overhead change.
- Decision: do not claim a performance contribution from temporal aggregation. Keep it out of the core novelty claim unless a code-level explanation already exists in the manuscript.

### E37 — local-holder advertisement priority, run 47339721284

- Successful workflow and archived 60 CSV + 60 FlowMonitor traces.
- Paired RTT changes (HOLDER_PRIORITY − BASELINE): S1 +12.594 ms [−1.563, 26.752]; S2 +12.772 ms [−0.509, 26.053]; S3 +5.159 ms [−5.926, 16.244].
- No demonstrated latency improvement; hit ratio decreases slightly in all three scenarios.
- Decision: reject holder-priority as a claimed improvement; retain baseline Top-K ordering.

### E38 — MZCC-1H without DZAR vs link-aware DZAR, run 47390340854

- Successful campaign; 60 CSV + 60 FlowMonitor traces; analysis completed.
- Paired RTT difference (MZCC-1H without DZAR minus DZAR): S1 +13.761 ms [0.895, 26.627]; S2 +6.660 ms [−7.418, 20.738]; S3 −7.010 ms [−19.144, 5.124].
- No-DZAR passes the response, timeout, hit-ratio and overhead screening gates, but fails the predeclared 10 ms RTT non-inferiority screen in S1.
- Decision: DZAR's benefit is mobility-dependent; do not claim universal superiority of DZAR or no-DZAR.

### E40 — DZAR symmetric-neighbor filter ablation, archived run 47406342295

- NS-3.40 compilation, HELLO/ZCDI smoke test and all 60 simulations completed successfully.
- The workflow marked the run failed only because the analyzer's filename glob was wrong. The archived artifact was recovered and all 60 CSVs plus 60 FlowMonitor XML traces were validated against the frozen parameters.
- The corrected analyzer was run against the archived artifact; results are recorded in E40_RESULTS.md.
- Filter ON (current symmetric OLSR neighbor required) lowers mean packet-backed RTT relative to filter OFF by: S1 25.414 ms [10.315, 40.513]; S2 18.575 ms [3.886, 33.265]; S3 25.894 ms [18.031, 33.757].
- Targeted-response rate is higher and grace-fallback rate lower with filter ON in all three scenarios. S3 also shows a significant response-count, timeout and hit-ratio benefit. Control overhead difference is negligible in practical terms.
- Decision: retain the symmetric-neighbor eligibility filter for DZAR. No more E40 simulations are needed.

## E39 scope correction

The E39 branch draft incorrectly described MZCC-TR as coordinator-based. This conflicts with the fixed project architecture. The existing E39 code compares MZCC_LRU with MZCC_1H policy modes; it is not a centralized-vs-distributed architecture comparison. E39 has not been executed and is not authorized under the closure decision. Do not make architecture-superiority claims from it.

## Final manuscript positioning

Use a conservative, evidence-aligned contribution statement: a link-aware DZAR holder-selection mechanism integrated with the distributed MZCC/OLSR HELLO-ZCDI environment, evaluated using packet-backed UDP RTT across three mobility scenarios and paired seeds.

Report E36 and E37 as negative/neutral ablations, E38 as scenario-dependent evidence on the presence of DZAR, and E40 as the strongest positive result for symmetric-neighbor filtering. Keep E32 as preliminary supporting evidence.

Do not claim that the complete MZCC-1H architecture outperforms MZCC-TR unless a valid direct matched baseline dataset already exists. E39 is not such a dataset.

## Parallel execution decision — current version + comparative study

The work now proceeds on two parallel workstreams: (A) complete, freeze and document the current MZCC version; (B) conduct a literature-based comparison of distributed cooperative-caching protocols. Workstream B does not block Workstream A. The initial comparison is documentary and analytical; no new simulation campaign is authorized automatically. The protocol list, classification rules, comparison dimensions, and stop rule are defined in [COMPARATIVE_STUDY_PLAN.md](COMPARATIVE_STUDY_PLAN.md).

## Remaining finalization tasks — no new simulation campaign

1. Freeze the selected implementation/configuration and tag the exact source commit plus NS-3.40 upstream commit.
2. Audit the final code for stale coordinator/election code paths and describe only the paths actually disabled or used.
3. Consolidate the archived CSVs, FlowMonitor traces, analyzer versions and parameter tables in a reproducibility appendix.
4. Write the manuscript: problem, related work, distributed architecture, HELLO/ZCDI and link-aware DZAR design, experimental methodology, E32/E36/E37/E38/E40 results, limitations, conclusion.
5. Perform one editorial/reproducibility review. No new performance experiment unless an already reported claim is invalidated.

## Known automation note

A duplicate E40 workflow run (47422415873) was triggered by the analyzer correction. It has now completed successfully end-to-end: NS-3.40 build, HELLO/ZCDI smoke test, all 60 matched simulations, paired analysis, and artifact upload. Its artifact `e40-dzar-link-filter-s1-s2-s3-seeds-1-10` (artifact ID 15894446655, 18,497,433 bytes) is available and unexpired. Use this successful run as the clean reproducibility record, alongside the previously recovered raw dataset from run 47406342295. The E40 workflow is now manual-only.

### Duplicate E40 workflow run — run 47422415873

- The automatically triggered duplicate E40 workflow has now completed successfully (2026-12-04 21:58 UTC). It is redundant and is not required for the final evidence set. The authoritative E40 analysis remains based on the archived, validated 60-run dataset from run 47406342295 and its corrected analyzer.
