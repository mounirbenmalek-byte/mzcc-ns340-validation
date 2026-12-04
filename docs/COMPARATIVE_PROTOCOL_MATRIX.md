# Comparative matrix — distributed cooperative caching protocols

Status: first-pass literature audit, 2026-12-04. This is an evidence map, not a claim of a completed 10–15-paper systematic review. Classifications below are limited to features explicitly supported by the cited original publications/abstracts. Unknown means full-text inspection is still required.

## 1. Protocol-level comparison

| Protocol / source | Network and architecture | Discovery / metadata mechanism | Routing and cache mechanisms | Relevance to MZCC |
|---|---|---|---|---|
| COOP — Du & Gupta, ICAS-ICNS 2005; extended study in Computer Networks 2008 | MANET; node-level cooperation. Do not classify as coordinator-based from available source. | Adaptive flooding plus per-node Recent Request Table (RRT); one-hop HELLO messages update neighbor list; RRT entries expire using document TTL statistics. | Nodes cache and serve peer requests; primary/secondary replicas managed using separate LRU lists. | Strong historical distributed-cache discovery baseline. It already uses HELLO and local request-location state, so MZCC novelty cannot be stated as merely “HELLO-assisted discovery”. |
| COACS — Artail et al., IEEE Transactions on Mobile Computing 7(8), 2008, pp. 961–977 | MANET; query-directory-based cooperative caching. Directory/role organization must be described precisely from the original paper; not assume flat fully distributed. | Queries are cached as indices to data stored by nodes that previously requested them; discovery through query directory. | Database-query caching, analytical bounds for query caching nodes, network traffic and bandwidth; NS-2 evaluation. | Important information/directory-based competitor; directly relevant to ZCDI/indexing distinction. |
| CLIR — González-Cañete, Casilari & Triviño-Cabrera, EURASIP JWCN 2012, article 63 | MANET; local cache at each node; cross-layer use of routing discovery. | Document requests piggybacked in AODV RREQ; RREP identifies a cache holder; per-node redirection cache stores requester/responder, hop distance and TTL. | Interception and redirection; bounded redirection-cache management, TTL-aware entries, error feedback on stale redirection. | Very important closest mechanism-level competitor: cross-layer cache discovery, routing-control piggybacking and stale-holder management. Compare directly in related work. |
| COPN — Preetha & Jacob, IJICT 11(3), 2017, pp. 334–351 | MANET; zone-based approach. Exact role/coordination model requires full-text verification. | Zone-based cache discovery explicitly targets lower discovery-message overhead. | New cache-replacement policy aims to increase hit ratio. | Relevant zone-based discovery baseline; verify exact topology assumptions and cache replacement before coding. |
| ACCS — Saleh, Knowledge-Based Systems 120, 2017, pp. 133–172 | MANET; adaptive cooperative caching. Cluster/role assumptions and exact coordination must be extracted from full text. | Adaptive cooperation and prefetching; exact discovery/index dissemination details require full-text verification. | Cache management under mobility, updates, bandwidth and resource constraints. | Useful adaptive-cache reference; not yet a confirmed direct discovery baseline. |
| CCD — Alshahrani et al., PeerJ Computer Science 9:e1320, 2023 | MANET; explicitly cluster-based with cluster heads (CHs). Each node shares cache information with its CH and nodes in the same cluster. | Distributed indexing and request classification; local RPT lookup, then CH coordination and redirection to source/neighbor cluster for misses. | Priority/normal requests; service-provider-based discovery. Reports comparison against COACS. | Recent and relevant, but it is not a flat fully decentralized architecture. Must be labelled cluster-based/hybrid, not equivalent to MZCC's no-coordinator architecture. |
| ACC — Jin, Song & Jia, IEEE Transactions on Mobile Computing 23(10), 2024, pp. 9502–9517 | Vehicular edge network with vehicles and roadside units; adjacent VANET/edge context, not a direct MANET equivalent. | Adaptive caching decisions using MCK and MMWDS optimization; topology changes explicitly considered. | Greedy algorithms for caching decisions; evaluates hit rate, delay and communication overhead. | Recent high-quality adjacent work for mobility-aware cooperative caching; use for context and carefully qualified mechanism comparison, not an apples-to-apples baseline. |

