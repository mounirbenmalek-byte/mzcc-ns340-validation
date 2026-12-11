#!/usr/bin/env python3
"""Merge per-node MZCC request event CSVs into one time-ordered trace."""
import argparse
import csv
import glob
from pathlib import Path

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pattern", help="glob, e.g. 'results/E5_seed1_node*_request_events.csv'")
    parser.add_argument("-o", "--output", required=True, type=Path)
    args = parser.parse_args()

    paths = sorted(glob.glob(args.pattern))
    if not paths:
        parser.error(f"no trace files matched: {args.pattern}")

    rows = []
    header = None
    for name in paths:
        with open(name, newline="", encoding="utf-8-sig") as stream:
            reader = csv.DictReader(stream)
            if header is None:
                header = reader.fieldnames
            elif reader.fieldnames != header:
                raise SystemExit(f"inconsistent CSV header in {name}")
            rows.extend(reader)

    required = {"run_id", "seed", "node_id", "request_id", "event", "time_s"}
    if not required.issubset(set(header or [])):
        raise SystemExit(f"missing columns: {sorted(required - set(header or []))}")

    rows.sort(key=lambda r: (
        r["run_id"], float(r["time_s"]), int(r["node_id"]), int(r["request_id"])
    ))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=header)
        writer.writeheader()
        writer.writerows(rows)

    print(f"INPUT FILES: {len(paths)}")
    print(f"EVENT ROWS: {len(rows)}")
    print(f"OUTPUT: {args.output}")

if __name__ == "__main__":
    main()
