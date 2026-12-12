# Run 100 — repeated full validation and evidence integrity

Date: 2026-12-12 UTC  
Workflow: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48940439799  
Workflow commit: `51da031abec48a089a81417aad2d720d197f2ee9`  
Artifact: `public-ns340-smoke-evidence` (11,711,933 bytes)  
Downloaded artifact SHA-256: `983d87e4ae718376f4703ca92712840750e5523d6e54d932270c388b0186dbe0`

## Workflow outcome

Run 100 completed with conclusion SUCCESS. All steps passed:
- patcher and staging syntax validation;
- NS-3.40 fetch, configure and compilation with MZCC;
- native OLSR HELLO/ZCDI serialization;
- distributed packet-backed MZCC-1H acceptance;
- selected-peer failure and alternate-peer failover acceptance;
- paired 10-seed one-peer versus alternate-peer failover campaign;
- S1/S2/S3 selected-peer failover mobility campaign;
- evidence upload and curated snapshot.

## Artifact integrity and repeated summaries

The evidence archive was downloaded. ZIP integrity test returned no corrupt members. It contains 1,966 files (149,112,436 uncompressed bytes).

Paired campaign summary SHA-256:
`5febedaba1339ef558b6ac9e0e2359d12387b7d63568d2b82596892bea6f9795`

Mobility campaign summary SHA-256:
`db89469ac0e2bcdbd037571ed27fb39ced14d16cb18571845625fb8dffed0c53`

Both are byte-identical to the corresponding inspected summaries in Runs 91, 94 and 97. This is strong repeatability evidence for the same workflow and configuration, not independent replication under changed parameters.

## Paired STATIC campaign — 10 matched seeds

- Baseline one-peer: 4,194 transactions; pooled success 99.1416%; 4,163 origin fallback requests; 0 peer deliveries; mean latency 367.124 ms.
- Alternate-peer, up to three attempts: 4,201 transactions; pooled success 99.1193%; 389 origin fallback requests; 3,778 peer deliveries; mean latency 365.614 ms.
- Mean origin fallback difference (alternate-peer minus baseline): -377.4 requests per seed.
- Mean latency difference: -1.510 ms.
- Mean total overhead difference: 0 bps.

Interpretation: the tested STATIC setup shows substantially reduced origin fallback dependence and many peer deliveries with alternate-peer retry. The pooled success rate is marginally lower, not higher; do not claim an overall reliability improvement. Small mean latency and zero overhead differences alone do not establish statistically significant improvement.

## Mobility campaign — descriptive evidence

The repeated mobility summary is byte-identical to Runs 91, 94 and 97. It covers 15 runs across S1/S2/S3, five seeds per profile, and 6,437 requests. Pooled success is 97.35% (S1 97.762%, S2 97.623%, S3 96.878%). There is no matched one-peer mobility control group; therefore these results support descriptive recovery claims only, not comparative superiority under mobility.

## Release status

Run 100 is a further successful repetition of the configured CI campaign. The experimental CI workflow is repeatedly passing. Full scientific release remains pending:
1. byte-for-byte source lineage reconciliation against historical V61/F02B1 campaign sources;
2. complete inventory and collection of private Drive archives and the Windows-local project tree;
3. clean independent reproduction from a separately prepared environment;
4. final source/manuscript review and approved release decision.

Keep `main` unchanged until these gates close. This artifact is not a complete backup of every private/local project location.
