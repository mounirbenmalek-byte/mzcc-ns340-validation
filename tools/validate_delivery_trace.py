#!/usr/bin/env python3
"""Validate request-level MZCC cooperative-delivery traces.

Expected CSV columns:
run_id,seed,node_id,request_id,object_id,event,time_s,holder_id,
response_source,payload_hash_valid,terminal_state

Event vocabulary:
request_started, peer_selected, peer_request_sent, peer_response_received,
peer_response_rejected, peer_timeout, fallback_started,
origin_response_received, fallback_failed, terminal,
zc_election, zc_announce, zc_heartbeat.

A successful exit means the supplied trace satisfies these structural
acceptance rules. It does not prove protocol correctness beyond the events
actually instrumented and recorded.
"""
from __future__ import annotations
import argparse
import csv
import json
import sys
from collections import defaultdict
from pathlib import Path

REQUIRED = {
    "run_id", "seed", "node_id", "request_id", "object_id",
    "event", "time_s", "payload_hash_valid", "terminal_state",
}
TERMINAL_STATES = {
    "peer_delivered", "origin_delivered", "failed_timeout", "cancelled"
}
COORDINATOR_EVENTS = {"zc_election", "zc_announce", "zc_heartbeat"}
KNOWN_EVENTS = {
    "runtime_started", "runtime_stopped", "origin_request_sent", "request_timeout",
    "request_started", "peer_selected", "peer_request_sent", "peer_retry_sent",
    "peer_response_received", "peer_response_rejected", "peer_timeout",
    "fallback_started", "origin_response_received", "fallback_failed",
    "terminal", *COORDINATOR_EVENTS,
}
TRUE_VALUES = {"1", "true", "yes", "valid"}
FALSE_VALUES = {"0", "false", "no", "invalid", ""}


def truth(value: str) -> bool:
    v = value.strip().lower()
    if v in TRUE_VALUES:
        return True
    if v in FALSE_VALUES:
        return False
    raise ValueError(f"unrecognized boolean value: {value!r}")


