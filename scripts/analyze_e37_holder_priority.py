#!/usr/bin/env python3
"""Paired E37 cache-pressure latest-snapshot vs temporal ZCDI analysis."""
import argparse, csv, math
from pathlib import Path

SEEDS = range(1, 11)
SCENARIOS = ("S1", "S2", "S3")
MODES = ("BASELINE", "HOLDER_PRIORITY")
METRICS = (
    "meanResponseRttMs", "packetResponses", "packetTimeouts",
    "totalOverheadBps", "globalHitRatio", "meanTargetedResponseRttMs",
    "meanFallbackCacheResponseRttMs", "meanOriginResponseRttMs",
    "meanGraceWaitMs", "dzarTargetedRequests", "dzarFallbacks",
    "dzarNoCandidateFallbacks", "dzarGraceTimeoutFallbacks",
    "zcdiStaleness", "cacheSize", "requestRate", "catalogSize", "zipfBeta", "K",
    "evictionDecisions", "evictionDiffLru", "evictionCandidateCount",
    "evictionPositiveZcdi", "evictionMinZoneTies", "prioritizeHolderAdvertisements", "temporalZcdiAggregation"
)
T95 = 2.262  # two-sided 95% t critical value, df=9

def load(path, seed, scenario):
    if not path.exists():
        raise FileNotFoundError(f"Missing E37 {scenario} seed {seed}: {path}")
    with path.open(newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    if len(rows) != 1:
        raise ValueError(f"Expected one result row in {path}; found {len(rows)}")
    row = rows[0]
    if int(row["seed"]) != seed or row.get("mobility") != scenario:
        raise ValueError(f"Seed/mobility mismatch in {path}")
    if (int(row["cacheSize"]) != 10 or int(row["K"]) != 20
            or abs(float(row["requestRate"])-1.0) > 1e-9
            or int(row["catalogSize"]) != 1000):
        raise ValueError(f"Unexpected E37 stress parameters in {path}")
    if row.get("measurementMode") != "udp_packet_rtt":
        raise ValueError(f"Non packet-backed RTT measurement in {path}")
    return row

def ci(values):
    n=len(values)
    mean=sum(values)/n
    sd=math.sqrt(sum((v-mean)**2 for v in values)/(n-1))
    half=T95*sd/math.sqrt(n)
    return mean, mean-half, mean+half

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("--root", required=True, type=Path)
    ap.add_argument("--output", required=True, type=Path)
    a=ap.parse_args()
    a.output.mkdir(parents=True, exist_ok=True)

    data={sc:{mode:{} for mode in MODES} for sc in SCENARIOS}
    out=[]
    for sc in SCENARIOS:
        for mode in MODES:
            for seed in SEEDS:
                matches = sorted((a.root/sc/mode).glob(f"E37_seed{seed}_{sc}_MZCC_LRU_packet.csv"))
                if len(matches) != 1:
                    raise ValueError(f"Expected exactly one CSV for {sc} {mode} seed {seed}; found {len(matches)}: {matches}")
                row=load(matches[0],seed,sc)
                if row.get("policy") != "MZCC_DZAR":
                    raise ValueError(f"Unexpected policy in {matches[0]}: {row.get('policy')}")
                expected_experiment = (
                    "E37_HOLDER_PRIORITY" if mode == "HOLDER_PRIORITY"
                    else "E37_BASELINE"
                )
                if row.get("experiment") != expected_experiment:
                    raise ValueError(
                        f"Mode/experiment mismatch in {matches[0]}: "
                        f"{row.get('experiment')} != {expected_experiment}"
                    )
                if int(row.get("nativeZcdiEnabled", "0")) != 1:
                    raise ValueError(f"Native ZCDI disabled in {matches[0]}")
                expected_holder_priority = 1 if mode == "HOLDER_PRIORITY" else 0
                if int(row.get("prioritizeHolderAdvertisements", "-1")) != expected_holder_priority:
                    raise ValueError(f"Holder-priority flag mismatch in {matches[0]}")
                if int(row.get("temporalZcdiAggregation", "1")) != 0:
                    raise ValueError(f"E37 must isolate latest-snapshot mode in {matches[0]}")
                data[sc][mode][seed]=row
                rec={"scenario":sc,"mode":mode,"seed":seed}
                for metric in METRICS:
                    rec[metric]=float(row[metric])
                out.append(rec)

    with (a.output/"e37_holder_priority_paired.csv").open("w",newline="",encoding="utf-8") as f:
        w=csv.DictWriter(f,fieldnames=list(out[0]))
        w.writeheader()
        w.writerows(out)

    lines=[
        "# E37 — Local-holder advertisement priority under cache pressure",
        "",
        "- NS-3.40; 50 nodes; seeds 1–10; native OLSR HELLO/ZCDI; packet-backed UDP RTT; catalog=1000; cache=10; requestRate=1.0 req/s/node.",
        "- BASELINE reproduces the current demand/access-ranked Top-K advertisement.",
        "- HOLDER_PRIORITY keeps latest-snapshot behavior but prioritizes locally held cache objects before demand-only entries in the advertised Top-K.",
        "- The OLSR receive queue is bounded at 256 records; any queue overflow invalidates the campaign.",
        "- Both modes use the same per-scenario DZAR grace policy: fixed 150 ms for S1/S2 and adaptive E34 grace for S3.",
        "- S1/S2/S3 are reported separately; no cross-scenario pooling.",
        "",
        "| Scenario | Mode | RTT (ms) | Responses | Timeouts | Hit ratio | Staleness | Overhead | Evictions | Diff-LRU | Candidates | Positive ZCDI | Min-zone ties |",
        "|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|"
    ]
    for sc in SCENARIOS:
        for mode in MODES:
            rs=[r for r in out if r["scenario"]==sc and r["mode"]==mode]
            mean=lambda m: sum(r[m] for r in rs)/len(rs)
            lines.append(
                f"| {sc} | {mode} | {mean('meanResponseRttMs'):.3f} | "
                f"{mean('packetResponses'):.2f} | {mean('packetTimeouts'):.2f} | "
                f"{mean('globalHitRatio'):.4f} | {mean('zcdiStaleness'):.4f} | "
                f"{mean('totalOverheadBps'):.3f} | {mean('evictionDecisions'):.2f} | "
                f"{mean('evictionDiffLru'):.2f} | {mean('evictionCandidateCount'):.2f} | "
                f"{mean('evictionPositiveZcdi'):.2f} | {mean('evictionMinZoneTies'):.2f} |"
            )

    lines += [
        "",
        "## Paired HOLDER_PRIORITY − BASELINE differences",
        "",
        "| Scenario | RTT delta (ms), 95% CI | Response delta | Timeout delta | Overhead delta (B/s/node) |",
        "|---|---:|---:|---:|---:|"
    ]
    for sc in SCENARIOS:
        delta=lambda metric: [
            float(data[sc]["HOLDER_PRIORITY"][seed][metric])-
            float(data[sc]["BASELINE"][seed][metric]) for seed in SEEDS
        ]
        m,lo,hi=ci(delta("meanResponseRttMs"))
        dr=delta("packetResponses")
        dt=delta("packetTimeouts")
        do=delta("totalOverheadBps")
        lines.append(
            f"| {sc} | {m:.3f} [{lo:.3f}, {hi:.3f}] | "
            f"{sum(dr)/10:.2f} | {sum(dt)/10:.2f} | {sum(do)/10:.3f} |"
        )

    lines += [
        "",
        "## Paired cache-decision diagnostics (HOLDER_PRIORITY − BASELINE)",
        "",
        "| Scenario | Evictions delta (95% CI) | Diff-LRU delta | Positive-ZCDI delta | Hit-ratio delta |",
        "|---|---:|---:|---:|---:|"
    ]
    for sc in SCENARIOS:
        delta=lambda metric: [
            float(data[sc]["HOLDER_PRIORITY"][seed][metric]) -
            float(data[sc]["BASELINE"][seed][metric]) for seed in SEEDS
        ]
        em,elo,ehi=ci(delta("evictionDecisions"))
        dl=delta("evictionDiffLru")
        zp=delta("evictionPositiveZcdi")
        hr=delta("globalHitRatio")
        lines.append(
            f"| {sc} | {em:.2f} [{elo:.2f}, {ehi:.2f}] | "
            f"{sum(dl)/10:.2f} | {sum(zp)/10:.2f} | {sum(hr)/10:.5f} |"
        )

    lines += [
        "",
        "## Decision rules",
        "",
        "- Negative RTT delta favors HOLDER_PRIORITY.",
        "- Predeclared RTT non-inferiority margin: +10 ms; assess each mobility scenario independently.",
        "- Promote holder-priority only if its paired RTT interval supports superiority or non-inferiority, with no material regression in completed responses, timeouts, or overhead.",
        "- A lower mean alone is insufficient; inspect paired confidence intervals and all guardrails.",
        "- If holder-priority fails in a scenario, retain the baseline Top-K ordering for that scenario and inspect candidate coverage and control overhead.",
        "",
        "## Integrity",
        "",
        "Analysis fails closed unless all 60 CSVs exist, contain exactly one row, match the requested seed/scenario, and use packet-backed UDP RTT."
    ]
    (a.output/"e37_holder_priority_summary.md").write_text("\n".join(lines)+"\n",encoding="utf-8")
    print("\n".join(lines))

if __name__=="__main__":
    main()
