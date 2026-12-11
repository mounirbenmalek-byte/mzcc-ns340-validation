"""Run all included integrity, statistical and receiver-trace checks.
This does not compile ns-3, execute historical binaries or launch simulations."""
from pathlib import Path
import subprocess, sys
ROOT = Path(__file__).resolve().parents[1]
for script in ("verify_package.py", "verify_and_analyze.py", "audit_receiver_traces.py"):
    cmd = [sys.executable, str(ROOT / "tools" / script)]
    print("\\n>>>", " ".join(cmd), flush=True)
    subprocess.run(cmd, cwd=ROOT, check=True)
print("\\nALL INCLUDED DATA/INTEGRITY CHECKS PASSED")
print("NOTE: ns-3 compilation and new simulations were NOT performed.")
