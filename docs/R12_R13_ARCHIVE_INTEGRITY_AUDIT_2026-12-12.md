# MZCC-TR archive verification — R12 and R13 (2026-12-12)

## Scope and handling

R12 was retrieved from the user's ChatGPT Library and extracted into a separate working directory. R11 and the archived R12 ZIP were not modified. A later R13 archive was also discovered in the Library and checked as a newer package candidate; this does not replace the user's requested R12 audit.

## Outer archive verification

| Package | ZIP bytes | SHA-256 sidecar match | ZIP integrity | Entries |
|---|---:|---|---|---:|
| R12 | 70,524,939 | PASS | PASS | 339 |
| R13 | 70,543,413 | PASS | PASS | 341 |

- R12 SHA-256: `cd0cf6dddd4f68377c781714c02e884cc0a8926052731945da661c90db81da9f`
- R13 SHA-256: `1cad647f980659d5595063996499613192f87e5ae7e36e3ecc117c3d91d755c4`

The R12 archive expands to 90,705,496 bytes and has 339 ZIP entries. The R13 archive also passed ZIP CRC/integrity testing.

## Package manifests

- R12 `R12_SHA256_MANIFEST.json`: 338/338 listed files match both recorded size and SHA-256.
- R13 `R13_SHA256_MANIFEST.json`: 340/340 listed files match both recorded size and SHA-256.
- Original `SHA256_manifest.json`: all 282 historical entries match in both packages.
- `PACKAGE_SHA256.json`: 313/314 entries match in both R12 and R13. The only mismatch is `README_START_HERE.md`; the README was updated after this inner manifest was generated. This causes `tools/verify_package.py` and therefore the wrapper `tools/run_all_checks.py` to stop at the package-integrity stage. This is a packaging-manifest defect, not evidence that the outer ZIP is corrupt.
- The legacy `R11_SHA256_MANIFEST.json` carried forward inside R12 has one stale README entry; the R12-specific manifest fully covers the current R12 package.

Do not silently rewrite manifests inside the preserved R12/R13 archives. A corrected future package must regenerate all relevant manifests in a consistent order and then verify the final ZIP sidecar.

## Reproduced evidence checks

The following checks were executed independently from the extracted package (not inferred from its README):

1. Original historical manifest: PASS, 282 files.
2. V61 candidate source fingerprints: PASS, 7 files.
3. Historical executable hashes: PASS, 2 files. This verifies binary identity against the archived record, not source/build/run lineage.
4. Paired aggregate data: PASS, all 20 run-level CSVs agree with the consolidated U15-R6 rows for the eight reported metrics.
5. Raw trace inventory: PASS, 200 receiver traces and 20 FlowMonitor XML files.
6. Statistical reproduction: PASS, paired Wilcoxon tests, Holm correction across eight metrics, and paired t confidence intervals reproduce the archived table.
7. Receiver trace audit: PASS, 20 runs, 200 traces, 77,723 rows; per-run pending/resync counters reconcile.

### Reproduced U15-R6 findings

- Zone hit ratio: 36.9603% ON vs 13.5586% OFF; paired difference +23.4017 percentage points; 95% CI [17.4424, 29.3610]; Holm-adjusted p=0.015625.
- Peer responses, origin responses, and cache misses also differ significantly after Holm correction.
- Latency and overhead differences are not statistically significant.
- Packet timeout reduction is not significant after Holm correction.
- Observed receiver-trace resynchronization success fractions: ON 1,013/1,045 (96.94%); OFF 887/916 (96.83%). These are internal observed trace counters, not forced-fault recovery or end-to-end fallback certification.

## Important scientific limitations

- U15-R6 exact source → build → executable → run provenance remains unresolved.
- ON and OFF executable hashes differ; the OFF report records a guard-only source patch. Do not claim a proven single-binary runtime toggle or fully isolated treatment.
- Seven V61 files are candidate sources, not the exact U15-R6 source tree.
- F02B1 recovery remains closed at 0/3 exact production sources; preserve V61 baseline plus verified diagnostic patch-chain provenance and do not relabel it as recovered F02B1.
- These package checks do not provide a clean independent ns-3.40 build or new simulation.

## R13 delta from R12

R13 is the newer archive candidate. Relative to R12's manifest it adds `R12_SHA256_MANIFEST.json` and `R13_RELEASE_STATUS.json`, and updates `README_START_HERE.md` and `docs/RUN100_REPEAT_VALIDATION_2026-12-12.md`. All 340 R13 manifest entries match. Its inner `PACKAGE_SHA256.json` has the same single stale README mismatch.

R13 still declares scientific release pending source lineage, full archive inventory, independent reproduction, and manuscript review. It does not change the U15-R6 provenance limitation.

## Decision and next actions

- R12 is successfully downloaded and integrity-verified; preserve it unchanged.
- R13 is the newer verified package candidate; retain it separately and do not treat it as a certified scientific release.
- Correct the package-manifest generation process in a future revision; do not patch R12/R13 in place.
- Next project gates remain: complete Drive/Windows archive inventory, exact source/runtime lineage, coordinator-free runtime invariant, independent clean reproduction, manuscript review, and release review.
- No duplicate experimental campaign is justified by this archive audit alone.
