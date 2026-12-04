# Parallel work plan — MZCC completion and distributed-protocol comparison

Date: 2026-12-04

## Governance

Two workstreams proceed in parallel. Workstream A completes and freezes the current MZCC implementation and manuscript evidence. Workstream B develops the comparative study of distributed cooperative-caching protocols. Workstream B must not block Workstream A.

No exploratory simulation campaign, new protocol feature, or new optimization branch is authorized. A baseline implementation may be considered only after the literature audit proves it is both scientifically essential for the intended claim and reproducible under a fair common setup. The user must be informed before any such campaign is launched.

## Workstream A — complete the current MZCC version

1. Freeze the current selected code/configuration and record exact repository commit, NS-3.40 upstream commit, compiler/build options, and scripts.
2. Preserve the established distributed architecture: no coordinator, cluster head, elected leader, or central cache authority. OLSR MPRs are routing relays only.
3. Retain only mechanisms supported by current evidence. E36 temporal aggregation has no measured gain; E37 holder-priority has no demonstrated benefit; E38 shows scenario-dependent DZAR value; E40 supports retaining the symmetric-neighbor eligibility filter.
4. Consolidate E32/E36/E37/E38/E40 raw artifacts, analysis scripts, parameter tables, paired confidence intervals, and limitations.
5. Finish the manuscript using claims bounded by the available evidence. Do not claim that MZCC-1H outperforms MZCC-TR as an architecture unless a valid direct matched architecture dataset exists.
6. Perform one final code/reproducibility audit and freeze the release candidate.

## Workstream B — literature and comparative study

### Initial reference set to verify from original publications

| Reference | Verified bibliographic identity | Comparative role |
|---|---|---|
| COOP | Du & Gupta, “COOP – A cooperative caching service in MANETs”, ICAS/ICNS 2005; extended journal work “Improving on-demand data access efficiency in MANETs with cooperative caching” | Cache resolution, cooperation zones, historical profiles, hop-by-hop discovery, duplicate-aware cache management |
| COACS | Artail et al., “COACS: A Cooperative and Adaptive Caching System for MANETs”, IEEE Transactions on Mobile Computing, 2008 | Query-directory-based discovery and adaptive cooperative cache system |
| Cross-layer interception/redirection | González-Cañete, Casilari & Triviño-Cabrera, “A cross layer interception and redirection cooperative caching scheme for MANETs”, EURASIP JWCN, 2012 | Piggybacking cache-location information in route discovery and request redirection |
| COPN | Preetha & Jacob, “Cooperative caching architecture for mobile ad hoc networks”, IJICT 11(3), 2017, DOI 10.1504/IJICT.2017.086829 | Zone-based cache discovery and cache replacement |
| ACCS | Saleh, “An Adaptive Cooperative Caching Strategy (ACCS) for Mobile Ad Hoc Networks”, Knowledge-Based Systems 120, 2017, DOI 10.1016/j.knosys.2017.01.005 | Adaptive cache management, prefetching and cluster/routing information |
| CCD | Alshahrani et al., “Collaborative caching discovery management in mobile ad hoc networks environments”, PeerJ Computer Science 9:e1320, 2023, DOI 10.7717/peerj-cs.1320 | Distributed indexing, query classification, service-provider-guided discovery |
| ACC for VANETs | “An Adaptive Cooperative Caching Strategy for Vehicular Networks”, IEEE Transactions on Mobile Computing, 2024, DOI 10.1109/TMC.2024.3367543 | Recent adjacent vehicular-network baseline/context; not a direct MANET-equivalent without adaptation |

These are seed references, not a claim that every one is a valid directly comparable distributed baseline. The first-pass evidence matrix is in [COMPARATIVE_PROTOCOL_MATRIX.md](COMPARATIVE_PROTOCOL_MATRIX.md). Important correction: CCD explicitly uses cluster heads to coordinate cross-cluster requests, so it is cluster-based/hybrid rather than a flat no-coordinator design. CLIR (2012) is a particularly close mechanism-level competitor because it piggybacks cache requests in AODV route discovery and maintains TTL-aware redirection metadata. Verify author metadata, algorithm details, routing assumptions, cache policy, mobility model, simulator, and parameter availability from original full texts before treating any protocol as a directly reproducible baseline.

### Literature matrix (10–15 works)

Expand the seed list to 10–15 primary studies by backward/forward citation tracing from COOP, COACS, COPN, ACCS, CCD and recent surveys. Include only papers whose full bibliographic identity and algorithm can be checked. For each work record: network type (MANET/VANET/DTN/ICN), architecture (fully distributed/cluster-based/directory-assisted/hybrid), discovery method, control dissemination, routing dependency, cache placement/replacement, freshness/consistency, mobility treatment, simulator/testbed, workload, metrics, strengths, limitations, and reproducibility status.

### Fair comparison taxonomy

Separate three comparison classes:

1. **Directly reproducible baselines:** source code or sufficiently complete algorithm and parameters are available; can be implemented in NS-3.40 without changing the algorithm's essential behavior.
2. **Mechanism-level comparisons:** original algorithm is clear, but simulator, routing, or workload assumptions differ; compare architecture and mechanisms, not raw numeric performance.
3. **Contextual/adjacent work:** VANET, DTN, NDN, cluster-based, or directory-assisted systems that inform the state of the art but are not fair direct baselines for the current MZCC MANET setup.

Do not compare published latency numbers from different simulators or workloads as if they were a common benchmark. Do not label a protocol fully distributed if it relies on a directory, cluster head, or administrative cluster.

### Comparison dimensions

- Architecture and degree of decentralization.
- Cache discovery: broadcast/flooding, hop-by-hop, directory/index, zone-based, HELLO/ZCDI metadata, or service-provider guidance.
- Holder selection and link-awareness.
- Metadata freshness, invalidation and consistency.
- Cache placement, replication and replacement.
- Mobility resilience and stale-holder behavior.
- End-to-end packet-backed RTT, response ratio, timeout ratio, cache hit ratio, control overhead and discovery delay.
- Implementation availability and reproducibility.

### MZCC positioning to test, not assume

The evidence-supported candidate contribution is a distributed cache-discovery/cooperation design using bounded one-hop HELLO/ZCDI metadata and a DZAR holder-selection path constrained by current symmetric-neighbor eligibility. E40 supports the value of the symmetric-neighbor filter within the tested setup. E38 indicates that the overall benefit of enabling DZAR is mobility-dependent. E36 and E37 do not support performance-gain claims for temporal aggregation or holder-priority.

Do not claim novelty or superiority until the literature matrix demonstrates the precise gap and the evidence supports it.

## Parallel schedule and deliverables

| Workstream A — current version | Workstream B — comparative study |
|---|---|
| Freeze source and configuration | Verify original papers and metadata |
| Audit code and reproduce existing analyses | Build 10–15-paper evidence matrix |
| Consolidate E32/E36/E37/E38/E40 | Classify direct vs mechanism vs contextual comparisons |
| Draft architecture/method/results sections | Draft related-work and comparative-discussion sections |
| Release candidate and reproducibility appendix | Decide whether any direct baseline is truly essential |

## Stop rule

Finish the current version regardless of whether a new baseline is feasible. Only if the literature audit identifies a material claim gap that cannot be handled honestly as a limitation should a minimal baseline implementation be proposed. No new run is started automatically. The comparison workstream is initially documentary and analytical, not a new simulation campaign.