## 2. Key correction to the novelty argument

Do not claim that MZCC is the first cooperative MANET cache system to use HELLO, local cache metadata, cross-layer routing information, or holder discovery. COOP already uses one-hop HELLO and an RRT; CLIR embeds document requests in AODV route discovery and manages redirection metadata with TTL; COACS uses query directories; CCD uses distributed indexing but relies on cluster heads.

The defensible novelty hypothesis to test against these papers is narrower and more specific: MZCC's use of OLSR-native HELLO/ZCDI one-hop cache/demand metadata combined with a DZAR holder-targeting decision constrained by current symmetric-neighbor eligibility, with packet-backed UDP response measurements under mobility. The E40 results support the value of the symmetric-neighbor eligibility filter in the tested environment; E38 shows that the overall DZAR-vs-no-DZAR effect is mobility-dependent.

## 3. Fairness and evidence rules

- Published numerical results from COOP/COACS/CLIR/COPN/ACCS/CCD/ACC must not be plotted against MZCC NS-3.40 RTT as direct matched measurements. Their simulators, routing, topology, workload, object sizes, cache sizes, mobility and metric definitions differ.
- Use a feature/architecture comparison table for all studies, with exact citations and explicit unknowns.
- Promote a paper to a direct simulation baseline only if the original algorithm can be reproduced faithfully and the adaptation does not change its defining mechanism.
- If source code is unavailable, document that fact and classify the comparison as mechanism-level. Do not fabricate a baseline or implement a superficial substitute.
- Distinguish flat distributed, information/directory-based, zone-based, cluster-based, and vehicular edge/RSU systems. “Distributed indexing” does not imply “no coordinator”: CCD explicitly includes CH coordination.
- Report MZCC results as measured under its own common setup. Keep comparative literature performance as author-reported context, with the original paper's environment stated.

## 4. Next literature-audit tasks

1. Retrieve and inspect the full COOP, COACS, COPN, ACCS and CCD papers; capture exact algorithms, routing protocols, mobility models, workloads, cache policy and metrics.
2. Add 3–8 additional primary MANET cooperative caching papers by citation chaining from COOP/COACS/CLIR and COPN/CCD, yielding a verified 10–15-study matrix.
3. Record implementation availability and reproducibility status for each candidate.
4. Select at most two mechanism-level anchor protocols for deeper algorithmic comparison. Do not authorize simulations yet.
5. Add a limitations paragraph explaining why published numerical values are not directly comparable across studies.

## 5. Sources verified in this first pass

1. Du & Gupta, “COOP – A cooperative caching service in MANETs,” ICAS-ICNS 2005, DOI 10.1109/ICAS-ICNS.2005.37; extended journal study: “Improving on-demand data access efficiency in MANETs with cooperative caching,” Computer Networks (2008).
2. Artail et al., “COACS: A Cooperative and Adaptive Caching System for MANETs,” IEEE Transactions on Mobile Computing, 7(8), 961–977 (2008).
3. González-Cañete et al., “A cross layer interception and redirection cooperative caching scheme for MANETs,” EURASIP Journal on Wireless Communications and Networking, 2012:63, DOI 10.1186/1687-1499-2012-63.
4. Preetha & Jacob, “Cooperative caching architecture for mobile ad hoc networks,” International Journal of Information and Communication Technology, 11(3), 334–351 (2017), DOI 10.1504/IJICT.2017.086829.
5. Saleh, “An Adaptive Cooperative Caching Strategy (ACCS) for Mobile Ad Hoc Networks,” Knowledge-Based Systems, 120, 133–172 (2017), DOI 10.1016/j.knosys.2017.01.005.
6. Alshahrani et al., “Collaborative caching discovery management in mobile ad hoc networks environments,” PeerJ Computer Science, 9:e1320 (2023), DOI 10.7717/peerj-cs.1320.
7. Jin, Song & Jia, “An Adaptive Cooperative Caching Strategy for Vehicular Networks,” IEEE Transactions on Mobile Computing, 23(10), 9502–9517 (2024), DOI 10.1109/TMC.2024.3367543.