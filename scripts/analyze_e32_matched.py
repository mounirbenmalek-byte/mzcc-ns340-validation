#!/usr/bin/env python3
"""Paired analysis for E21 (DZAR) versus E32 (link-aware DZAR), NS-3.40."""
import argparse
import csv
import math
from pathlib import Path

SEEDS = range(1, 11)
METRICS = {
    "meanResponseRttMs": "End-to-end response RTT (ms)",
    "packetResponses": "Completed UDP responses",
    "packetTimeouts": "UDP request timeouts",
    "totalOverheadBps": "Estimated total control overhead (B/s/node)",
    "globalHitRatio": "Global cache hit ratio",
    "meanTargetedResponseRttMs": "Targeted-holder response RTT (ms)",
    "meanFallbackCacheResponseRttMs": "Fallback-cache response RTT (ms)",
    "meanOriginResponseRttMs": "Origin response RTT (ms)",
}
T_CRITICAL_95 = {2: 12.706, 3: 4.303, 4: 3.182, 5: 2.776,
                 6: 2.571, 7: 2.447, 8: 2.365, 9: 2.306, 10: 2.262}


def load_row(root: Path, experiment: str, seed: int):
    path = root / experiment / f"{experiment}_seed{seed}_S1_MZCC_LRU_packet.csv"
    if not path.exists():
        raise FileNotFoundError(f"Missing expected CSV: {path}")
    with path.open(newline="", encoding="utf-8") as handle:
        rows = list(csv.DictReader(handle))
    if len(rows) != 1:
        raise ValueError(f"Expected exactly one result row in {path}, got {len(rows)}")
    row = rows[0]
    if int(row["seed"]) != seed or row["measurementMode"] != "udp_packet_rtt":
        raise ValueError(f"Seed/measurement-mode mismatch in {path}")
    return row


def mean(values):
    return sum(values) / len(values)


def paired_stats(values):
    n = len(values)
    avg = mean(values)
    if n < 2:
        return avg, float("nan"), float("nan"), float("nan")
    sd = math.sqrt(sum((x - avg) ** 2 for x in values) / (n - 1))
    half = T_CRITICAL_95.get(n, 1.96) * sd / math.sqrt(n)
    return avg, sd, avg - half, avg + half


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)

    pairs = []
    for seed in SEEDS:
        base = load_row(args.root, "E21", seed)
        proposed = load_row(args.root, "E32", seed)
        pair = {"seed": seed}
        for key in METRICS:
            pair[f"e21_{key}"] = float(base[key])
            pair[f"e32_{key}"] = float(proposed[key])
            pair[f"delta_{key}"] = float(proposed[key]) - float(base[key])
        pairs.append(pair)

    paired_path = args.output / "e21_e32_paired_by_seed.csv"
    with paired_path.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=list(pairs[0]))
        writer.writeheader()
        writer.writerows(pairs)

    lines = [
        "# E21 vs E32 — paired multi-seed pilot",
        "",
        "- Simulator: ns-3.40; mobility: S1; nodes: 50; K: 20",
        "- Packet-backed UDP content transport; native OLSR HELLO/ZCDI",
        "- Simulation: 90 s; warm-up: 60 s; seeds: 1–10",
        "- E21: DZAR without link-aware candidate filtering",
        "- E32: DZAR requiring a current symmetric OLSR one-hop neighbor",
        "- All listed differences are E32 minus E21; negative RTT/timeout/overhead is favorable.",
        "- 95% paired t-intervals are descriptive for this 10-seed campaign, not proof of generality.",
        "",
        "| Metric | E21 mean | E32 mean | Paired Δ (E32−E21) | 95% CI for Δ |",
        "|---|---:|---:|---:|---:|",
    ]
    for key, label in METRICS.items():
        a = [p[f"e21_{key}"] for p in pairs]
        b = [p[f"e32_{key}"] for p in pairs]
        d = [p[f"delta_{key}"] for p in pairs]
        delta, sd, lo, hi = paired_stats(d)
        lines.append(
            f"| {label} | {mean(a):.4f} | {mean(b):.4f} | "
            f"{delta:.4f} | [{lo:.4f}, {hi:.4f}] |"
        )
    lines += [
        "",
        "## Interpretation guardrails",
        "",
        "Do not claim a latency improvement unless the paired end-to-end response RTT "
        "difference is favorable and its uncertainty, delivery success/timeouts, and "
        "control overhead are jointly acceptable. The response-path subgroup RTTs are "
        "conditional on the observed response class and must not replace the overall RTT.",
        "",
        "This is a bounded 10-seed S1 comparison only. Broader claims require additional "
        "mobility scenarios and longer runs after this pilot passes review.",
    ]
    report = args.output / "e21_e32_paired_summary.md"
    report.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(report.read_text(encoding="utf-8"))


if __name__ == "__main__":
    main()
