#!/usr/bin/env python3
"""Strict paired analysis for E38: MZCC-1H without DZAR vs link-aware DZAR."""
import argparse, csv, glob, math, os, statistics, sys
from collections import defaultdict

SEEDS = range(1, 11)
SCENARIOS = ("S1", "S2", "S3")
MODES = {
    "MZCC_1H": {"exp_prefix": "E31_", "policy": "MZCC_1H", "link": 0},
    "DZAR": {"exp_prefix": "E32_", "policy": "MZCC_DZAR", "link": 1},
}
T975_DF9 = 2.262157

def fail(message):
    raise SystemExit("E38 VALIDATION ERROR: " + message)

def one_csv(root, scenario, mode, seed):
    prefix = "E31" if mode == "MZCC_1H" else "E32"
    pattern = os.path.join(root, scenario, mode, f"{prefix}_seed{seed}_{scenario}_*_packet.csv")
    matches = glob.glob(pattern)
    if len(matches) != 1:
        fail(f"expected exactly one CSV for {scenario}/{mode}/seed{seed}, found {len(matches)}: {matches}")
    with open(matches[0], newline="") as f:
        rows = list(csv.DictReader(f))
    if len(rows) != 1:
        fail(f"expected one summary row in {matches[0]}, found {len(rows)}")
    row = rows[0]
    expected = MODES[mode]
    checks = {
        "seed": str(seed), "mobility": scenario, "policy": expected["policy"],
        "measurementMode": "udp_packet_rtt", "nativeZcdiEnabled": "1",
        "singleResponder": "1", "packetCooperation": "1",
        "linkAwareDzar": str(expected["link"]), "oneHopLfu": "0",
        "zcdiVariant": "0", "cacheSize": "10", "requestRate": "1",
        "catalogSize": "1000", "K": "20", "prioritizeHolderAdvertisements": "0",
        "temporalZcdiAggregation": "0", "adaptiveDzarGrace": "0",
    }
    for key, value in checks.items():
        if row.get(key) != value:
            fail(f"{matches[0]}: {key}={row.get(key)!r}, expected {value!r}")
    if not row.get("experiment", "").startswith(expected["exp_prefix"]):
        fail(f"{matches[0]}: unexpected experiment identity {row.get('experiment')!r}")
    numeric_checks = {
        "requestRate": 1.0, "alpha": 0.4, "W": 30.0,
        "zipfBeta": 0.8, "dzarGraceMs": 150.0,
    }
    for key, value in numeric_checks.items():
        if abs(float(row[key]) - value) > 1e-9:
            fail(f"{matches[0]}: {key}={row[key]!r}, expected {value}")
    if int(row["nNodes"]) != 50 or row["mobility"] not in SCENARIOS:
        fail(f"{matches[0]}: node count or mobility mismatch")
    return row, matches[0]

