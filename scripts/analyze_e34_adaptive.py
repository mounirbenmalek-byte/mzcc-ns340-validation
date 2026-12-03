#!/usr/bin/env python3
"""Paired E34 adaptive-grace comparison against fixed E32 grace values."""
import argparse
import csv
import math
from pathlib import Path

SEEDS = range(1, 11)
VARIANTS = ("F150", "F250", "F350", "ADAPT")
METRICS = ("meanResponseRttMs", "packetResponses", "packetTimeouts",
           "totalOverheadBps", "globalHitRatio", "meanTargetedResponseRttMs",
           "meanFallbackCacheResponseRttMs", "meanOriginResponseRttMs",
           "meanGraceWaitMs", "dzarTargetedRequests", "dzarFallbacks",
           "dzarNoCandidateFallbacks", "dzarGraceTimeoutFallbacks")
T95 = 2.262  # two-sided 95% t critical value, df=9


def load(path, seed):
    if not path.exists():
        raise FileNotFoundError(f"Missing result for seed {seed}: {path}")
    with path.open(newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    if len(rows) != 1:
        raise ValueError(f"Expected exactly one row in {path}; found {len(rows)}")
    row = rows[0]
    if int(row["seed"]) != seed or row["measurementMode"] != "udp_packet_rtt":
        raise ValueError(f"Seed/mode mismatch in {path}")
    return row


def ci(values):
    n = len(values)
    mean = sum(values) / n
    sd = math.sqrt(sum((v-mean)**2 for v in values)/(n-1))
    half = T95 * sd / math.sqrt(n)
    return mean, mean-half, mean+half


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", required=True, type=Path)
    ap.add_argument("--output", required=True, type=Path)
    a = ap.parse_args()
    a.output.mkdir(parents=True, exist_ok=True)

    rows = []
    data = {v: {} for v in VARIANTS}
    for v in VARIANTS:
        for seed in SEEDS:
            if v == "ADAPT":
                path = a.root/"ADAPT"/f"E34_MZCC_DZAR_ADAPTIVE_GRACE_seed{seed}_S1_MZCC_DZAR_packet.csv"
            else:
                grace = v[1:]
                path = a.root/v/f"E32_seed{seed}_S1_MZCC_LRU_packet.csv"
            data[v][seed] = load(path, seed)

    for v in VARIANTS:
        for seed in SEEDS:
            r = {"variant": v, "seed": seed}
            for m in METRICS:
                r[m] = float(data[v][seed][m])
            rows.append(r)

    with (a.output/"e34_adaptive_paired.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0]))
        w.writeheader()
        w.writerows(rows)

    lines = [
        "# E34 — Adaptive DZAR grace validation",
        "",
        "- NS-3.40; 50 nodes; S1; seeds 1–10; native OLSR HELLO/ZCDI; packet RTT.",
        "- F150/F250/F350 are fixed link-aware E32 controls.",
        "- ADAPT uses local targeted-response RTT EWMA (alpha=0.20), multiplied by 0.30 and clamped to 100–250 ms.",
        "- Startup estimate is 500 ms, giving a 150 ms initial grace period.",
        "- All comparisons are paired by seed; negative RTT delta favors ADAPT.",
        "",
        "| Variant | RTT mean (ms) | Responses | Timeouts | Mean observed grace (ms) | Overhead (B/s/node) |",
        "|---|---:|---:|---:|---:|---:|",
    ]
    for v in VARIANTS:
        rs = [r for r in rows if r["variant"] == v]
        means = {m: sum(r[m] for r in rs)/len(rs) for m in METRICS}
        lines.append(f"| {v} | {means['meanResponseRttMs']:.3f} | {means['packetResponses']:.2f} | {means['packetTimeouts']:.2f} | {means['meanGraceWaitMs']:.2f} | {means['totalOverheadBps']:.3f} |")

    lines += ["", "## Paired ADAPT differences", "",
              "| Comparator | RTT delta ADAPT−fixed (ms), 95% CI | Response delta | Timeout delta |",
              "|---|---:|---:|---:|"]
    for v in ("F150", "F250", "F350"):
        d_rtt = [float(data["ADAPT"][s]["meanResponseRttMs"]) - float(data[v][s]["meanResponseRttMs"]) for s in SEEDS]
        d_resp = [float(data["ADAPT"][s]["packetResponses"]) - float(data[v][s]["packetResponses"]) for s in SEEDS]
        d_to = [float(data["ADAPT"][s]["packetTimeouts"]) - float(data[v][s]["packetTimeouts"]) for s in SEEDS]
        m, lo, hi = ci(d_rtt)
        lines.append(f"| {v} | {m:.3f} [{lo:.3f}, {hi:.3f}] | {sum(d_resp)/len(d_resp):.2f} | {sum(d_to)/len(d_to):.2f} |")

    lines += [
        "",
        "## Promotion rule",
        "",
        "Do not promote ADAPT merely because its mean is lowest. Require a paired RTT improvement against F150 or non-inferiority within a predeclared 10 ms margin, no material response/timeout regression, and no meaningful overhead increase.",
        "If ADAPT does not outperform fixed 150 ms, retain fixed 150 ms for S1 and test fixed/adaptive policies on S2 and S3 before any global recommendation.",
        "",
        "## Integrity",
        "",
        "The script fails closed unless all 40 CSVs exist with one row each, matching seed IDs and packet-backed RTT measurement mode.",
    ]
    (a.output/"e34_adaptive_summary.md").write_text("\n".join(lines)+"\n", encoding="utf-8")
    print("\n".join(lines))


if __name__ == "__main__":
    main()
