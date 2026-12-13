"""Run the repository's available local checks.

This command does not build ns-3, run simulations, or certify TR-GATE-01.
The deterministic simulator gate is executed by the dedicated GitHub Actions workflow.
"""
from pathlib import Path
import importlib.util
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]

def run(label, command):
    print(f"\n>>> {label}: {' '.join(map(str, command))}", flush=True)
    subprocess.run(command, cwd=ROOT, check=True)

def main():
    run("Python tool syntax", [
        sys.executable, "-m", "py_compile",
        str(ROOT / "tools" / "validate_delivery_trace.py"),
        str(ROOT / "tools" / "merge_request_traces.py"),
    ])
    run("Unit tests", [
        sys.executable, "-m", "unittest", "discover", "-s", "tests", "-v"
    ])

    stats_script = ROOT / "research" / "U15-R6" / "verify_statistics.py"
    if importlib.util.find_spec("pandas") and importlib.util.find_spec("scipy"):
        run("U15-R6 paired-statistics reproduction", [sys.executable, str(stats_script)])
    else:
        print("\nSKIP U15-R6 statistics: install pandas and scipy to run this optional check.")

    print("\nAVAILABLE LOCAL CHECKS PASSED")
    print("NOTE: ns-3 compilation, packet simulations and TR-GATE-01 were NOT run by this script.")

if __name__ == "__main__":
    main()
