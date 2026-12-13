#!/usr/bin/env python3
"""Strict request-level validator for MZCC cooperative-delivery CSV traces.

A PASS validates only the supplied trace structure and payload-integrity flags.
It does not prove that instrumentation is complete or that the simulator
computed the payload digest correctly; those require source-level validation.
"""
from __future__ import annotations

import argparse
import csv
import json
import math
from collections import defaultdict
from pathlib import Path
from typing import Any

REQUIRED_COLUMNS = {
    "run_id", "seed", "node_id", "request_id", "object_id",
    "event", "time_s", "payload_hash_valid",
}
ALLOWED_EVENTS = {
    "request_started", "peer_selected", "peer_request_sent",
    "peer_response_received", "peer_response_rejected", "peer_timeout",
    "fallback_started", "fallback_failed", "origin_request_sent",
    "origin_response_received", "terminal",
    "zc_election", "zc_announce", "zc_heartbeat",
}
COORDINATOR_EVENTS = {"zc_election", "zc_announce", "zc_heartbeat"}
PEER_SUCCESS = {"peer_delivered"}
ORIGIN_SUCCESS = {"origin_delivered"}
TERMINAL_STATES = {"peer_delivered", "origin_delivered",
                   "failed_timeout", "cancelled"}


def _truth(value: str) -> bool:
    return value.strip().lower() in {"1", "true", "yes", "valid"}


