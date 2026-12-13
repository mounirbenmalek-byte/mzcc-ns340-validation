#!/usr/bin/env python3
"""Merge per-node MZCC request-event CSV files without dropping provenance."""
from __future__ import annotations

import argparse
import csv
import glob
from pathlib import Path


def merge(inputs: list[Path], output: Path) -> int:
    if not inputs:
        raise ValueError("no input trace files matched")
    resolved_output = output.resolve()
    headers = None
    rows_written = 0
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("w", newline="", encoding="utf-8") as dst:
        writer = None
        for path in inputs:
            if path.resolve() == resolved_output:
                raise ValueError(f"output file is also an input: {path}")
            with path.open("r", newline="", encoding="utf-8-sig") as src:
                reader = csv.DictReader(src)
                current = reader.fieldnames
                if not current:
                    raise ValueError(f"missing CSV header: {path}")
                if headers is None:
                    headers = current
                    writer = csv.DictWriter(dst, fieldnames=headers)
                    writer.writeheader()
                elif current != headers:
                    raise ValueError(
                        f"header mismatch in {path}: expected {headers}, got {current}"
                    )
                for row in reader:
                    writer.writerow(row)
                    rows_written += 1
    if rows_written == 0:
        raise ValueError("input traces contained no data rows")
    return rows_written


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pattern", help="quoted glob for per-node CSV files")
    parser.add_argument("-o", "--output", required=True, type=Path)
    args = parser.parse_args()
    paths = [Path(p) for p in sorted(glob.glob(args.pattern))]
    count = merge(paths, args.output)
    print(f"Merged {len(paths)} files and {count} rows into {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
