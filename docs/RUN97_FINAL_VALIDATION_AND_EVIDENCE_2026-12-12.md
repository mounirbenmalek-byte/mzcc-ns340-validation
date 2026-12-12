# Run 97 — final repeated validation and inspected evidence

Date: 2026-12-12 (UTC)
Workflow: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48892933376
Workflow commit: `0b6c5455bac8bc0b04d13a00302baf902c017518`
NS-3.40 commit recorded in artifact: `4fdc985b5d5b800992e0ce87df7a727e32033794`
Artifact: `public-ns340-smoke-evidence`, 11,711,945 bytes
Downloaded artifact SHA-256: `897f5d88cec2b4e93db8fb5d87460d9d9262775d2af2d5edbebdcb61d167b353`

## Workflow outcome

Run 97 completed with conclusion SUCCESS. The completed workflow passed:
- standalone ZCDI codec tests;
- request-trace validator unit tests;
- patcher/staging syntax checks;
- NS-3.40 fetch, configure and compilation with MZCC;
- native OLSR HELLO/ZCDI serialization;
- distributed packet-backed MZCC-1H acceptance;
- selected-peer failure and alternate-peer failover acceptance;
- paired 10-seed one-peer versus alternate-peer failover campaign;
- S1/S2/S3 selected-peer failover mobility campaign;
- bounded evidence upload.

## Artifact integrity

The downloaded artifact ZIP contains 1,966 entries. ZIP integrity check returned no corrupt member (`testzip() == None`).

Paired campaign summary SHA-256:
`5febedaba1339ef558b6ac9e0e2359d12387b7d63568d2b82596892bea6f9795`

Mobility campaign summary SHA-256:
`db89469ac0e2bcdbd037571ed27fb39ced14d16cb18571845625fb8dffed0c53`

Both summary digests match the previously inspected Run 91 and Run 94 summaries byte-for-byte. This confirms repeatability of the same configured workflow outputs; it is not an independent variation of the experimental design.

## Paired STATIC campaign — 10 matched seeds

- Baseline one-peer: 4,194 transactions; pooled success 99.1416%; 4,163 origin fallback requests; 0 peer deliveries; mean latency 367.124 ms.
- Alternate-peer, up to three attempts: 4,201 transactions; pooled success 99.1193%; 389 origin fallback requests; 3,778 peer deliveries; mean latency 365.614 ms.
- Mean origin fallback difference (alternate-peer minus baseline): -377.4 requests per seed.
- Mean latency difference: -1.510 ms.
- Mean total overhead difference: 0 bps.

Interpretation: in this tested STATIC setup, alternate-peer retry substantially reduces origin fallback dependence and delivers many requests from peers. The pooled success rate is marginally lower, not higher; do not claim an overall reliability improvement. Mean latency and overhead differences are small and are not by themselves evidence of a statistically significant improvement. Use the paired per-seed data and statistical analysis when making inferential claims.

## Descriptive mobility campaign — 15 runs, 6,437 requests

| Profile | Runs | Requests | Peer deliveries | Origin deliveries | Failed timeouts | Cancelled | Pooled success |
|---|---:|---:|---:|---:|---:|---:|---:|
| S1 | 5 | 2,145 | 1,802 | 295 | 29 | 19 | 97.762% |
| S2 | 5 | 2,146 | 1,826 | 269 | 33 | 18 | 97.623% |
| S3 | 5 | 2,146 | 1,804 | 275 | 44 | 23 | 96.878% |
| Total | 15 | 6,437 | 5,432 | 839 | 106 | 60 | 97.35% |

The mobility campaign uses selected-peer response suppression and alternate-peer retries. It does not include a matched one-peer mobility control group. These data support descriptive statements about observed recovery behavior under the configured S1/S2/S3 conditions, not a causal claim that alternate-peer retry outperforms one-peer operation under mobility.

## Release status

The configured experimental workflow is now successfully completed and independently repeated as workflow runs 86, 91, 94 and 97, with Run 97's raw evidence downloaded and ZIP-checked. This closes the current CI validation campaign.

Remaining release gates are outside that workflow:
1. byte-for-byte source lineage reconciliation against historical V61/F02B1 campaign sources;
2. collection and inventory of private Drive archives and the Windows-local project tree;
3. a clean independent reproduction from a separately prepared environment;
4. final source/manuscript review and an approved release decision.

Keep `main` unchanged until those gates are closed. Do not describe the current evidence ZIP as a complete backup of all private/local project locations.