def validate(path: str | Path) -> dict[str, Any]:
    path = Path(path)
    errors: list[str] = []
    warnings: list[str] = []
    groups: dict[tuple[str, str, str, str], list[dict[str, str]]] = defaultdict(list)
    coordinator_count = 0
    row_count = 0

    try:
        with path.open("r", newline="", encoding="utf-8-sig") as stream:
            reader = csv.DictReader(stream)
            headers = set(reader.fieldnames or [])
            missing = sorted(REQUIRED_COLUMNS - headers)
            if missing:
                return {
                    "status": "FAIL", "file": str(path), "rows": 0,
                    "requests": 0, "coordinator_events": 0,
                    "errors": [f"missing required columns: {', '.join(missing)}"],
                    "warnings": [],
                }
            for line_no, raw in enumerate(reader, start=2):
                row_count += 1
                row = {k: (v or "").strip() for k, v in raw.items() if k is not None}
                absent = [c for c in REQUIRED_COLUMNS if not row.get(c)]
                # Payload integrity and terminal_state are event-specific fields.
                absent = [c for c in absent if c != "payload_hash_valid"]
                if row.get("event") != "terminal":
                    absent = [c for c in absent if c != "terminal_state"]
                if absent:
                    errors.append(f"line {line_no}: empty required values: {', '.join(sorted(absent))}")
                    continue
                event = row["event"]
                if event not in ALLOWED_EVENTS:
                    errors.append(f"line {line_no}: unknown event '{event}'")
                if event in COORDINATOR_EVENTS:
                    coordinator_count += 1
                    errors.append(f"line {line_no}: coordinator event '{event}' is forbidden in the coordinator-free profile")
                try:
                    t = float(row["time_s"])
                    if not math.isfinite(t) or t < 0:
                        raise ValueError
                except ValueError:
                    errors.append(f"line {line_no}: invalid time_s '{row['time_s']}'")
                    continue
                key = (row["run_id"], row["seed"], row["node_id"], row["request_id"])
                row["_line"] = str(line_no)
                row["_time"] = str(t)
                groups[key].append(row)
    except OSError as exc:
        return {
            "status": "FAIL", "file": str(path), "rows": 0,
            "requests": 0, "coordinator_events": 0,
            "errors": [f"cannot read trace: {exc}"], "warnings": [],
        }

    if row_count == 0:
        errors.append("trace contains no event rows")

    for key, unsorted_events in groups.items():
        label = "/".join(key)
        events = sorted(unsorted_events, key=lambda r: (float(r["_time"]), int(r["_line"])))
        names = [r["event"] for r in events]
        starts = [i for i, r in enumerate(events) if r["event"] == "request_started"]
        terminals = [i for i, r in enumerate(events) if r["event"] == "terminal"]

        if len(starts) != 1:
            errors.append(f"{label}: expected exactly one request_started, found {len(starts)}")
            continue
        if len(terminals) != 1:
            errors.append(f"{label}: expected exactly one terminal event, found {len(terminals)}")
            continue

        start_i, terminal_i = starts[0], terminals[0]
        if start_i != 0:
            errors.append(f"{label}: events occur before request_started")
        if terminal_i != len(events) - 1:
            errors.append(f"{label}: events occur after terminal outcome")

        object_ids = {r["object_id"] for r in events}
        if len(object_ids) != 1:
            errors.append(f"{label}: object_id changes within one request")

        state = events[terminal_i].get("terminal_state", "")
        if not state:
            errors.append(f"{label}: terminal event has empty terminal_state")
        if state not in TERMINAL_STATES:
            errors.append(f"{label}: invalid terminal_state '{state}'")

        peer_sends = [i for i, r in enumerate(events) if r["event"] == "peer_request_sent"]
        peer_responses = [i for i, r in enumerate(events) if r["event"] == "peer_response_received"]
        origin_sends = [i for i, r in enumerate(events) if r["event"] == "origin_request_sent"]
        origin_responses = [i for i, r in enumerate(events) if r["event"] == "origin_response_received"]
        peer_timeouts = [i for i, r in enumerate(events) if r["event"] == "peer_timeout"]
        fallback_starts = [i for i, r in enumerate(events) if r["event"] == "fallback_started"]
        valid_peer = [i for i in peer_responses if _truth(events[i].get("payload_hash_valid", ""))]
        valid_origin = [i for i in origin_responses if _truth(events[i].get("payload_hash_valid", ""))]

        if state in PEER_SUCCESS:
            if not peer_sends or not peer_responses:
                errors.append(f"{label}: peer_delivered without peer request and response")
            if not valid_peer:
                errors.append(f"{label}: peer_delivered without validated payload integrity")
            if origin_sends or origin_responses:
                errors.append(f"{label}: peer_delivered request also used origin")
            for i in valid_peer:
                if not peer_sends or peer_sends[0] > i:
                    errors.append(f"{label}: peer response precedes peer request")
                    break
            for i in peer_responses:
                source = events[i].get("response_source", "")
                if source and source not in {"peer", "cache", "neighbor"}:
                    errors.append(f"{label}: peer response has invalid response_source '{source}'")
                    break

        if state in ORIGIN_SUCCESS:
            if not origin_sends or not origin_responses:
                errors.append(f"{label}: origin_delivered without origin request and response")
            if not valid_origin:
                errors.append(f"{label}: origin_delivered without validated payload integrity")
            for i in valid_origin:
                if not origin_sends or origin_sends[0] > i:
                    errors.append(f"{label}: origin response precedes origin request")
                    break
            for i in origin_responses:
                source = events[i].get("response_source", "")
                if source and source != "origin":
                    errors.append(f"{label}: origin response has invalid response_source '{source}'")
                    break

        for timeout_i in peer_timeouts:
            if not any(fallback_i > timeout_i for fallback_i in fallback_starts):
                errors.append(f"{label}: peer timeout did not trigger fallback")

        if state == "failed_timeout" and not (peer_timeouts or any(
            r["event"] == "fallback_failed" for r in events
        )):
            errors.append(f"{label}: failed_timeout lacks timeout/fallback failure evidence")

        # Event ordering is checked against the recorded timestamps above.
        # Equal timestamps are allowed because ns-3 callbacks may share a time.

    result = {
        "status": "PASS" if not errors else "FAIL",
        "file": str(path),
        "rows": row_count,
        "requests": len(groups),
        "coordinator_events": coordinator_count,
        "errors": errors,
        "warnings": warnings,
    }
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    parser.add_argument("--json", action="store_true", help="print machine-readable JSON")
    args = parser.parse_args()
    result = validate(args.trace)
    if args.json:
        print(json.dumps(result, indent=2, sort_keys=True))
    else:
        print(f"Status: {result['status']}")
        print(f"Rows: {result['rows']} | Requests: {result['requests']}")
        print(f"Coordinator events: {result['coordinator_events']}")
        for error in result["errors"]:
            print(f"ERROR: {error}")
    return 0 if result["status"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
