# F02B1 reconstruction evidence update — 2026-12-12

## Submitted reconstruction output

The user supplied a deterministic reconstruction log with the following results:

- V61 baseline:
  - `scratch/mzcc/mzcc-cache-app.cc`: exact match = true
  - `scratch/mzcc/mzcc.cc`: exact match = true
- Generated F02 base patch SHA-256:
  - `adb7a71ccfdc3e0944d3f2a11315f7e831df0b1a4ca68950c8cdea0844fcac49`
- F02B1 V2 patch chain:
  - Patch 1 exact match: `df80ff439a54ba926f92a00b807ee083abd7a445f2e057ce62ae47c90e84f191`
  - Patch 2 exact match: `bdc211fcfb25350605f4dec4000ab6b95e301b7ec232c86a7ff83e540437fc15`
- F02B1 V3/C10 patch chain:
  - Patch 1 exact match: `684412901ce1052de516ca2cd5ed192bc4144f92902f96881f8bdc0b3f27bb10`
  - Patch 2 exact match: `bdc211fcfb25350605f4dec4000ab6b95e301b7ec232c86a7ff83e540437fc15`
- Runner fingerprints: V2, V3, F02, and helper all exact matches.

The submitted log explicitly states: no source modification, no build, and no simulation.

## Interpretation

This materially strengthens the historical reconstruction evidence: the V61 baseline files, generated F02 base patch digest, V2 and V3/C10 patch digests, and runner/helper fingerprints match the expected values in the reconstruction plan.

It does **not** by itself establish:
- that a standalone original F02B1 production source snapshot has been recovered;
- that the patch chain was applied to a clean checkout and the resulting complete source tree was hashed;
- that the reconstructed source builds under NS-3.40;
- that a resulting executable or simulation output is bit-for-bit identical to the historical F02B1 campaign.

Accordingly, update the provenance gate from “no patch-chain evidence” to **“V61 baseline and V2/V3 diagnostic patch-chain fingerprints verified; standalone production snapshot and source→build→run lineage still pending.”** Do not describe this as full F02B1 production recovery yet.

## Required next verification steps

1. Preserve the exact V61 source files and patch files read-only.
2. Recompute SHA-256 of every patch file and runner/helper file from the actual mounted Drive/Colab workspace and compare to the values above.
3. Apply the patches in the recorded order to a fresh copy of the exact V61 baseline, without editing the original.
4. Hash the resulting complete source tree and compare it to any recorded F02B1 tree fingerprint, if one exists.
5. Build the reconstructed candidate in a clean NS-3.40 environment and record compiler, CMake, ns-3.40 revision, build command, and executable hashes.
6. Only if the historical run command, configuration, seed set, and expected raw evidence are available, attempt a reproduction. Do not overwrite historical outputs.

## Release gate impact

- F02B1 provenance: **PARTIALLY VERIFIED — patch-chain fingerprints match**.
- Standalone F02B1 source recovery: **NOT YET VERIFIED**.
- F02B1 build/reproduction: **NOT RUN**.
- Release certification: **still blocked by other acceptance gates, independent reproduction, archive inventory, and manuscript review**.
