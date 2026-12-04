#!/usr/bin/env python3
"""Strict paired E39 analysis: coordinator-based MZCC-TR vs distributed MZCC-1H."""
import argparse, csv, glob, math, os, statistics
from collections import defaultdict

SEEDS = range(1, 11)
SCENARIOS = ("S1", "S2", "S3")
MODES = {
    "MZCC_TR": {"experiment": "E39_MZCC_TR", "policy": "MZCC_LRU"},
    "MZCC_1H": {"experiment": "E39_MZCC_1H", "policy": "MZCC_1H"},
}
T975_DF9 = 2.262157

def fail(message):
    raise SystemExit("E39 VALIDATION ERROR: " + message)

def load_one(root, scenario, mode, seed):
    exp = MODES[mode]["experiment"]
    pattern = os.path.join(root, scenario, mode, f"{exp}_seed{seed}_{scenario}_*_packet.csv")
    matches = glob.glob(pattern)
    if len(matches) != 1:
        fail(f"expected one CSV for {scenario}/{mode}/seed{seed}, found {len(matches)}")
    with open(matches[0], newline="") as f:
        rows = list(csv.DictReader(f))
    if len(rows) != 1:
        fail(f"expected one summary row in {matches[0]}, found {len(rows)}")
    row = rows[0]
    checks = {
        "experiment": exp, "policy": MODES[mode]["policy"],
        "seed": str(seed), "mobility": scenario, "nNodes": "50",
        "measurementMode": "udp_packet_rtt", "nativeZcdiEnabled": "1",
        "singleResponder": "1", "packetCooperation": "1",
        "linkAwareDzar": "0", "oneHopLfu": "0", "zcdiVariant": "0",
        "cacheSize": "10", "catalogSize": "1000",
        "prioritizeHolderAdvertisements": "0",
        "temporalZcdiAggregation": "0", "adaptiveDzarGrace": "0",
    }
    for key, value in checks.items():
        if row.get(key) != value:
            fail(f"{matches[0]}: {key}={row.get(key)!r}, expected {value!r}")
    numeric = {"requestRate": 1.0, "alpha": 0.4, "W": 30.0,
               "zipfBeta": 0.8, "dzarGraceMs": 150.0}
    for key, value in numeric.items():
        if abs(float(row[key]) - value) > 1e-9:
            fail(f"{matches[0]}: {key}={row[key]!r}, expected {value}")
    if int(row["K"]) != 20:
        fail(f"{matches[0]}: K mismatch")
    return row, matches[0]

def ci95(values):
    mean = statistics.mean(values)
    half = T975_DF9 * statistics.stdev(values) / math.sqrt(len(values))
    return mean, mean-half, mean+half

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", required=True)
    ap.add_argument("--output", required=True)
    args = ap.parse_args()
    os.makedirs(args.output, exist_ok=True)
    data, files = defaultdict(dict), []
    for scenario in SCENARIOS:
        for mode in MODES:
            for seed in SEEDS:
                row, path = load_one(args.root, scenario, mode, seed)
                data[scenario].setdefault(mode, {})[seed] = row
                files.append(path)
    if len(files) != 60 or len(set(files)) != 60:
        fail(f"expected 60 unique paired CSVs, found {len(files)}")
    flow = glob.glob(os.path.join(args.root, "**", "*.flowmon.xml"), recursive=True)
    if len(flow) != 60:
        fail(f"expected 60 FlowMonitor XML traces, found {len(flow)}")
    metrics = ("meanResponseRttMs", "packetResponses", "packetTimeouts",
               "globalHitRatio", "zoneHitRatio", "totalOverheadBps",
               "zcdiStaleness", "meanTargetedResponseRttMs",
               "meanFallbackCacheResponseRttMs", "meanOriginResponseRttMs")
    lines = [
        "# E39 — MZCC-TR vs MZCC-1H",
        "",
        "Paired seeds 1–10; S1/S2/S3; native OLSR HELLO/ZCDI; packet-backed UDP RTT.",
        "MZCC-TR is operationalized as the legacy coordinator-based MZCC_LRU policy; MZCC-1H is the fully distributed MZCC_1H policy. Both use identical cache, catalogue, demand, Top-K, single-responder and packet-cooperation settings. DZAR, one-hop LFU, temporal aggregation and holder-priority are disabled.",
        "",
        f"Validated CSV rows: {len(files)}; FlowMonitor traces: {len(flow)}.",
        "",
        "Delta is MZCC-1H minus MZCC-TR. Negative is favorable for RTT/timeouts/overhead; positive is favorable for responses/hit ratios.",
        ""
    ]
    summary = []
    for scenario in SCENARIOS:
        lines += [f"## {scenario}", "", "| Metric | MZCC-TR | MZCC-1H | Paired delta (95% CI) |", "|---|---:|---:|---:|"]
        tr, one = data[scenario]["MZCC_TR"], data[scenario]["MZCC_1H"]
        for metric in metrics:
            a = [float(tr[s][metric]) for s in SEEDS]
            b = [float(one[s][metric]) for s in SEEDS]
            d = [b[i]-a[i] for i in range(10)]
            m, lo, hi = ci95(d)
            fmt = ".5f" if "Ratio" in metric or metric == "zcdiStaleness" else ".3f"
            lines.append(f"| {metric} | {statistics.mean(a):{fmt}} | {statistics.mean(b):{fmt}} | {m:{fmt}} [{lo:{fmt}}, {hi:{fmt}}] |")
            summary.append({"scenario":scenario,"metric":metric,"tr":statistics.mean(a),"onehop":statistics.mean(b),"delta":m,"ci95_low":lo,"ci95_high":hi})
        lines.append("")
    with open(os.path.join(args.output,"e39_paired_summary.md"),"w") as f:
        f.write("\n".join(lines)+"\n")
    with open(os.path.join(args.output,"e39_paired_metrics.csv"),"w",newline="") as f:
        w=csv.DictWriter(f,fieldnames=list(summary[0]));w.writeheader();w.writerows(summary)
    with open(os.path.join(args.output,"e39_validation.txt"),"w") as f:
        f.write("E39 paired dataset complete: 60 CSV rows + 60 FlowMonitor traces.\n")
        f.write("No winner is declared by the analyzer; interpret paired confidence intervals and service metrics.\n")
    print("E39 validation passed: 60 paired CSV rows and 60 FlowMonitor traces.")
if __name__ == "__main__":
    main()
