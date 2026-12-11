#!/usr/bin/env python3
"""Structural and descriptive validator for selected-peer failover under MANET mobility."""

import argparse
import csv
import json
import re
import sys
from collections import Counter
from pathlib import Path

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", required=True, type=Path)
    ap.add_argument("--seeds", default="1,2,3,4,5")
    ap.add_argument("--mobilities", default="S1,S2,S3")
    ap.add_argument("--nodes", type=int, default=50)
    args = ap.parse_args()

    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from validate_delivery_trace import validate

    report = {"seeds": [int(x) for x in args.seeds.split(",")],
              "mobilities": args.mobilities.split(","), "nodes": args.nodes,
              "runs": {}, "summary": {}}
    for mobility in report["mobilities"]:
        rows = []
        for seed in report["seeds"]:
            folder = args.root / f"{mobility}_seed{seed}"
            traces = sorted(folder.glob("*_node*_request_events.csv"))
            if len(traces) != args.nodes:
                raise SystemExit(f"FAIL {mobility} seed {seed}: expected {args.nodes} node traces, found {len(traces)}")
            merged = folder / "merged_request_events.csv"
            with merged.open("w", newline="", encoding="utf-8") as target:
                writer = None
                for path in traces:
                    with path.open("r", newline="", encoding="utf-8-sig") as source:
                        reader = csv.DictReader(source)
                        if not reader.fieldnames:
                            raise SystemExit(f"FAIL {path}: missing CSV header")
                        if writer is None:
                            writer = csv.DictWriter(target, fieldnames=reader.fieldnames)
                            writer.writeheader()
                        elif reader.fieldnames != writer.fieldnames:
                            raise SystemExit(f"FAIL {path}: inconsistent CSV header")
                        writer.writerows(reader)

            trace_result = validate(merged, expected_nodes=args.nodes)
            if trace_result["status"] != "PASS":
                raise SystemExit(f"FAIL {mobility} seed {seed}: trace validation {trace_result}")

            events = Counter()
            terminal = Counter()
            runtime_start = runtime_stop = 0
            with merged.open("r", newline="", encoding="utf-8-sig") as stream:
                for row in csv.DictReader(stream):
                    event = row["event"]
                    events[event] += 1
                    if event == "terminal":
                        terminal[row["terminal_state"]] += 1
                    elif event == "runtime_started":
                        runtime_start += 1
                    elif event == "runtime_stopped":
                        runtime_stop += 1
            if runtime_start != args.nodes or runtime_stop != args.nodes:
                raise SystemExit(f"FAIL {mobility} seed {seed}: runtime markers {runtime_start}/{runtime_stop}")

            packets = sorted(folder.glob("*_packet.csv"))
            if len(packets) != 1:
                raise SystemExit(f"FAIL {mobility} seed {seed}: expected one packet summary CSV, found {len(packets)}")
            with packets[0].open("r", newline="", encoding="utf-8-sig") as stream:
                summary = next(csv.DictReader(stream))

            requests = events["request_started"]
            peer_delivered = terminal["peer_delivered"]
            origin_delivered = terminal["origin_delivered"]
            success = peer_delivered + origin_delivered
            item = {
                "requests": requests,
                "peer_delivered": peer_delivered,
                "origin_delivered": origin_delivered,
                "failed_timeout": terminal["failed_timeout"],
                "cancelled": terminal["cancelled"],
                "success_rate": success / requests if requests else 0.0,
                "selected_peer_drops": int(summary["injectedPeerResponseDrops"]),
                "peer_retry_events": events["peer_retry_sent"],
                "peer_responses": events["peer_response_received"],
                "origin_requests": events["origin_request_sent"],
                "mean_latency_ms": float(summary["meanLatencyMs"]),
                "mean_response_rtt_ms": float(summary["meanResponseRttMs"]),
                "control_app_bytes": int(summary["mzccUdpControlAppBytes"]),
                "control_app_bps_per_node": float(summary["mzccUdpControlAppBpsPerNode"]),
                "zone_hit_ratio": float(summary["zoneHitRatio"]),
                "trace_rows": trace_result["rows"],
                "coordinator_events": 0,
            }
            report["runs"][f"{mobility}_seed{seed}"] = item
            rows.append(item)
            print(f"{mobility} seed={seed}: requests={requests} success={item['success_rate']:.2%} "
                  f"peer={peer_delivered} origin={origin_delivered} failed={terminal['failed_timeout']} "
                  f"cancelled={terminal['cancelled']} retries={events['peer_retry_sent']} "
                  f"origin_requests={events['origin_request_sent']}")

        drops = sum(x["selected_peer_drops"] for x in rows)
        if drops <= 0:
            raise SystemExit(f"FAIL {mobility}: no selected-peer failure was injected in this mobility group")
        n = len(rows)
        report["summary"][mobility] = {
            "runs": n,
            "total_requests": sum(x["requests"] for x in rows),
            "total_peer_deliveries": sum(x["peer_delivered"] for x in rows),
            "total_origin_deliveries": sum(x["origin_delivered"] for x in rows),
            "total_failed_timeouts": sum(x["failed_timeout"] for x in rows),
            "total_cancelled": sum(x["cancelled"] for x in rows),
            "pooled_success_rate": (sum(x["peer_delivered"] + x["origin_delivered"] for x in rows) /
                                    sum(x["requests"] for x in rows)),
            "selected_peer_drops": drops,
            "peer_retry_events": sum(x["peer_retry_events"] for x in rows),
            "origin_requests": sum(x["origin_requests"] for x in rows),
            "mean_latency_ms": sum(x["mean_latency_ms"] for x in rows) / n,
            "mean_response_rtt_ms": sum(x["mean_response_rtt_ms"] for x in rows) / n,
            "mean_control_app_bps_per_node": sum(x["control_app_bps_per_node"] for x in rows) / n,
            "mean_zone_hit_ratio": sum(x["zone_hit_ratio"] for x in rows) / n,
        }

    out = args.root / "mobility_failover_summary.json"
    out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("MOBILITY FAILOVER SUMMARY:", json.dumps(report["summary"], indent=2))
    print("SUMMARY FILE:", out)

if __name__ == "__main__":
    main()
