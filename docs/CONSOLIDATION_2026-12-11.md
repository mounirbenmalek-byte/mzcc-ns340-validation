# MZCC-TR consolidation — 2026-12-11

## Scope
The public repository is the curated distribution target. Keep private research history unchanged. The target architecture is fully distributed cooperative inter-cache delivery using native OLSR/ZCDI in ns-3.40; no central cache coordinator. Public source snapshot and U15-R6 results are separate evidence until their relationship is verified.

## Evidence freeze
U15-R6: 20 runs, 10 paired seeds, statistical recalculation completed. An independent archive was created by the researcher (282 files reported, excluding the generated manifest itself). Archive name: `MZCC_TR_FINAL_20261211T074014Z.zip`. Reported SHA-256: `d23a79c0c8568a93401b2e6b342e0b76418829bc65a3d9968eeba3824eaadec9`. The archive is not uploaded here and its hash has not been independently verified by the publisher.

F02B1 historical source recovery closed: 0/3 exact files recovered after scanning 10 archives. Do not substitute candidate V61 files and label them F02B1.

## Release gates
- Collect the Windows working tree and Google Drive package in an independent staging directory; do not overwrite private history.
- Verify archive integrity and map exact source hashes to executable/build/run manifests. If unavailable, run a fresh explicitly identified campaign on a frozen source revision.
- Review source licensing, secrets, private data and unrelated research before public import.
- Verify cooperative delivery and fallback with targeted fault witnesses on the chosen revision.
- Preserve raw results, commands, environment and analysis scripts; report failures and limitations.
- Do not tag a certified scientific release until all gates pass.

Current status: `PENDING_PROVENANCE_AND_RELIABILITY`. This commit adds a public documentation/evidence snapshot, not a certified final implementation.
