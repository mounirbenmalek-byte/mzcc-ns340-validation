# R14 package integrity correction — 2026-12-12

## Package artifact

- File: `MZCC-TR_FINAL_R14_2026-12-12.zip`
- ZIP size: 70,565,533 bytes
- ZIP entries: 344
- ZIP CRC/integrity test: PASS
- SHA-256: `d2ecad8bdd570c8bf07b148b8f5a1f2eebac1980689ac765aa2cbc019989c116`

R14 was prepared as a separate copy of R13. R12 and R13 archives were not modified.

## Manifest correction

R13's expanded `PACKAGE_SHA256.json` contained one stale README digest (313/314 entries matched). R14 regenerated the expanded manifest from the final package tree.

- Expanded package manifest: 342/342 PASS.
- R14 size/SHA-256 manifest: 343/343 PASS.
- `tools/verify_package.py`: PASS.
- ZIP integrity: PASS.

The expanded package manifest excludes itself and the R14 file manifest to avoid circular hashing. The R14 file manifest includes the expanded package manifest and all other package files except itself. The external ZIP sidecar authenticates the complete archive.

## Reproduced historical evidence checks

- Original historical manifest: 282/282 PASS.
- V61 candidate source fingerprints: 7/7 PASS.
- Historical executable hashes: 2/2 PASS (identity check only; not source provenance).
- Paired run-level CSVs: 20/20 agree with consolidated U15-R6 rows.
- Receiver traces: 200 files, 77,723 rows; observed trace consistency audit PASS.
- Paired statistical reproduction: PASS.

## Scientific interpretation boundary

R14 is an integrity-corrected evidence package, not a certified simulator release. U15-R6 source/build/executable/run lineage remains unresolved; the V61 source files remain candidates and F02B1 exact production-source recovery remains 0/3. A clean independent ns-3.40 reproduction, full private Drive/Windows inventory, coordinator-free invariant review, and manuscript review remain outstanding.

No historical raw evidence or production source was changed. The `main` branch remains untouched.
