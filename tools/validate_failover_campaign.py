#!/usr/bin/env python3
"""Validate paired one-peer vs alternate-peer failover campaigns."""

import argparse
import csv
import json
import sys
from pathlib import Path

def load_trace(folder: Path, expected_nodes: int):
    traces = sorted(folder.glob("*_request_events.csv"))
    if len(traces) != expected_nodes:
        raise RuntimeError(f"{folder}: expected {expected_nodes} node traces, found {len(traces)}")
    if any(p.stat().st_size == 0 for p in traces):
        raise RuntimeError(f"{folder}: empty per-node request trace")

    merged = folder / "merged_request_events.csv"
    writer = None
    with merged.open("w", newline="", encoding="utf-8") as target:
        for path in traces:
            with path.open("r", newline="", encoding="utf-8-sig") as source:
                reader = csv.DictReader(source)
                if not reader.fieldnames:
                    raise RuntimeError(f"{path}: missing CSV header")
                if writer is None:
                    writer = csv.DictWriter(target, fieldnames=reader.fieldnames)
                    writer.writeheader()
                elif reader.fieldnames != writer.fieldnames:
                    raise RuntimeError(f"{path}: inconsistent CSV header")
                writer.writerows(reader)

    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from validate_delivery_trace import validate
    trace_result = validate(merged, expected_nodes=expected_nodes)
    if trace_result["status"] != "PASS" or trace_result["requests"] == 0:
        raise RuntimeError(f"{folder}: trace validation failed: {trace_result}")

    transactions = set()
    retries = set()
    peer_attempts = 0
    origin_requests = set()
    terminals = {}
    with merged.open("r", newline="", encoding="utf-8-sig") as stream:
        for row in csv.DictReader(stream):
            key = (row["run_id"], row["seed"], row["node_id"], row["request_id"])
            event = row["event"]
            if event == "request_started":
                transactions.add(key)
            elif event == "peer_request_sent":
                peer_attempts += 1
            elif event == "peer_retry_sent":
                retries.add(key)
            elif event == "origin_request_sent":
                origin_requests.add(key)
            elif event == "terminal":
                terminals[key] = row["terminal_state"]

    summaries = sorted(folder.glob("*_packet.csv"))
    if len(summaries) != 1:
        raise RuntimeError(f"{folder}: expected exactly one packet summary CSV, found {len(summaries)}")
    with summaries[0].open("r", newline="", encoding="utf-8-sig") as stream:
        summary = next(csv.DictReader(stream))

    peer_delivered = sum(v == "peer_delivered" for v in terminals.values())
    origin_delivered = sum(v == "origin_delivered" for v in terminals.values())
    success = peer_delivered + origin_delivered
    n = len(transactions)
    return {
        "transactions": n,
        "peer_attempts": peer_attempts,
        "retry_transactions": len(retries),
        "retry_peer_deliveries": sum(terminals.get(k) == "peer_delivered" for k in retries),
        "origin_fallback_requests": len(origin_requests),
        "peer_deliveries": peer_delivered,
        "origin_deliveries": origin_delivered,
        "successes": success,
        "success_rate": success / n if n else 0.0,
        "injected_drops": int(summary["injectedPeerResponseDrops"]),
        "mean_latency_ms": float(summary["meanLatencyMs"]),
        "total_overhead_bps": float(summary["totalOverheadBps"]),
        "zcdi_payload_bps": float(summary["zcdiPayloadBps"]),
        "trace": trace_result,
    }

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", required=True, type=Path)
    parser.add_argument("--seeds", default="1,2,3,4,5,6,7,8,9,10")
    parser.add_argument("--nodes", type=int, default=50)
    args = parser.parse_args()

    seeds = [int(x) for x in args.seeds.split(",") if x]
    results = {"baseline_one_peer": {}, "alternate_peer_three_attempts": {}}
    for seed in seeds:
        for mode, attempts in (("baseline_one_peer", 1), ("alternate_peer_three_attempts", 3)):
            folder = args.root / f"{mode}_seed{seed}"
            result = load_trace(folder, args.nodes)
            if result["injected_drops"] <= 0:
                raise RuntimeError(f"{mode} seed {seed}: selected-peer failure was not injected")
            if result["success_rate"] < 0.95:
                raise RuntimeError(f"{mode} seed {seed}: delivery success below 95% ({result['success_rate']:.2%})")
            if attempts == 1 and result["retry_transactions"] != 0:
                raise RuntimeError(f"baseline seed {seed}: retry event unexpectedly present")
            results[mode][str(seed)] = result
            print(f"{mode} seed={seed}: requests={result['transactions']} success={result['success_rate']:.2%} "
                  f"peer={result['peer_deliveries']} origin={result['origin_deliveries']} "
                  f"origin_fallbacks={result['origin_fallback_requests']} retries={result['retry_transactions']}")

    baseline = list(results["baseline_one_peer"].values())
    retry = list(results["alternate_peer_three_attempts"].values())
    sum_base_origin = sum(x["origin_fallback_requests"] for x in baseline)
    sum_retry_origin = sum(x["origin_fallback_requests"] for x in retry)
    sum_retry_deliveries = sum(x["retry_peer_deliveries"] for x in retry)
    sum_retry_requests = sum(x["retry_transactions"] for x in retry)
    if sum_retry_requests <= 0 or sum_retry_deliveries <= 0:
        raise RuntimeError("no successful alternate-peer delivery observed across paired seeds")
    if sum_retry_origin >= sum_base_origin:
        raise RuntimeError("alternate-peer mode did not reduce origin fallback requests versus one-peer baseline")

    def mean(rows, key):
        return sum(x[key] for x in rows) / len(rows) if rows else 0.0

    report = {
        "seeds": seeds,
        "paired_seed_count": len(seeds),
        "baseline_one_peer": {
            "transactions": sum(x["transactions"] for x in baseline),
            "success_rate_pooled": sum(x["successes"] for x in baseline) / sum(x["transactions"] for x in baseline),
            "origin_fallback_requests": sum_base_origin,
            "peer_deliveries": sum(x["peer_deliveries"] for x in baseline),
            "mean_latency_ms": mean(baseline, "mean_latency_ms"),
            "mean_total_overhead_bps": mean(baseline, "total_overhead_bps"),
        },
        "alternate_peer_three_attempts": {
            "transactions": sum(x["transactions"] for x in retry),
            "success_rate_pooled": sum(x["successes"] for x in retry) / sum(x["transactions"] for x in retry),
            "origin_fallback_requests": sum_retry_origin,
            "peer_deliveries": sum(x["peer_deliveries"] for x in retry),
            "retry_transactions": sum_retry_requests,
            "successful_alternate_peer_deliveries": sum_retry_deliveries,
            "mean_latency_ms": mean(retry, "mean_latency_ms"),
            "mean_total_overhead_bps": mean(retry, "total_overhead_bps"),
        },
        "paired_mean_difference_retry_minus_baseline": {
            "mean_latency_ms": mean(retry, "mean_latency_ms") - mean(baseline, "mean_latency_ms"),
            "total_overhead_bps": mean(retry, "total_overhead_bps") - mean(baseline, "total_overhead_bps"),
            "origin_fallback_requests_per_seed": mean(retry, "origin_fallback_requests") - mean(baseline, "origin_fallback_requests"),
        },
        "per_seed": results,
        "interpretation_scope": "paired controlled STATIC topology; not a general MANET mobility reliability claim",
    }
    output = args.root / "paired_failover_campaign_summary.json"
    output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("PAIRED FAILOVER CAMPAIGN:", json.dumps(report, indent=2))
    print("SUMMARY:", output)

if __name__ == "__main__":
    main()
