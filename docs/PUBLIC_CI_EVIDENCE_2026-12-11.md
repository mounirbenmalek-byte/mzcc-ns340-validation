# Public repository CI evidence — 2026-12-11

## Successful bounded ns-3.40 validation

GitHub Actions run [#28](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48741696103) completed with conclusion **success** for head commit `071d07b1ec6ecd66bc5de17e5dca96df38916f31`. All workflow steps completed successfully:
- Standalone ZCDI codec tests.
- Patcher and staging-script syntax validation.
- Fetch of ns-3.40.
- Apply native OLSR HELLO/ZCDI patch and stage MZCC.
- Configure and compile ns-3.40 plus the public MZCC snapshot.
- Native OLSR HELLO/ZCDI serialization smoke test.
- Upload bounded validation evidence.

Artifact `public-ns340-smoke-evidence` SHA-256: `92f6226c1aa721bc854f406f9be290d57a5588e2943274d791ed4549d3a58e88`.

## Scope and limitations

This is a real bounded compile-and-smoke success for the **public repository snapshot** at the commit above. The four commits after that successful run changed only README/documentation and the Python evidence-check runner; no source, test, staging script, or workflow file changed. The public source/workflow tree is therefore unchanged from the successful build commit.

This does **not** prove that the seven archived V61 candidate files are the exact source used for U15-R6, nor does it prove the historical U15-R6 source→build→binary→run lineage.

The current public repository contains `src/cooperative-cache-baseline.h` and `src/mzcc-zcdi-codec.h`, but these belong to the public repository source snapshot. Matching filenames do not prove exact historical dependency provenance for the archived V61 candidate source.

Workflow run #31 was cancelled while compiling after a subsequent push; run #32 was still in progress when this note was prepared. Run #28 is the latest completed successful bounded validation inspected.

## Established

- The public curated snapshot can be configured and compiled against ns-3.40 in GitHub Actions.
- Standalone codec tests pass.
- Native HELLO/ZCDI serialization smoke test passes.

## Not established

- Reproduction of historical U15-R6 from its exact source tree.
- Cooperative ON/OFF treatment isolation.
- End-to-end fallback success under forced failures.
- General reliability under mobility or stale-holder conditions.
- Publication readiness of the manuscript.