def mean_ci(values):
    n = len(values)
    mean = statistics.mean(values)
    if n < 2:
        return mean, float("nan"), float("nan")
    half = T975_DF9 * statistics.stdev(values) / math.sqrt(n)
    return mean, mean-half, mean+half

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", required=True)
    ap.add_argument("--output", required=True)
    args = ap.parse_args()
    os.makedirs(args.output, exist_ok=True)
    data = defaultdict(dict)
    files = []
    for scenario in SCENARIOS:
        for mode in MODES:
            for seed in SEEDS:
                row, path = one_csv(args.root, scenario, mode, seed)
                data[scenario].setdefault(mode, {})[seed] = row
                files.append(path)
    if len(files) != 60 or len(set(files)) != 60:
        fail(f"expected 60 unique CSVs, found {len(files)}")
    flow = glob.glob(os.path.join(args.root, "**", "*.flowmon.xml"), recursive=True)
    if len(flow) != 60:
        fail(f"expected 60 FlowMonitor XML traces, found {len(flow)}")
    metrics = (
        "meanResponseRttMs", "packetResponses", "packetTimeouts",
        "globalHitRatio", "zoneHitRatio", "totalOverheadBps",
        "zcdiStaleness", "meanTargetedResponseRttMs",
        "meanFallbackCacheResponseRttMs", "meanOriginResponseRttMs",
        "evictionDecisions", "evictionDiffLru", "evictionCandidateCount",
    )
    lines = [
        "# E38 — MZCC-1H without DZAR vs link-aware DZAR",
        "",
        "Paired seeds 1–10; S1/S2/S3; packet-backed UDP RTT; native OLSR HELLO/ZCDI.",
        "Both modes use cache=10, catalog=1000, requestRate=1.0, K=20, alpha=0.4, W=30, singleResponder=1, packetCooperation=1, oneHopLfu=0 and zcdiVariant=0. DZAR uses a fixed 150 ms grace. E38 is a controlled comparison, not a claim that either mode is superior.",
        "",
        f"Validated CSV rows: {len(files)}; FlowMonitor traces: {len(flow)}.",
        "",
        "Negative delta (MZCC-1H minus DZAR) favors MZCC-1H for RTT, timeouts and overhead; positive delta favors MZCC-1H for responses and hit ratios.",
        "",
    ]
    summary = []
    for scenario in SCENARIOS:
        a = data[scenario]["MZCC_1H"]
        b = data[scenario]["DZAR"]
        lines += [f"## {scenario}", "", "| Metric | MZCC-1H | DZAR | Paired delta (95% CI) |", "|---|---:|---:|---:|"]
        for metric in metrics:
            av = [float(a[s][metric]) for s in SEEDS]
            bv = [float(b[s][metric]) for s in SEEDS]
            delta = [av[i] - bv[i] for i in range(10)]
            m, lo, hi = mean_ci(delta)
            fmt = ".5f" if "Ratio" in metric or metric == "zcdiStaleness" else ".3f"
            lines.append(f"| {metric} | {statistics.mean(av):{fmt}} | {statistics.mean(bv):{fmt}} | {m:{fmt}} [{lo:{fmt}}, {hi:{fmt}}] |")
            summary.append({"scenario":scenario,"metric":metric,"m1h":statistics.mean(av),"dzar":statistics.mean(bv),"delta":m,"lo":lo,"hi":hi})
        lines.append("")
    with open(os.path.join(args.output, "e38_paired_summary.md"), "w") as f:
        f.write("\n".join(lines) + "\n")
    with open(os.path.join(args.output, "e38_paired_metrics.csv"), "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(summary[0]))
        w.writeheader(); w.writerows(summary)
    # Conservative predeclared screen: RTT upper CI <= +10 ms in every scenario,
    # responses no worse than -5%, timeouts no more than +5%, hit ratio no worse than -0.01,
    # and control overhead no more than +5%. Final judgement still requires review.
    rtt_ok = all(x["hi"] <= 10.0 for x in summary if x["metric"] == "meanResponseRttMs")
    resp_ok = all(x["delta"] >= -0.05*x["dzar"] for x in summary if x["metric"] == "packetResponses")
    timeout_ok = all(x["delta"] <= 0.05*x["dzar"] for x in summary if x["metric"] == "packetTimeouts")
    hit_ok = all(x["delta"] >= -0.01 for x in summary if x["metric"] == "globalHitRatio")
    oh_ok = all(x["delta"] <= 0.05*x["dzar"] for x in summary if x["metric"] == "totalOverheadBps")
    with open(os.path.join(args.output, "e38_acceptance.txt"), "w") as f:
        f.write(f"RTT_noninferiority_10ms={rtt_ok}\nresponses_noninferiority_5pct={resp_ok}\ntimeouts_noninferiority_5pct={timeout_ok}\nhit_ratio_noninferiority_0.01={hit_ok}\noverhead_noninferiority_5pct={oh_ok}\n")
        f.write("These are screening gates; no mode is declared superior by this script alone.\n")
    print(f"E38 analysis complete: {len(files)} paired CSVs and {len(flow)} FlowMonitor traces.")
    print(f"Screen: RTT={rtt_ok}, responses={resp_ok}, timeouts={timeout_ok}, hit={hit_ok}, overhead={oh_ok}")

if __name__ == "__main__":
    main()
