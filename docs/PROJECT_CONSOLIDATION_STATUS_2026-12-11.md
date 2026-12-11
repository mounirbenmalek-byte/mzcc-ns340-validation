# MZCC-TR consolidation status — 2026-12-11

## Validated source and experimental evidence

### Historical provenance
- V61 source provenance was verified against recorded before/after SHA-256 fingerprints.
- F02B1 was reconstructed from the V61 baseline and archived patch fingerprints; V2 and V3/C10 patch pairs matched their recorded hashes.
- This establishes the recorded reconstruction lineage, but does not automatically prove that every current public curated source file is byte-identical to every historical campaign snapshot.

### Public NS-3.40 workflow
- Run 79: passed build, native OLSR HELLO/ZCDI, packet-backed MZCC-1H and controlled alternate-peer failover acceptance.
- Run 80: passed paired 10-seed STATIC one-peer versus three-attempt alternate-peer campaign.
- Run 86: passed build, codec and trace tests, native OLSR HELLO/ZCDI, packet acceptance, selected-peer failure/failover, the paired STATIC campaign, and S1/S2/S3 mobility campaign.

### Paired STATIC evidence (Run 80)
- 10 matched seeds, 20 simulations, 50 nodes.
- Origin fallback requests decreased by 90.65%; paired 95% CI −385.86 to −368.94 requests/seed; exact Wilcoxon p=0.001953.
- Mean zone hit ratio increased by 40.80 percentage points; paired 95% CI +39.87 to +41.72; exact Wilcoxon p=0.001953.
- Total checksum-validated delivery success was 99.14% versus 99.12%; no significant difference (p=0.9102).
- Mean latency was 367.12 ms versus 365.61 ms; no significant difference (p=0.5566).
- Application control traffic increased by 0.66%; not significant (p=0.2754).
- Interpretation: alternate-holder attempts strongly reduce origin dependence in this connected STATIC topology; the data do not prove higher total delivery success or lower latency.

Full details: [Run 80 paired multi-seed results](RUN80_PAIRED_MULTI_SEED_RESULTS_2026-12-11.md).

### Mobility evidence (Run 86)
15 runs total: 5 seeds for each mobility profile, 50 nodes per run, with selected-peer response suppression and up to three peer attempts.
- S1 (0.5–2 m/s): 2,145 requests; pooled delivery success 97.76%; 29 failed timeouts.
- S2 (2–8 m/s): 2,146 requests; pooled delivery success 97.62%; 33 failed timeouts.
- S3 (8–20 m/s): 2,146 requests; pooled delivery success 96.88%; 44 failed timeouts.
- Overall: 6,437 requests; 97.35% pooled delivery success; 106 failed timeouts; 60 cancellations.
- Workflow and trace validator passed; raw evidence artifact downloaded and inspected.

This is a descriptive mobility failover campaign, not a paired mobility baseline comparison. It demonstrates execution and observed behavior under the configured conditions, but does not establish a statistically significant improvement over one-peer mode under mobility.

Full details: [Run 86 S1/S2/S3 mobility results](RUN86_MOBILITY_FAILOVER_RESULTS_2026-12-11.md).

## Remaining release work

1. Complete source-level review and provenance reconciliation for the public curated snapshot.
2. Verify clean reproduction instructions and exact dependency/version details.
3. Assemble a complete distributable source-and-evidence package with checksums and a manifest.
4. Decide whether a paired baseline-versus-alternate-peer mobility campaign is required for the paper's final claims.
5. Only then decide whether to merge the experimental branch into `main` and publish a versioned release.

## Public access

- Repository: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation
- Current experimental branch: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/tree/experiment/mobility-failover-validation
- Run 80: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48852030222
- Run 86: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/48859759292
- Branch source ZIP: https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/archive/refs/heads/experiment/mobility-failover-validation.zip

The branch ZIP is the public curated source snapshot, not a complete copy of private Drive archives or all historical raw campaign data. The raw workflow evidence remains in GitHub Actions artifacts and original project storage.
