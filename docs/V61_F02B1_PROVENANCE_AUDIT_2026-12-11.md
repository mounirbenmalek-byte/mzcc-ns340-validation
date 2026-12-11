# V61 / F02B1 source provenance audit

Audit date: 2026-12-11
Simulator baseline: ns-3.40

## Scope and conclusion

The historical F02B1 production source was not recovered as a separate standalone source directory. The reproducible diagnostic patch chain was, however, reconstructed from the V61 campaign's `sources_after` baseline and the archived patch scripts. The exact V2 and V3 patch digests and all four runner/helper fingerprints matched the values recorded in the two F02B1 `plan.json` files.

Therefore the supported conclusion is:

- V61 source provenance: verified.
- F02B1 V2 diagnostic patch chain: reproducible and digest-verified.
- F02B1 V3 C10 diagnostic patch chain: reproducible and digest-verified.
- Independent F02B1 production source snapshot: not established.
- Historical V2/V3 results are preserved; this audit does not rerun simulations or modify historical production sources.

## V6 archive identity

Archive: `tr_checkpoints/MZCC_NS340_20261207_201250_432031.tar.gz`

SHA-256: `2ec94db8424d10a08bfd925603d3c02beb430cbeb5c08815c021c196a1d2d89a`

The archive's three MZCC source files were selectively extracted read-only and matched the V61 `sources_after` digests below.

## V61 campaign source digests

Campaign: `TR_candidate_V61_20261207_201111_524686`

### sources_before

| File | SHA-256 |
|---|---|
| `src/olsr/model/olsr-routing-protocol.h` | `89e6518a87de376d80b15c47c529082881e53e306a39e5dd1210828584e231e4` |
| `src/olsr/model/olsr-header.h` | `d1698a1e981f1487740d08c1deb6eeb07803e0ca64bb0088136d2c9c52c38ec0` |
| `src/olsr/model/olsr-routing-protocol.cc` | `8d712f9e92234d297c683197a43baf23c48fc1e2862fdec3ee90094e50542ca5` |
| `src/olsr/model/olsr-header.cc` | `025dde2cdf1c772384b1e623870af690c2a58a2c4b9b3a7b104c5d4495f1372f` |
| `scratch/mzcc/mzcc-cache-app.h` | `6097eeb9db58c588eec6de1f0779e0a53daa5ff9a8dfa5d1c4f61378dbc60e71` |
| `scratch/mzcc/mzcc.cc` | `b62b7b11351c9d74c61aeeb87cbee3b48598ef819e29dffcd5cdb7f0cb53ea0a` |
| `scratch/mzcc/mzcc-cache-app.cc` | `3020ea4ce25f45f902145bc5fa1881cfa5a07cad98ee90d447a2bd92c2253399` |

### sources_after

| File | SHA-256 |
|---|---|
| `src/olsr/model/olsr-routing-protocol.h` | `c42ac75657c73df139a17e51dfcee7325065545c8374b285ca9a6e28a161fdd5` |
| `src/olsr/model/olsr-header.h` | `d1698a1e981f1487740d08c1deb6eeb07803e0ca64bb0088136d2c9c52c38ec0` |
| `src/olsr/model/olsr-routing-protocol.cc` | `fe4afc5ef0b5d170567a6c761d1a94a02ef7817978edc5b3dd8994fb290350b9` |
| `src/olsr/model/olsr-header.cc` | `025dde2cdf1c772384b1e623870af690c2a58a2c4b9b3a7b104c5d4495f1372f` |
| `scratch/mzcc/mzcc-cache-app.h` | `eea83f1748dbef738f505f3d0356b104dad5811c631f99531eed85bb521c2b1f` |
| `scratch/mzcc/mzcc.cc` | `b221eea15dc1072099762a6f6de12cbc135dc30ef2b56e9c96ec9de64bf751d0` |
| `scratch/mzcc/mzcc-cache-app.cc` | `5dc3ddbe1adeaf875b0354f80be15d50e830ceebb863a0ffbc691cc9f9b92ae2` |

All 14 expected/actual comparisons matched. The three MZCC files extracted from V6 also matched their V61 `sources_after` digests.

## F02B1 patch plans

### V2: `F02B1_diagnostics_v2/plan.json`

- Checkpoint SHA-256: `2ec94db8424d10a08bfd925603d3c02beb430cbeb5c08815c021c196a1d2d89a`
- Runner: `58ef4ff1cf71eec221814ad2c3cac58031333503fa7716132a06331b3fca6235`
- Ablation runner: `f126bed5843a45c34ba03726feb7d3ea13080cedd7b9bac1d196e68f9f52a13e`
- Helper: `8cba8abf41099adb4ca8cce24f8d905523da6a2339295902dcc6ce1a7b4a89b3`
- Patch 1: `df80ff439a54ba926f92a00b807ee083abd7a445f2e057ce62ae47c90e84f191`
- Patch 2: `bdc211fcfb25350605f4dec4000ab6b95e301b7ec232c86a7ff83e540437fc15`

### V3 C10: `F02B1_diagnostics_v3_C10/plan.json`

- Checkpoint SHA-256: `2ec94db8424d10a08bfd925603d3c02beb430cbeb5c08815c021c196a1d2d89a`
- Runner: `dae57e637c90c5e3710cef832935848fc896cc81cd2953fd9443cfbe27c9312c`
- Ablation runner: `f126bed5843a45c34ba03726feb7d3ea13080cedd7b9bac1d196e68f9f52a13e`
- Helper: `8cba8abf41099adb4ca8cce24f8d905523da6a2339295902dcc6ce1a7b4a89b3`
- Patch 1: `684412901ce1052de516ca2cd5ed192bc4144f92902f96881f8bdc0b3f27bb10`
- Patch 2: `bdc211fcfb25350605f4dec4000ab6b95e301b7ec232c86a7ff83e540437fc15`

## Reproduction audit

Starting from V61 `sources_after`, the F02 base patch was generated in memory (derived SHA-256 of the patched MZCC application source: `adb7a71ccfdc3e0944d3f2a11315f7e831df0b1a4ca68950c8cdea0844fcac49`). The V2 and V3 diagnostic patch functions were then applied independently in memory.

Observed comparisons:

| Check | Result |
|---|---|
| V61 baseline source digests | 2/2 MZCC source files matched campaign metadata; all 14 campaign source-file checks matched |
| V2 patch digests | 2/2 exact matches |
| V3 C10 patch digests | 2/2 exact matches |
| V2 runner fingerprint | Match |
| V3 runner fingerprint | Match |
| F02 ablation-runner fingerprint | Match |
| V61 helper fingerprint | Match |

No source files were patched on disk, no build was performed, and no simulation was run during this provenance reconstruction.

## Historical C10 validation

The archived V3 C10 revalidation reported PASS for FULL, no-TD, and no-RR. Those are preserved historical results; this document does not claim a new run.

## Reproduction boundary

The F02B1 diagnostic patches are reproducible from the verified V61 campaign baseline. This does not establish that a separately archived F02B1 production directory existed or was recovered. The correct archival object is the baseline plus patch scripts, patch digests, campaign plans, and preserved run outputs.
