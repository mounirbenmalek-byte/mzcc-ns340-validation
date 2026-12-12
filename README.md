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

## Latest CI result — 2026-12-11

GitHub Actions [run #35](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48765372083) completed successfully: ns-3.40 plus the curated MZCC snapshot compiled, and the native OLSR HELLO/ZCDI serialization smoke test passed (17-byte payload). See [full CI evidence](docs/CI_RUN_35_NS340_BUILD_SUCCESS_2026-12-11.md). This is a bounded build/serialization validation, not an end-to-end cooperative reliability test or proof of historical U15-R6 source provenance.


## Cooperative failover validation — 2026-12-11

The [consolidated project status and release gates](docs/PROJECT_CONSOLIDATION_STATUS_2026-12-11.md) summarize the current evidence and remaining steps. The selected-peer failover experiment is documented in:
- [Run 79 inspected single-seed packet evidence](docs/RUN79_INSPECTED_FAILOVER_EVIDENCE_2026-12-11.md).
- [Run 80 paired 10-seed comparison and statistics](docs/RUN80_PAIRED_MULTI_SEED_RESULTS_2026-12-11.md).

- [Run 86 S1/S2/S3 mobility failover results](docs/RUN86_MOBILITY_FAILOVER_RESULTS_2026-12-11.md).

Run 80 completed successfully. In the paired STATIC topology, alternate-peer mode reduced origin fallback requests by 90.65% and increased the mean zone hit ratio by 40.80 percentage points. Overall checksum-validated delivery success remained about 99.1% in both modes; latency did not differ significantly. Application control traffic increased slightly (+0.66%, not statistically significant). The results support reduced origin dependence, not a general reliability or latency improvement claim.

The [S1/S2/S3 mobility failover campaign](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48859759292) passed on the isolated `experiment/mobility-failover-validation` branch (Run 86: 15 runs, five seeds per profile, 6,437 requests, 97.35% pooled delivery success). This is descriptive injected-failure evidence, not a paired mobility comparison against one-peer mode. The production `main` branch remains unchanged.

Download the current experimental source snapshot: [ZIP archive](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/archive/refs/heads/experiment/mobility-failover-validation.zip). This archive contains the public curated repository snapshot, not the private historical Drive archives or complete raw campaign outputs. Run evidence is available from the linked GitHub Actions artifacts.


## Repeated validation — Run 91

Run 91 repeated the full NS-3.40 build and validation workflow successfully. Its evidence artifact was downloaded and ZIP-tested; its S1/S2/S3 mobility summary is byte-identical to Run 86. See [Run 91 evidence report](docs/RUN91_REPEATED_FULL_VALIDATION_2026-12-11.md). This is a repeatability check, not a paired one-peer versus alternate-peer mobility comparison. Final scientific release remains pending source-lineage reconciliation, full archive collection and clean independent reproduction.


## Repeated full validation — Run 94

Run 94 completed successfully. Its 1,966-entry evidence artifact passed ZIP integrity testing. The paired 10-seed summary and S1/S2/S3 mobility summary SHA-256 digests are byte-identical to Run 91. See [Run 94 evidence report](docs/RUN94_REPEATED_FULL_VALIDATION_2026-12-11.md). This reinforces workflow repeatability but does not close historical source lineage, full private archive collection, or independent clean reproduction.


## Run 97 — final repeated validation (2026-12-12)

Run 97 completed successfully, including the NS-3.40 + MZCC build, OLSR/ZCDI serialization, packet-backed MZCC-1H acceptance, selected-peer failover acceptance, paired 10-seed STATIC campaign, and S1/S2/S3 mobility campaign. Its 1,966-entry evidence ZIP was downloaded and passed ZIP integrity testing. The paired and mobility summary SHA-256 digests match Runs 91 and 94 byte-for-byte. See [Run 97 validation and evidence report](docs/RUN97_FINAL_VALIDATION_AND_EVIDENCE_2026-12-12.md). The mobility results remain descriptive because there is no matched one-peer mobility control. Source-lineage reconciliation, private/local archive inventory, independent clean reproduction and manuscript review remain release gates; `main` is unchanged.


## Run 100 — repeated validation (2026-12-12)

Run 100 completed successfully. The downloaded 1,966-file evidence ZIP passed integrity testing (SHA-256 `983d87e4ae718376f4703ca92712840750e5523d6e54d932270c388b0186dbe0`). Paired STATIC and S1/S2/S3 mobility summary hashes match Runs 91, 94 and 97 byte-for-byte. See [Run 100 validation report](docs/RUN100_REPEAT_VALIDATION_2026-12-12.md). This confirms repeatability of the configured workflow, not independent changed-parameter replication. Source-lineage reconciliation, full private/local archive inventory, clean independent reproduction and manuscript review remain release gates. `main` remains unchanged.
