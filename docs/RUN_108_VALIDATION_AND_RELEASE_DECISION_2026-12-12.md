# Run 108 — consolidated validation and release decision (2026-12-12)

## Run identity

- Repository: `mounirbenmalek-byte/mzcc-ns340-validation`
- Workflow run: [49018929326](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49018929326)
- Run number: 108
- Branch: `experiment/mobility-failover-validation`
- Commit: `4825431e826ae3c571949cb41fca18d049732f15`
- Job: `codec-and-hello-smoke`
- Conclusion: **success**
- Job interval: 2026-12-12 19:54:20–20:24:02 UTC
- Evidence artifact: [public-ns340-smoke-evidence](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49018929326/artifacts/16637151199)
- Artifact ID: `16637151199`; size: 11,711,936 bytes; SHA-256: `b02d946fe299afeda68da1742da968ce908606f52060a57be84a568d9531e8cf`.

## Completed CI steps

All 15 substantive workflow steps completed successfully, including:

1. Standalone ZCDI codec tests.
2. Request-trace validator unit tests.
3. Patcher and staging-script syntax checks.
4. Fetch, patch, configure and compile ns-3.40 with the curated MZCC snapshot.
5. Native OLSR HELLO/ZCDI serialization smoke test: 17-byte payload.
6. Distributed packet-backed MZCC-1H scenario and structural request-trace validation.
7. Selected-peer response suppression and alternate-peer failover scenario.
8. Paired 10-seed one-peer versus three-attempt alternate-peer campaign.
9. S1/S2/S3 selected-peer failover mobility campaign, five seeds per mobility.
10. Upload of 1,966 evidence files.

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

Interpretation: the controlled scenario demonstrates that the retry configuration changes the delivery path substantially, replacing many origin fallbacks with alternate-peer deliveries. Pooled total success rates are similar because origin fallback already succeeds frequently in the baseline. The observed latency difference is small; do not claim a statistically significant latency improvement from this run alone.

The validator's own scope is structural trace validation, not independent proof of payload integrity or correctness of all instrumentation.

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
- F02B1 V2/V3 patch-chain fingerprints were recorded in the preceding commit, but that evidence explicitly does not prove a complete reconstructed source tree, historical executable identity, or F02B1 source-to-build-to-run lineage.
- Do not label the public CI build as a build of the private historical V61/F02B1 archive.
- The simulator log warns that some control-overhead accounting is estimated.
- The trace validator reports structural consistency; it does not independently verify object-content hashes or establish full payload integrity.
- The older R4 release note remains accurate about unresolved historical U15-R6 provenance and manuscript readiness unless those specific gates are separately closed.
- No formal GitHub Release was published as part of Run 108.

## Release decision

**Decision: retain as a successful public validation milestone; do not label the project a certified final scientific release yet.**

The Run 108 build, smoke, controlled failover and mobility jobs are complete. Do not repeat these same campaigns merely to obtain another green CI run.

Remaining closure work is documentary and provenance-focused:

1. Consolidate the Run 108 artifact and this report with the existing R4/U15-R6 evidence without merging distinct source lineages.
2. Finish the manuscript with the bounded claims and limitations above.
3. Resolve or explicitly retain as limitations the private Windows/Drive archive inventory and historical F02B1/U15-R6 source-to-binary provenance.
4. Publish a tagged release only after the release package, licensing/privacy review, and manuscript have been reviewed.

