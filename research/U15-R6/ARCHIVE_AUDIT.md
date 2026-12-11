# Archive audit — 2026-12-11

The supplied ZIP was independently inspected. ZIP SHA-256 matches the recorded value: d23a79c0c8568a93401b2e6b342e0b76418829bc65a3d9968eeba3824eaadec9. ZIP CRC check passed. All 282 manifest entries match their SHA-256 hashes. All seven V61 candidate source files match the V61 campaign patched-source hashes. These are not established as the exact U15-R6 source tree.

Both historical executables are present, with hashes matching U15R3_FINAL_PAIRED_VERIFICATION.json:
- ON: 453bf2a9f66af59766a1e2f5557f5974f03c754d7fed2a4eb4364c19ee815a8f (6778968 bytes)
- OFF: a3144994cdbd74a0f4266fc7ffd07146005f9fb32cdeacb88ad4e6d97422a624 (6779184 bytes)

The archive contains 20 aggregate CSVs, 20 FlowMonitor XML files and 200 receiver traces. All eight primary metrics in the consolidated raw data agree with the 20 corresponding individual aggregate CSVs (numeric comparison). Independent Wilcoxon recalculation agrees with the published statistics.

Seed 1 command records 10 nodes, S1, duration 120 s, warm-up 20 s, cache capacity 50, catalogue 1000, Zipf beta .8, request rate .5, alpha .4, W 30, K 5, theta .1. Seed 2 ON log confirms these parameters. The OFF seed 1 report describes a TR_PILOT guard-only source patch and restoration build. The executable hashes differ; a full source/build/run identity and isolation audit is still required. Do not characterize the comparison as a verified single-binary runtime toggle.

Across ON runs: 1010 peer responses, 901 targeted responses, 2829 no-candidate fallbacks, 167 grace-timeout fallbacks, 1045 resync attempts and 1013 resync successes. Across OFF runs: 916 resync attempts, 887 successes. These are aggregate counters, not independently verified end-to-end fallback success or forced-fault guarantees. Election/failure counts are zero. Logs explicitly warn that overhead is partly estimated.

The public paired_inputs.csv is a selected eight-metric extract, not the original full raw CSV. The analysis script reproduces the primary statistics. No binary executed or compiled during this audit. No full source import: exact U15-R6 source provenance remains unresolved. No Windows working tree inspected.

Status: archive integrity verified; statistical evidence independently checked; scientific release pending source/build provenance and reliability certification.
