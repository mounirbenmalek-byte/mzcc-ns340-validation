# MZCC-TR — final evidence-package status (R4)

**Release type:** consolidated research evidence and reproducibility package. **Target:** ns-3.40. **Not certified as a complete runnable simulator release.**

## Verified
- Original archive ZIP integrity passed; all 282 original SHA-256 manifest entries match.
- Seven V61 candidate source files match their recorded V61 patched-source hashes.
- Two historical Linux executables match their recorded executable hashes.
- All 20 run-level aggregate CSV files agree with the consolidated U15-R6 values for eight metrics.
- Ten matched seeds are present in both modes.
- Paired Wilcoxon tests and Holm correction were independently recalculated over eight outcomes. Confidence intervals are ordinary paired t intervals, not simultaneous intervals.
- All 200 receiver traces (77,723 rows) pass structural and counter reconciliation. Pending transitions and accepted FULL transitions reproduce aggregate resynchronization counters in all 20 runs.

## U15-R6 summary
| Metric | ON | OFF | Holm p |
|---|---:|---:|---:|
| Zone hit ratio | 36.9603% | 13.5586% | 0.015625 |
| Mean latency | 501.779 ms | 533.483 ms | 0.556641 |
| Total overhead | 72.2436 B/s | 71.5649 B/s | 0.556641 |
| ZCDI payload | 58.393 B/s | 57.823 B/s | 0.556641 |
| Packet timeouts | 80.3 | 100.4 | 0.078125 |
| Peer responses | 101.0 | 0.0 | 0.015625 |
| Origin responses | 208.7 | 294.5 | 0.015625 |
| Cache misses | 289.0 | 394.9 | 0.015625 |

Significant outcomes after Holm correction: zone hit ratio, peer responses, origin responses and cache misses. Latency and overhead differences are not significant; equivalence is not established. Timeout reduction is not significant after correction.

## Not certified
1. Exact U15-R6 source tree and source→build→binary→run lineage remain unresolved.
2. Historical ON/OFF executable hashes differ; OFF report documents a guard-only patch. Do not claim a verified single-binary runtime toggle or perfect treatment isolation.
3. V61 is a candidate source snapshot, not the exact U15-R6 implementation. It references absent headers: `mzcc-zcdi-codec.h` and `cooperative-cache-baseline.h`.
4. ns-3.40 was unavailable in the packaging environment. No new build or simulation was run.
5. Receiver trace reconciliation proves internal consistency of recorded events, not request-linked fallback success or forced-failure reliability.
6. Overhead is partly estimated in historical logs; no equivalence test was performed.
7. The Windows working tree was not imported.
8. F02B1 recovery is closed (0/3 exact files after ten archive scans); do not relabel V61 as F02B1.

## Reproduction
Install `requirements.txt`, then run `python tools/run_all_checks.py`. This runs package integrity, statistical/data reproduction and receiver trace audit. It does not compile ns-3 or launch simulations.

## Release decision
This is an auditable preliminary evidence release, not a certified runnable simulator release. The manuscript is not submission-ready. Certification requires a frozen exact source revision, dependency completion, reproducible build/campaign, treatment-isolation audit and targeted request-linked fallback/fault tests. Review licensing and private data before public redistribution.
