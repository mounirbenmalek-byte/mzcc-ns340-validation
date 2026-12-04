#!/usr/bin/env python3
"""Strict paired E40 ablation: DZAR candidate symmetric-link filter ON vs OFF."""
import argparse, csv, glob, math, os, statistics
from collections import defaultdict

SEEDS = range(1, 11)
SCENARIOS = ("S1", "S2", "S3")
MODES = {
    "LINK_FILTER_OFF": {"experiment": "E19_MZCC_DZAR", "link": "0"},
    "LINK_FILTER_ON": {"experiment": "E32_MZCC_DZAR_LINK_AWARE", "link": "1"},
}
T975_DF9 = 2.262157

def fail(message):
    raise SystemExit("E40 VALIDATION ERROR: " + message)

def load_one(root, scenario, mode, seed):
    spec = MODES[mode]
    pattern = os.path.join(root, scenario, mode, f"{spec['experiment'].split('_')[0]}_seed{seed}_{scenario}_MZCC_LRU_packet.csv")
    matches = glob.glob(pattern)
    if len(matches) != 1:
        fail(f"expected one CSV for {scenario}/{mode}/seed{seed}, found {len(matches)}")
    with open(matches[0], newline="") as f:
        rows = list(csv.DictReader(f))
    if len(rows) != 1:
        fail(f"expected one summary row in {matches[0]}, found {len(rows)}")
    row = rows[0]
    checks = {
        "experiment": spec["experiment"], "policy": "MZCC_DZAR",
        "seed": str(seed), "mobility": scenario, "nNodes": "50",
        "measurementMode": "udp_packet_rtt", "nativeZcdiEnabled": "1",
        "singleResponder": "1", "packetCooperation": "1",
        "linkAwareDzar": spec["link"], "oneHopLfu": "0", "zcdiVariant": "0",
        "prioritizeHolderAdvertisements": "0", "temporalZcdiAggregation": "0",
        "adaptiveDzarGrace": "0", "dzarGraceMs": "150",
        "cacheSize": "10", "catalogSize": "1000",
    }
    for key, value in checks.items():
        if row.get(key) != value:
            fail(f"{matches[0]}: {key}={row.get(key)!r}, expected {value!r}")
    numeric = {"requestRate": 1.0, "alpha": 0.4, "W": 30.0, "zipfBeta": 0.8}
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
        fail(f"expected 60 unique CSVs, found {len(files)}")
    flow = glob.glob(os.path.join(args.root, "**", "*.flowmon.xml"), recursive=True)
    if len(flow) != 60:
        fail(f"expected 60 FlowMonitor XML traces, found {len(flow)}")

    metrics = (
        "meanResponseRttMs", "packetResponses", "packetTimeouts",
        "globalHitRatio", "totalOverheadBps", "candidateExpiredRejections",
        "candidateNonSymmetricRejections", "dzarTargetedRequests",
        "dzarGraceTimeoutFallbacks", "dzarTargetedResponses",
        "targetedResponseSamples", "meanTargetedResponseRttMs",
        "meanFallbackCacheResponseRttMs", "meanOriginResponseRttMs",
    )
    lines = [
        "# E40 — DZAR symmetric-link candidate filter ablation",
        "",
        "Paired seeds 1–10; S1/S2/S3; NS-3.40; packet-backed UDP RTT; native OLSR HELLO/ZCDI.",
        "LINK_FILTER_OFF uses E19 (linkAwareDzar=0); LINK_FILTER_ON uses E32 (linkAwareDzar=1). All other parameters are frozen, including fixed grace=150 ms, Top-K=20, cache=10, catalog=1000, requestRate=1.0, alpha=0.4, W=30, zcdiVariant=0, singleResponder and packet cooperation.",
        "",
        f"Validated CSV rows: {len(files)}; FlowMonitor traces: {len(flow)}.",
        "",
        "Delta is OFF minus ON. Negative is favorable for RTT/timeouts/overhead; positive is favorable for responses. Candidate rejection counters are diagnostic, not quality outcomes.",
        ""
    ]
    summary = []
    for scenario in SCENARIOS:
        off, on = data[scenario]["LINK_FILTER_OFF"], data[scenario]["LINK_FILTER_ON"]
        lines += [f"## {scenario}", "", "| Metric | Filter OFF | Filter ON | Paired delta (95% CI) |", "|---|---:|---:|---:|"]
        for metric in metrics:
            a = [float(off[s][metric]) for s in SEEDS]
            b = [float(on[s][metric]) for s in SEEDS]
            d = [a[i]-b[i] for i in range(10)]
            m, lo, hi = ci95(d)
            fmt = ".5f" if "Ratio" in metric else ".3f"
            lines.append(f"| {metric} | {statistics.mean(a):{fmt}} | {statistics.mean(b):{fmt}} | {m:{fmt}} [{lo:{fmt}}, {hi:{fmt}}] |")
            summary.append({"scenario":scenario,"metric":metric,"filter_off":statistics.mean(a),"filter_on":statistics.mean(b),"delta_off_minus_on":m,"ci95_low":lo,"ci95_high":hi})
        # Rates are derived from summed counts, not averages of per-seed percentages.
        off_req = sum(float(off[s]["dzarTargetedRequests"]) for s in SEEDS)
        on_req = sum(float(on[s]["dzarTargetedRequests"]) for s in SEEDS)
        off_resp = sum(float(off[s]["dzarTargetedResponses"]) for s in SEEDS)
        on_resp = sum(float(on[s]["dzarTargetedResponses"]) for s in SEEDS)
        off_to = sum(float(off[s]["dzarGraceTimeoutFallbacks"]) for s in SEEDS)
        on_to = sum(float(on[s]["dzarGraceTimeoutFallbacks"]) for s in SEEDS)
        lines += ["", "| Derived rate | Filter OFF | Filter ON |",
                  "|---|---:|---:|",
                  f"| Targeted response / targeted request | {off_resp/off_req if off_req else 0:.4f} | {on_resp/on_req if on_req else 0:.4f} |",
                  f"| Grace fallback / targeted request | {off_to/off_req if off_req else 0:.4f} | {on_to/on_req if on_req else 0:.4f} |", ""]
    with open(os.path.join(args.output,"e40_paired_summary.md"),"w") as f:
        f.write("\n".join(lines)+"\n")
    with open(os.path.join(args.output,"e40_paired_metrics.csv"),"w",newline="") as f:
        w=csv.DictWriter(f,fieldnames=list(summary[0]));w.writeheader();w.writerows(summary)
    with open(os.path.join(args.output,"e40_validation.txt"),"w") as f:
        f.write("E40 paired dataset complete: 60 CSV rows + 60 FlowMonitor traces.\n")
        f.write("No winner is declared by the analyzer; interpret paired confidence intervals and service metrics.\n")
    print("E40 validation passed: 60 paired CSV rows and 60 FlowMonitor traces.")
if __name__ == "__main__":
    main()
