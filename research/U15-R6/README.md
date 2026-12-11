# U15-R6 — Paired cooperative delivery evidence

Status: preliminary experimental evidence; source provenance and reliability certification pending. This directory reports the archived campaign, not a claim that the existing public code reproduces it.

20 runs, 10 matched seeds, ns-3.40, cooperative ON versus OFF. Paired Wilcoxon tests with Holm correction over eight metrics. Reported 95% intervals are paired mean-difference t intervals, not simultaneous intervals.

Zone hit ratio: 36.96% vs 13.56%, difference +23.40 percentage points (95% CI 17.44 to 29.36), adjusted p=0.015625. Origin responses and cache misses decrease significantly; peer responses increase. No significant latency or overhead difference, no evidence of overhead equivalence. Timeout reduction is not significant after Holm correction. Fault recovery and coordinator-free behavior must be independently verified against the exact implementation.

See [paired_statistics.csv](paired_statistics.csv). Raw inputs and the corresponding source/build chain are not included in this public evidence snapshot.

Archived raw data SHA-256: `bbf9d589e7eb3715c1cbbc986044cb589657665b8243a474f1fc7a4933d18b7a`.
