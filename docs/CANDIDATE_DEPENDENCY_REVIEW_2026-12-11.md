# Candidate dependency review — 2026-12-11

## Finding

The R4 evidence archive's V61 candidate source directory contains `mzcc-cache-app.cc`, which includes `mzcc-zcdi-codec.h` and `cooperative-cache-baseline.h`, but those two headers are not present in the archived V61 candidate-source folder.

The current public repository does contain files with those names under `src/`:
- `src/mzcc-zcdi-codec.h` (Git blob: `147c20db97440d4e8ff56baabfb2efbead7bc038`)
- `src/cooperative-cache-baseline.h` (Git blob: `955ec073b9d237b2a8d08677b17c071cc5d1025e`)
- `src/mzcc-zcdi-codec.cc` (Git blob: `9d6fe558b7f0d575f996afb0e00a39941a2d0219`)

This is a useful dependency lead, but it does **not** establish that these public-repository files are the exact dependencies used to build the historical V61/U15-R6 executables. The public repository's `src/mzcc-cache-app.cc` is a separate revision from the archived V61 candidate source. Do not silently combine the two revisions or claim source provenance from matching filenames.

## Public bounded CI

Workflow: [Public NS-3.40 bounded validation](../actions/workflows/public-ns340-smoke.yml)

Run 31, head commit `394846cb37dd92eab286ff5a257e6aade4d33ef5`: codec tests, patcher syntax, ns-3.40 fetch, and source staging completed successfully when last inspected. The ns-3.40 configure/build step was still in progress; HELLO serialization smoke test had not started. Therefore no compile pass is claimed here.

## Required next action

Resolve the CI run and inspect its build logs. If build succeeds, it certifies only the current public repository's bounded smoke target, not the historical U15-R6 source/binary/run lineage. Preserve that distinction in the manuscript and release notes.
