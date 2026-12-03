#!/usr/bin/env bash
# Stage exactly the sources needed by ns-3.40's scratch subdirectory builder.
# Usage: bash scripts/stage_ns340.sh /path/to/ns-3.40
set -euo pipefail
[[ $# -eq 1 ]] || { echo "Usage: $0 /path/to/ns-3.40" >&2; exit 2; }
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ns3="$(cd "$1" && pwd)"
[[ -x "$ns3/ns3" && -f "$ns3/scratch/CMakeLists.txt" ]] ||
  { echo "ERROR: not a configured ns-3 source tree: $ns3" >&2; exit 2; }
for path in src/mzcc-cache-app.cc src/mzcc-cache-app.h src/mzcc-zcdi-codec.cc src/mzcc-zcdi-codec.h src/cooperative-cache-baseline.h scratch/mzcc-simulation.cc; do
  [[ -f "$root/$path" ]] || { echo "ERROR: missing source $path" >&2; exit 2; }
done
out="$ns3/scratch/mzcc"
mkdir -p "$out"
cp "$root/src/mzcc-cache-app.cc" "$out/mzcc-cache-app.cc"
cp "$root/src/mzcc-cache-app.h" "$out/mzcc-cache-app.h"
cp "$root/src/mzcc-zcdi-codec.cc" "$out/mzcc-zcdi-codec.cc"
cp "$root/src/mzcc-zcdi-codec.h" "$out/mzcc-zcdi-codec.h"
cp "$root/src/cooperative-cache-baseline.h" "$out/cooperative-cache-baseline.h"
cp "$root/scratch/mzcc-simulation.cc" "$out/mzcc.cc"
# ns-3.40 scratch/CMakeLists.txt auto-detects one main() in this directory,
# combines all .cc sources, and names the target after mzcc.cc.
# Do not copy standalone codec tests here: they have their own main().
echo "Staged ns-3.40 MZCC source bundle at $out"
echo "From $ns3 run: ./ns3 configure --disable-examples --disable-tests"
echo "Then: ./ns3 build"
echo "Then: ./ns3 run 'mzcc --experiment=E5 --seed=1 --mobility=S1 --packetMode=1 --simTime=90 --warmup=60'"
