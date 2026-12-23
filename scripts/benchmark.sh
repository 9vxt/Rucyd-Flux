#!/usr/bin/env bash
# Build the C++ engine in Release mode and run the CPU benchmark.
# Linux / GitHub Codespaces only. On Windows, run the commands from DEVELOPMENT.md.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PARTICLES="${PARTICLES:-65536}"
STEPS="${STEPS:-300}"

cmake -S "$ROOT" -B "$ROOT/build" -DCMAKE_BUILD_TYPE=Release -DFLUX_BUILD_TESTS=ON
cmake --build "$ROOT/build" --parallel
"$ROOT/build/engine/flux-sim" --benchmark --particles "$PARTICLES" --steps "$STEPS"
