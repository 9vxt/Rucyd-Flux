#!/usr/bin/env bash
# Build the C++ engine in Release mode, run the Phase 1 benchmark suite, and
# refresh the Studio snapshot. Linux / GitHub Codespaces only.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PARTICLES="${PARTICLES:-65536}"
STEPS="${STEPS:-300}"
REPETITIONS="${REPETITIONS:-5}"
HISTORY="${HISTORY:-3}"

cmake -S "$ROOT" -B "$ROOT/build" -DCMAKE_BUILD_TYPE=Release -DFLUX_BUILD_TESTS=ON
cmake --build "$ROOT/build" --parallel
"$ROOT/build/engine/flux-sim" --benchmark-all \
    --particles "$PARTICLES" --steps "$STEPS" \
    --repetitions "$REPETITIONS" --history "$HISTORY" \
    --json > "$ROOT/studio/src/data/benchmark.json"
echo "Wrote $ROOT/studio/src/data/benchmark.json"
