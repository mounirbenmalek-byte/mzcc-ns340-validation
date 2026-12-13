#!/usr/bin/env python3
"""Paired E33 grace-period sweep for link-aware DZAR (NS-3.40)."""
import argparse
import csv
import math
from pathlib import Path

SEEDS = range(1, 11)
GRACES = (150, 250, 350, 500)
METRICS = {
    "meanResponseRttMs": "End-to-end response RTT (ms)",
    "packetResponses": "Completed UDP responses",
    "packetTimeouts": "UDP request timeouts",
    "totalOverheadBps": "Estimated control overhead (B/s/node)",
    "globalHitRatio": "Global cache hit ratio",
    "meanTargetedResponseRttMs": "Targeted response RTT (ms)",
    "meanFallbackCacheResponseRttMs": "Fallback-cache response RTT (ms)",
    "meanOriginResponseRttMs": "Origin response RTT (ms)",
    "meanGraceWaitMs": "Observed grace wait (ms)",
    "dzarTargetedRequests": "Targeted requests",
    "dzarFallbacks": "All fallbacks",
    "dzarNoCandidateFallbacks": "No-candidate fallbacks",
    "dzarGraceTimeoutFallbacks": "Grace-timeout fallbacks",
}
T95 = {2:12.706, 3:4.303, 4:3.182, 5:2.776, 6:2.571,
       7:2.447, 8:2.365, 9:2.306, 10:2.262}


def read_row(path: Path, seed: int):
    if not path.exists():
        raise FileNotFoundError(f"Missing CSV for seed {seed}: {path}")
    with path.open(newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    if len(rows) != 1:
        raise ValueError(f"Expected one row in {path}, got {len(rows)}")
    row = rows[0]
    if int(row["seed"]) != seed or row["measurementMode"] != "udp_packet_rtt":
        raise ValueError(f"Seed or measurement mode mismatch: {path}")
    return row


def stats(values):
    n = len(values)
    avg = sum(values) / n
    if n < 2:
        return avg, float("nan"), float("nan")
    sd = math.sqrt(sum((x-avg)**2 for x in values)/(n-1))
    half = T95[n] * sd / math.sqrt(n)
    return avg, avg-half, avg+half


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", required=True, type=Path)
    ap.add_argument("--output", required=True, type=Path)
    args = ap.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)

    baseline = {seed: read_row(args.root/"E21"/f"E21_seed{seed}_S1_MZCC_LRU_packet.csv", seed)
                for seed in SEEDS}
    data = {g: {seed: read_row(args.root/f"G{g}"/f"E32_seed{seed}_S1_MZCC_LRU_packet.csv", seed)
                for seed in SEEDS} for g in GRACES}

    rows = []
    for g in GRACES:
        for seed in SEEDS:
            row = {"grace_ms": g, "seed": seed}
            for metric in METRICS:
                row[f"e21_{metric}"] = float(baseline[seed][metric])
                row[f"e32_{metric}"] = float(data[g][seed][metric])
                row[f"delta_{metric}"] = row[f"e32_{metric}"] - row[f"e21_{metric}"]
            rows.append(row)

    with (args.output/"e33_grace_sweep_paired.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0]))
        w.writeheader()
        w.writerows(rows)

    lines = [
        "# E33 — Link-aware DZAR grace-period optimization",
        "",
        "- NS-3.40; 50 nodes; S1; seeds 1–10; matched E21 baseline.",
        "- E21 is the non-link-aware DZAR diagnostic; E32 uses symmetric OLSR neighbor filtering.",
        "- E32 grace periods tested: 150, 250, 350 and 500 ms.",
        "- Differences are paired per seed (E32 grace variant minus E21).",
        "- Negative RTT and timeout deltas are favorable; response and overhead metrics require joint interpretation.",
        "- 95% paired t-intervals are descriptive for this bounded S1 campaign.",
        "",
        "| Grace | E2E RTT mean (ms) | Δ vs E21 (95% CI) | Paired Δ vs E32-350 (95% CI) | Responses | Timeouts | Overhead (B/s/node) | Fallbacks |",
        "|---:|---:|---:|---:|---:|---:|---:|---:|",
    ]
    summaries = {}
    reference_350 = {seed: float(data[350][seed]["meanResponseRttMs"]) for seed in SEEDS}
    for g in GRACES:
        rs = [r for r in rows if r["grace_ms"] == g]
        rtt = [r["e32_meanResponseRttMs"] for r in rs]
        delta = [r["delta_meanResponseRttMs"] for r in rs]
        d, lo, hi = stats(delta)
        delta_350 = [float(data[g][seed]["meanResponseRttMs"]) - reference_350[seed] for seed in SEEDS]
        d350, lo350, hi350 = stats(delta_350)
        summaries[g] = d
        responses = sum(r["e32_packetResponses"] for r in rs)/len(rs)
        timeouts = sum(r["e32_packetTimeouts"] for r in rs)/len(rs)
        overhead = sum(r["e32_totalOverheadBps"] for r in rs)/len(rs)
        fallbacks = sum(r["e32_dzarFallbacks"] for r in rs)/len(rs)
        lines.append(f"| {g} | {sum(rtt)/len(rtt):.3f} | {d:.3f} [{lo:.3f}, {hi:.3f}] | {d350:.3f} [{lo350:.3f}, {hi350:.3f}] | {responses:.2f} | {timeouts:.2f} | {overhead:.3f} | {fallbacks:.2f} |")

    best = min(GRACES, key=lambda g: sum(r["e32_meanResponseRttMs"] for r in rows if r["grace_ms"] == g)/len(SEEDS))
    lines += [
        "",
        "## Decision rule",
        "",
        f"The lowest observed mean RTT in this sweep is at {best} ms. This is a candidate setting only, not an automatic promotion.",
        "Promote a grace value only if its paired RTT interval versus the 350 ms E32 reference supports improvement, packet responses/timeouts do not materially worsen, and control overhead remains acceptable.",
        "If intervals overlap substantially, retain 350 ms and extend validation to S2/S3 rather than overfitting S1.",
        "",
        "## Data integrity",
        "",
        "All 10 seeds are required for every grace value and for E21. The script fails closed on missing CSVs, duplicate rows, wrong seed IDs or non-packet RTT measurements.",
    ]
    (args.output/"e33_grace_sweep_summary.md").write_text("\n".join(lines)+"\n", encoding="utf-8")
    print("\n".join(lines))


if __name__ == "__main__":
    main()
