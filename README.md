# MZCC-TR — NS-3.40 validation snapshot

This repository is a curated public validation snapshot of the MZCC-TR research implementation. The private research repository remains authoritative for project history, internal reports, raw experiment archives, and manuscript drafts.

## December 2026 consolidation

The preliminary U15-R6 cooperative ON/OFF evaluation is documented in [research/U15-R6](research/U15-R6/README.md), including its [paired statistics](research/U15-R6/paired_statistics.csv). See the [consolidation and release gates](docs/CONSOLIDATION_2026-12-11.md). These data do not certify the public source snapshot as the executable used for U15-R6. Exact provenance and reliability verification remain pending.

## Fixed research architecture

MZCC-TR targets a fully distributed MANET caching architecture:
- No Zone Coordinator, cluster head, elected leader, or central cache authority.
- Each node independently makes its caching and cooperation decisions.
- OLSR remains the routing protocol and provides routing and neighbor/link information.
- HELLO/ZCDI distributes bounded one-hop cache/demand metadata.
- OLSR MPRs are routing relays only, never cache coordinators.

Research objectives: combine local request popularity with Time Decay and one-hop replica/cache awareness (Replica Rarity), then evaluate precisely defined cache-hit metrics, end-to-end packet latency/RTT, delivery success, control overhead, cache diversity, and robustness under mobility.

## Scope and scientific status

- Simulator: **ns-3.40 only**; routing: OLSR with a research-only HELLO/ZCDI extension.
- DZAR, DZAR-V2, and E32 are distinct variants and must not be conflated.
- E32 tests link-aware candidate eligibility using current symmetric OLSR neighbor state before targeted lookup, with Discovery fallback.
- **E32 has not yet passed a successful compile and simulation in this public snapshot. No latency improvement is claimed.**
- This code snapshot may still contain legacy coordinator-related implementation symbols. Their presence is not part of the target architecture; coordinator paths must be audited/disabled for acceptance tests before scientific claims.
- The HELLO/ZCDI extension is research-only and is not interoperable with unmodified OLSR implementations.

## Contents

- `src/`: MZCC application, ZCDI codec, baseline cache helper.
- `scratch/mzcc-simulation.cc`: ns-3 scratch simulation entry point.
- `scripts/patch_ns340_olsr_zcdi.py`: applies the research HELLO/ZCDI extension to pristine ns-3.40.
- `scripts/stage_ns340.sh`: stages the MZCC source bundle into ns-3.40.
- `tests/`: standalone ZCDI codec tests and HELLO serialization smoke test.
- `.github/workflows/public-ns340-smoke.yml`: bounded compile/codec/HELLO validation only; no multi-seed research campaign.

## Reproduce bounded validation locally

Requirements: Linux, Git, Python 3, C++17 compiler, CMake, Ninja, and ns-3.40 build prerequisites.

```bash
g++ -std=c++17 -Wall -Wextra -Werror -pedantic src/mzcc-zcdi-codec.cc tests/test-zcdi-codec.cc -o /tmp/test-zcdi-codec
/tmp/test-zcdi-codec
g++ -std=c++17 -Wall -Wextra -Werror -pedantic src/mzcc-zcdi-codec.cc tests/test-zcdi-codec-properties.cc -o /tmp/test-zcdi-properties
/tmp/test-zcdi-properties

git clone --depth 1 --branch ns-3.40 https://github.com/nsnam/ns-3-dev-git.git ns-3.40
python3 scripts/patch_ns340_olsr_zcdi.py ns-3.40
bash scripts/stage_ns340.sh ns-3.40
cp tests/mzcc-hello-smoke.cc ns-3.40/scratch/mzcc-hello-smoke.cc
cd ns-3.40
./ns3 configure --disable-examples --disable-tests
./ns3 build -j 2
./ns3 run mzcc-hello-smoke
```

## Experimental discipline

1. Pass codec and HELLO smoke checks before simulations.
2. Validate packet delivery and metric instrumentation before multi-seed campaigns.
3. Use matched seeds, fixed topology/workload parameters, and archived raw outputs.
4. Report failures and missing evidence; never infer a performance gain from a successful workflow status alone.
5. Keep the private research repository as the source of truth for historical runs and manuscript evidence.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the fixed architecture and objectives. See [LICENSE](LICENSE) for licensing; ns-3 is separately licensed.

## R4 evidence release

The R4 evidence-package status and limitations are documented in [FINAL_RELEASE_STATUS_R4.md](docs/FINAL_RELEASE_STATUS_R4.md). A one-command runner is available at [`tools/run_all_checks.py`](tools/run_all_checks.py). These checks reproduce archived data and trace consistency; they do not compile ns-3 or certify source/build/run provenance.

## Finalization handover — 2026-12-14

The current evidence handover is in [the updated finalization status](docs/FINAL_HANDOVER_2026-12-13.md). The deterministic three-node TR-GATE-01 request-level peer-delivery gate passed on a separate, unmerged branch; see [the supplemental acceptance report](docs/TR_GATE_01_SUPPLEMENTAL_ACCEPTANCE_2026-12-13.md). This closes that narrow test criterion, not the historical private-source provenance or final scientific release.

## Latest CI results — 2026-12-14

The latest post-merge public `main` validation [Run 49236924325](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49236924325) completed successfully on commit `a6efbe86567ad65c32833ed469ee0b4fd72ceef9`. All build and smoke steps passed, including codec tests, staging/patcher syntax, ns-3.40 + MZCC compilation (1,009 build steps), and native HELLO/ZCDI serialization (`payload bytes 17`). The paired trace-harness workflow [49236924354](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49236924354) also passed. Latest evidence artifact 16728955270 (14,124 bytes) has SHA-256 `02b466620d929eec734d61813727301dc2b7c0a28764d850f623378bdb414fb9`; ZIP integrity and its ns-3.40 source commit were independently checked. Three unused-variable compiler warnings remain non-fatal. This is bounded compile/smoke validation, not a new performance campaign or private historical source-provenance certification. The earlier post-merge run 49212711592 also passed.

The public snapshot's Run 118 completed successfully with ns-3.40 + MZCC compilation and native OLSR HELLO/ZCDI serialization smoke validation ([workflow](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49164998750)). Separately, TR-GATE-01 Run 12 passed its deterministic three-node peer-delivery trace and payload-integrity assertions on an unmerged branch ([workflow and evidence](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49166564359)). The latter is supplemental branch-run evidence, not a claim that the tested gate code is merged into `main`.

## Previous comparative CI result — 2026-12-12

GitHub Actions [run #108](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49018929326) completed successfully on the curated public snapshot. In addition to ns-3.40 build and native OLSR HELLO/ZCDI serialization, it ran packet-backed MZCC-1H acceptance, selected-peer suppression/alternate-peer failover, a paired 10-seed failover comparison, and 15 mobility runs across S1/S2/S3. See [consolidated Run 108 results and release decision](docs/RUN_108_VALIDATION_AND_RELEASE_DECISION_2026-12-12.md) and the [uploaded evidence artifact](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49018929326/artifacts/16637151199). This validates the bounded public snapshot and tested scenarios only; it does not certify historical private V61/F02B1 or U15-R6 source-to-binary provenance, nor make the manuscript submission-ready.