def validate(path: Path, expected_nodes: int | None = None) -> dict:
    errors: list[str] = []
    warnings: list[str] = []
    requests = defaultdict(list)
    coordinator_rows = []
    runtime_started = set()
    runtime_stopped = set()
    rows = 0

    with path.open("r", newline="", encoding="utf-8-sig") as stream:
        reader = csv.DictReader(stream)
        fields = set(reader.fieldnames or [])
        missing = sorted(REQUIRED - fields)
        if missing:
            return {
                "status": "FAIL", "rows": 0, "requests": 0,
                "errors": [f"missing required columns: {', '.join(missing)}"],
                "warnings": [],
            }
        for line_no, row in enumerate(reader, start=2):
            rows += 1
            event = (row.get("event") or "").strip().lower()
            if event not in KNOWN_EVENTS:
                errors.append(f"line {line_no}: unknown event {event!r}")
                continue
            try:
                time_s = float(row["time_s"])
                if time_s < 0:
                    raise ValueError("negative time_s")
                if event in {"runtime_started", "runtime_stopped"}:
                    runtime_key = tuple((row.get(k) or "").strip() for k in
                                        ("run_id", "seed", "node_id"))
                    if not all(runtime_key):
                        errors.append(f"line {line_no}: runtime marker has empty run identity")
                    elif event == "runtime_started":
                        runtime_started.add(runtime_key)
                    else:
                        runtime_stopped.add(runtime_key)
                    continue
                if event in COORDINATOR_EVENTS:
                    coordinator_rows.append(line_no)
                    continue
                hash_valid = truth(row.get("payload_hash_valid", ""))
            except ValueError as exc:
                errors.append(f"line {line_no}: {exc}")
                continue
            key = tuple((row.get(k) or "").strip() for k in
                        ("run_id", "seed", "node_id", "request_id"))
            if not all(key):
                errors.append(f"line {line_no}: empty request identity field")
                continue
            item = dict(row)
            item["_line"] = line_no
            item["_time"] = time_s
            item["_hash_valid"] = hash_valid
            requests[key].append(item)

    if not rows:
        errors.append("trace contains no data rows")
    if not runtime_started:
        errors.append("trace has no runtime_started markers; node coverage is unproven")
    if runtime_started != runtime_stopped:
        missing_stop = sorted(runtime_started - runtime_stopped)
        orphan_stop = sorted(runtime_stopped - runtime_started)
        errors.append(f"runtime marker mismatch: missing stops={missing_stop}, orphan stops={orphan_stop}")
    if expected_nodes is not None:
        by_run = defaultdict(set)
        for run_id, seed, node_id in runtime_started:
            by_run[(run_id, seed)].add(node_id)
        for run_key, node_ids in by_run.items():
            if len(node_ids) != expected_nodes:
                errors.append(f"run {run_key}: expected {expected_nodes} runtime nodes, got {len(node_ids)}")

    if coordinator_rows:
        errors.append(
            f"coordinator-free invariant violated: {len(coordinator_rows)} "
            f"coordinator events at lines {coordinator_rows[:20]}"
        )

    terminal_count = 0
    for key, events in requests.items():
        events.sort(key=lambda e: (e["_time"], e["_line"]))
        labels = [e["event"].strip().lower() for e in events]
        terminal = [e for e in events if e["event"].strip().lower() == "terminal"]
        terminal_count += len(terminal)
        prefix = "/".join(key)
        if labels.count("request_started") != 1:
            errors.append(f"{prefix}: expected exactly one request_started")
        if len(terminal) != 1:
            errors.append(f"{prefix}: expected exactly one terminal event, got {len(terminal)}")
            continue

        term = terminal[0]
        state = (term.get("terminal_state") or "").strip().lower()
        if state not in TERMINAL_STATES:
            errors.append(f"{prefix}: invalid terminal_state {state!r}")
            continue
        if term["_time"] < events[0]["_time"] or term["_time"] != events[-1]["_time"]:
            errors.append(f"{prefix}: terminal event is not the final timestamped event")

        if state == "peer_delivered":
            accepted = [
                e for e in events
                if e["event"].strip().lower() == "peer_response_received"
                and e["_hash_valid"]
                and e["_time"] <= term["_time"]
            ]
            if not accepted:
                errors.append(f"{prefix}: peer_delivered without a validated peer response")
        elif state == "origin_delivered":
            if "fallback_started" not in labels and "origin_request_sent" not in labels:
                errors.append(f"{prefix}: origin_delivered without fallback or direct origin request")
            origin_events = [e for e in events if e["event"].strip().lower() == "origin_response_received"]
            if not origin_events:
                errors.append(f"{prefix}: origin_delivered without origin_response_received")
            elif not any(e["_hash_valid"] for e in origin_events):
                errors.append(f"{prefix}: origin_delivered without validated payload integrity")
        elif state == "failed_timeout":
            if not any(e in labels for e in ("peer_timeout", "request_timeout", "fallback_started")):
                errors.append(f"{prefix}: failed_timeout without a timeout or fallback event")

        # In the single-responder packet path, fallback is represented by
        # origin_request_sent; DZAR discovery fallback uses fallback_started.
        # Either event proves that the request left the peer-wait state.
        if "peer_timeout" in labels and not any(
            event in labels for event in ("fallback_started", "origin_request_sent")
        ):
            errors.append(f"{prefix}: peer timeout did not trigger fallback")
        if "peer_response_rejected" in labels and state == "peer_delivered":
            warnings.append(f"{prefix}: rejected peer response also has a successful peer terminal")

    result = {
        "status": "PASS" if not errors else "FAIL",
        "rows": rows,
        "requests": len(requests),
        "terminal_events": terminal_count,
        "coordinator_events": len(coordinator_rows),
        "runtime_nodes": len(runtime_started),
        "runtime_stopped_nodes": len(runtime_stopped),
        "errors": errors,
        "warnings": warnings,
        "scope": "structural trace validation only; not an independent proof of delivery",
    }
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path, help="request-level event CSV")
    parser.add_argument("--json", action="store_true", help="emit JSON summary")
    parser.add_argument("--expected-nodes", type=int,
                        help="require this many runtime-started nodes per run")
    args = parser.parse_args()
    try:
        result = validate(args.csv, expected_nodes=args.expected_nodes)
    except OSError as exc:
        print(f"cannot read trace: {exc}", file=sys.stderr)
        return 2
    if args.json:
        print(json.dumps(result, indent=2))
    else:
        print(f"STATUS: {result['status']}")
        print(f"ROWS: {result['rows']} | REQUESTS: {result['requests']}")
        print(f"TERMINAL EVENTS: {result.get('terminal_events', 0)}")
        print(f"COORDINATOR EVENTS: {result.get('coordinator_events', 0)}")
        print(f"RUNTIME NODES: {result.get('runtime_nodes', 0)}")
        for error in result["errors"]:
            print("ERROR:", error)
        for warning in result["warnings"]:
            print("WARNING:", warning)
        print("SCOPE:", result.get("scope", "schema check"))
    return 0 if result["status"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
