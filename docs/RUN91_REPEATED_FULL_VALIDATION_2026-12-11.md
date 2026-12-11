# Run 91 — repeated full validation and evidence integrity

Date: 2026-12-11  
Workflow: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48873077548  
Commit: `cc78de21efa6dc563b0e869c1c1cbc2ecc55850c`  
Artifact: `public-ns340-smoke-evidence` (11,711,938 bytes)  
Downloaded artifact SHA-256: `ecffd58eb9728323638ac07a7557a2a202d5c0f02a7cb1e40676a345f172cd17`

## CI result

Run 91 completed with conclusion SUCCESS. The job passed:
- standalone ZCDI codec tests;
- request-trace validator unit tests;
- patcher/staging Python syntax checks;
- ns-3.40 fetch and configure/build;
- native OLSR HELLO/ZCDI serialization;
- distributed packet-backed MZCC-1H acceptance;
- selected-peer failure and alternate-peer failover acceptance;
- paired 10-seed one-peer versus three-attempt campaign;
- S1/S2/S3 selected-peer failover mobility campaign;
- evidence artifact upload.

## Artifact integrity and repeatability

The artifact ZIP was downloaded and tested: no corrupt ZIP member was reported. It contains 1,966 entries across packet-smoke, peer-failover, paired-failover and mobility-failover evidence, plus ns-3.40 configure/build logs and the ns-3.40 commit record.

Run 91's mobility summary SHA-256 is identical to Run 86's inspected mobility summary:
`db89469ac0e2bcdbd037571ed27fb39ced14d16cb18571845625fb8dffed0c53`.

Run 91's paired 10-seed summary SHA-256 is:
`5febedaba1339ef558b6ac9e0e2359d12387b7d63568d2b82596892bea6f9795`.
The paired summary matches the previously documented Run 80 results at the metric level.

The repeated mobility summary is identical at the JSON-byte level, providing a repeatability check for the reported summary outputs under the same workflow/configuration. It is not an independent variation of mobility parameters or a paired mobility control experiment.

## Run 91 mobility results

| Profile | Runs | Requests | Delivery success | Failed timeouts | Cancelled |
|---|---:|---:|---:|---:|---:|
| S1 | 5 | 2,145 | 97.762% | 29 | 19 |
| S2 | 5 | 2,146 | 97.623% | 33 | 18 |
| S3 | 5 | 2,146 | 96.878% | 44 | 23 |
| Total | 15 | 6,437 | 97.35% | 106 | 60 |

The Run 91 campaign reports 5 seeds per profile, 50 nodes per run, selected-peer response suppression, and up to three peer attempts before origin fallback. The summary records zero coordinator events for these configured runs; this does not prove that every other project policy or legacy mode is coordinator-free.

## Scientific interpretation

Run 91 confirms that the complete configured workflow, including compilation, packet-backed acceptance, paired STATIC comparison and the S1/S2/S3 injected-failure campaign, passes again. The exact match between Run 86 and Run 91 mobility summary JSON supports repeatability of the summary under the same configuration.

The mobility campaign still has no matched one-peer mobility control group. Therefore, it supports descriptive claims about observed alternate-peer recovery under the tested mobility profiles, but not comparative claims that alternate-peer mode is superior to one-peer mode under mobility.

## Release position

The experimental branch now has two successful full validation runs (Run 86 and Run 91) and inspected evidence artifacts. The final scientific release remains pending:
1. byte-for-byte source lineage reconciliation against the historical V61/F02B1 campaign sources;
2. full collection of private Drive archives and Windows-local working tree;
3. clean independent reproduction from a documented environment;
4. final source and manuscript review.

Do not merge to `main` or claim a complete archival backup until these gates are closed.
