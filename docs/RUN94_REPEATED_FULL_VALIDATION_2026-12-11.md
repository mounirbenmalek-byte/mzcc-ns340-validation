# Run 94 — repeated full validation and evidence integrity

Date: 2026-12-11  
Workflow: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48882544385  
Commit: `b37925900ca87d28fbd8efc14783591ed8d20da6`  
Artifact: `public-ns340-smoke-evidence` (11,711,948 bytes)  
Downloaded artifact SHA-256: `8ed6b36edace0b63b8d31a86390b7d4e9295bb044594a90d4f9f537ac8179b2d`

## CI result

Run 94 completed with conclusion SUCCESS. All workflow steps passed: standalone ZCDI codec tests, request-trace validator unit tests, patcher/staging syntax checks, ns-3.40 fetch/configure/build, native OLSR HELLO/ZCDI serialization, distributed packet-backed MZCC-1H acceptance, selected-peer failure and alternate-peer failover acceptance, paired 10-seed one-peer versus alternate-peer campaign, S1/S2/S3 mobility campaign, and evidence upload.

## Artifact integrity and repeatability

The downloaded artifact ZIP contains 1,966 entries and passed ZIP integrity testing (`testzip() == None`).

Run 94 paired campaign summary SHA-256:
`5febedaba1339ef558b6ac9e0e2359d12387b7d63568d2b82596892bea6f9795`

Run 94 mobility summary SHA-256:
`db89469ac0e2bcdbd037571ed27fb39ced14d16cb18571845625fb8dffed0c53`

Both summary digests are byte-identical to the inspected Run 91 summaries (and the mobility summary is also identical to Run 86). This is strong workflow/configuration repeatability evidence, but not an independent change of experiment configuration.

## Mobility results

| Profile | Runs | Requests | Delivery success | Failed timeouts | Cancelled |
|---|---:|---:|---:|---:|---:|
| S1 | 5 | 2,145 | 97.762% | 29 | 19 |
| S2 | 5 | 2,146 | 97.623% | 33 | 18 |
| S3 | 5 | 2,146 | 96.878% | 44 | 23 |
| Total | 15 | 6,437 | 97.35% | 106 | 60 |

The paired 10-seed summary is identical to Run 91 at the summary-file byte level. Its previously documented aggregate results remain: one-peer baseline success 99.1416%, alternate-peer three-attempt success 99.1193%, origin fallback requests 4,163 versus 389, and 3,778 alternate-peer deliveries. This supports reduced origin dependence in this tested STATIC setup, not a general reliability/latency improvement.

## Scientific interpretation and remaining release gates

Run 94 confirms a second successful repeat of the configured full validation workflow. The identical paired and mobility summary hashes across Runs 91 and 94 support reproducibility of those configured summary outputs.

The mobility campaign still has no matched one-peer mobility control group; it supports descriptive recovery claims only, not comparative superiority under mobility.

Final scientific release remains pending:
1. byte-for-byte source lineage reconciliation against historical V61/F02B1 campaign sources;
2. full collection of private Drive archives and the Windows-local working tree;
3. clean independent reproduction from a separately prepared environment;
4. final source and manuscript review.

Do not merge to `main` or claim a complete archival backup until these gates are closed.
