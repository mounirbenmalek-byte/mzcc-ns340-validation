#!/usr/bin/env python3
"""Paired E35 DZAR validation across S2/S3 mobility profiles."""
import argparse, csv, math
from pathlib import Path

SEEDS = range(1, 11)
SCENARIOS = ("S2", "S3")
VARIANTS = ("F150", "F250", "ADAPT")
METRICS = ("meanResponseRttMs", "packetResponses", "packetTimeouts",
           "totalOverheadBps", "globalHitRatio", "meanTargetedResponseRttMs",
           "meanFallbackCacheResponseRttMs", "meanOriginResponseRttMs",
           "meanGraceWaitMs", "dzarTargetedRequests", "dzarFallbacks",
           "dzarNoCandidateFallbacks", "dzarGraceTimeoutFallbacks")
T95 = 2.262

def load(path, seed, scenario):
    if not path.exists():
        raise FileNotFoundError(f"Missing {scenario} seed {seed}: {path}")
    with path.open(newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    if len(rows) != 1:
        raise ValueError(f"Expected exactly one row in {path}; got {len(rows)}")
    row = rows[0]
    if int(row["seed"]) != seed or row.get("mobility") != scenario:
        raise ValueError(f"Seed/mobility mismatch in {path}: {row.get('seed')}/{row.get('mobility')}")
    if row["measurementMode"] != "udp_packet_rtt":
        raise ValueError(f"Non-packet RTT data in {path}")
    return row

def ci(values):
    n=len(values); mean=sum(values)/n
    sd=math.sqrt(sum((v-mean)**2 for v in values)/(n-1))
    h=T95*sd/math.sqrt(n)
    return mean, mean-h, mean+h

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("--root", required=True, type=Path)
    ap.add_argument("--output", required=True, type=Path)
    a=ap.parse_args(); a.output.mkdir(parents=True, exist_ok=True)
    data={}
    for scenario in SCENARIOS:
        data[scenario]={}
        for variant in VARIANTS:
            data[scenario][variant]={}
            for seed in SEEDS:
                if variant=="ADAPT":
                    path=a.root/scenario/variant/f"E34_seed{seed}_{scenario}_MZCC_LRU_packet.csv"
                else:
                    path=a.root/scenario/variant/f"E32_seed{seed}_{scenario}_MZCC_LRU_packet.csv"
                data[scenario][variant][seed]=load(path,seed,scenario)

    out=[]
    for scenario in SCENARIOS:
        for variant in VARIANTS:
            for seed in SEEDS:
                row={"scenario":scenario,"variant":variant,"seed":seed}
                for metric in METRICS:
                    row[metric]=float(data[scenario][variant][seed][metric])
                out.append(row)
    with (a.output/"e35_s2_s3_paired.csv").open("w",newline="",encoding="utf-8") as f:
        w=csv.DictWriter(f,fieldnames=list(out[0])); w.writeheader(); w.writerows(out)

    lines=[
      "# E35 — DZAR mobility robustness: S2 and S3","",
      "- NS-3.40; 50 nodes; seeds 1–10; packet-backed UDP RTT; native OLSR HELLO/ZCDI.",
      "- S2: urban traffic mobility (2–8 m/s; pauses 10–60 s).",
      "- S3: vehicular mobility (8–20 m/s; pauses 2–20 s).",
      "- F150/F250 are fixed link-aware E32 controls; ADAPT is E34 local EWMA.",
      "- Each scenario is analyzed separately; no pooling S2 and S3.",
      "",
      "| Scenario | Variant | RTT mean (ms) | Responses | Timeouts | Grace wait (ms) | Overhead (B/s/node) |",
      "|---|---|---:|---:|---:|---:|---:|"
    ]
    for sc in SCENARIOS:
      for v in VARIANTS:
        rs=[r for r in out if r["scenario"]==sc and r["variant"]==v]
        means={m:sum(r[m] for r in rs)/len(rs) for m in METRICS}
        lines.append(f"| {sc} | {v} | {means['meanResponseRttMs']:.3f} | {means['packetResponses']:.2f} | {means['packetTimeouts']:.2f} | {means['meanGraceWaitMs']:.2f} | {means['totalOverheadBps']:.3f} |")
    lines += ["","## Paired differences: ADAPT minus fixed control","","| Scenario | Comparator | RTT delta (ms), 95% CI | Response delta | Timeout delta |","|---|---|---:|---:|---:|"]
    for sc in SCENARIOS:
      for v in ("F150","F250"):
        d=[float(data[sc]["ADAPT"][s]["meanResponseRttMs"])-float(data[sc][v][s]["meanResponseRttMs"]) for s in SEEDS]
        dr=[float(data[sc]["ADAPT"][s]["packetResponses"])-float(data[sc][v][s]["packetResponses"]) for s in SEEDS]
        dt=[float(data[sc]["ADAPT"][s]["packetTimeouts"])-float(data[sc][v][s]["packetTimeouts"]) for s in SEEDS]
        m,lo,hi=ci(d)
        lines.append(f"| {sc} | {v} | {m:.3f} [{lo:.3f}, {hi:.3f}] | {sum(dr)/10:.2f} | {sum(dt)/10:.2f} |")
    lines += [
      "","## Interpretation rules","",
      "- Negative RTT delta favors adaptive DZAR.",
      "- Treat S2 and S3 independently; do not claim generalization from one scenario.",
      "- Promote ADAPT only if it improves or is non-inferior to F150 within the predeclared 10 ms margin, without material response, timeout or overhead regression.",
      "- If ADAPT fails in either scenario, retain the best validated fixed setting for that scenario and investigate link-change/neighbor-staleness effects.",
      "",
      "## Integrity","",
      "The analysis fails closed unless all 60 CSVs exist, each has one row, matching seed and mobility labels, and packet-backed RTT measurement."
    ]
    (a.output/"e35_s2_s3_summary.md").write_text("\n".join(lines)+"\n",encoding="utf-8")
    print("\n".join(lines))

if __name__=="__main__": main()
