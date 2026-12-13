# Run 108 — consolidated validation and release decision (2026-12-12)

## Run identity
- Repository: `mounirbenmalek-byte/mzcc-ns340-validation`
- Workflow: Public NS-3.40 bounded validation
- Run: [#108](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49018929326)
- Branch: `experiment/mobility-failover-validation`
- Tested commit: `4825431e826ae3c571949cb41fca18d049732f15`
- Conclusion: **success**
- Job: `codec-and-hello-smoke`
- Run interval: 2026-12-12 19:54:01–20:24:03 UTC
- Evidence artifact: [public-ns340-smoke-evidence](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49018929326/artifacts/16637151199)
- Artifact ID: `16637151199`; size 11,711,936 bytes; SHA-256 `b02d946fe299afeda68da1742da968ce908606f52060a57be84a568d9531e8cf`.

## Completed workflow
All substantive validation stages completed successfully:
1. Standalone ZCDI codec tests.
2. Request-trace validator unit tests.
3. Patcher and staging-script syntax checks.
4. Fetch, patch, configure and compile ns-3.40 with the curated MZCC snapshot.
5. Native OLSR HELLO/ZCDI serialization smoke test (17-byte payload).
6. Distributed packet-backed MZCC-1H scenario and structural request-trace validation.
7. Selected-peer response suppression and alternate-peer failover scenario.
8. Paired 10-seed one-peer versus three-attempt alternate-peer campaign.
9. S1/S2/S3 selected-peer-failover mobility campaign, five seeds per mobility.
10. Upload of the bounded validation evidence artifact.

This is a successful CI build and bounded acceptance campaign on the curated public snapshot. It is not a build of the historical private V61/F02B1 tree.

## Paired controlled failover campaign
Configuration: 50 nodes, STATIC topology, seeds 1–10, selected-peer response suppressed; comparison between one peer attempt and up to three attempts.

| Metric | One-peer baseline | Three-attempt alternate peer |
|---|---:|---:|
| Transactions | 4,194 | 4,201 |
| Pooled success rate | 99.1416% | 99.1193% |
| Peer deliveries | 0 | 3,778 |
| Origin fallback requests | 4,163 | 389 |
| Mean latency | 367.124 ms | 365.614 ms |
| Mean total overhead | 27.7952 B/s | 27.7952 B/s |

Paired mean differences (three-attempt minus baseline): latency −1.5105 ms; total overhead 0 B/s; origin fallback requests −377.4 per seed.

Interpretation: retry changes the delivery path substantially, replacing many origin fallbacks with alternate-peer deliveries. Pooled total success rates are similar because origin fallback already succeeds frequently in the baseline. The observed latency difference is small; this run alone does not establish a statistically significant latency improvement.

The trace validator's stated scope is structural trace validation. Do not describe that check alone as independent proof of payload integrity or full instrumentation correctness.

## Mobility failover campaign
Configuration: 50 nodes; five seeds per mobility (15 runs total); selected-peer response suppression with up to three peer attempts.

| Mobility | Requests | Peer deliveries | Origin deliveries | Failed timeouts | Pooled success | Mean latency |
|---|---:|---:|---:|---:|---:|---:|
| S1 | 2,145 | 1,802 | 295 | 29 | 97.7623% | 382.709 ms |
| S2 | 2,146 | 1,826 | 269 | 33 | 97.6235% | 395.868 ms |
| S3 | 2,146 | 1,804 | 275 | 44 | 96.8779% | 401.934 ms |

These are controlled selected-peer-failure results for the tested MZCC-1H public snapshot and parameterization. They should not be generalized to all MANET conditions or to the historical private implementation.

## Provenance and scientific limits
- The public snapshot compiled and passed the bounded tests in this workflow.
- F02B1 V2/V3 patch-chain fingerprints were recorded in the tested commit's preceding history. Those fingerprints do not prove a complete reconstructed source tree, historical executable identity, or F02B1 source-to-build-to-run lineage.
- Do not label the public CI build as a build of the private historical V61/F02B1 archive.
- The simulator log warns that some control-overhead accounting is estimated.
- The trace validator reports structural consistency; it does not independently verify all object-content hashes or establish full payload integrity.
- R4's unresolved U15-R6 provenance and manuscript-readiness limitations remain in force unless separately closed.
- No formal GitHub Release was published by Run 108.

## Release decision
**Decision: retain Run 108 as a successful public validation milestone; do not label the project a certified final scientific release yet.**

The Run 108 build, smoke, controlled failover and mobility jobs are complete. Do not repeat these same campaigns merely to obtain another green CI run.

Remaining closure work:
1. Consolidate Run 108 evidence with R4/U15-R6 while keeping distinct source lineages separate.
2. Complete the manuscript using only claims supported by the bounded results and disclose limitations.
3. Resolve or explicitly retain as limitations the private Windows/Drive archive inventory and historical F02B1/U15-R6 source-to-binary provenance.
4. Complete licensing, privacy and artifact review before publishing a tagged release.
5. Keep experimental PRs separate; do not merge unrelated or draft branches into `main` as part of this documentation update.
