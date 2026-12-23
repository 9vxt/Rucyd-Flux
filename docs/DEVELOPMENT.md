# Development

## Prerequisites

- CMake 3.20 or newer
- A C++23 compiler (verified with GCC 13.3.0; CI also targets MSVC on Windows)
- Node.js 20 or newer and npm (for the Studio)
- Git

## Build and test the C++ project

From the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DFLUX_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The test executable can also be run directly:

```bash
./build/engine/tests/flux_tests
```

On Windows with Visual Studio generators:

```powershell
cmake -S . -B build -DFLUX_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\engine\Release\flux-sim.exe --particles 64 --steps 10
```

Compiler warnings: the build uses `-Wall -Wextra -Wpedantic` on GCC/Clang and `/W4
/permissive-` on MSVC. Warnings are not errors.

To disable tests: pass `-DFLUX_BUILD_TESTS=OFF`.

## Sanitizers

Run the tests under AddressSanitizer and UndefinedBehaviorSanitizer:

```bash
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DFLUX_BUILD_TESTS=ON \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
cmake --build build-asan --parallel
ASAN_OPTIONS=detect_leaks=1 ./build-asan/engine/tests/flux_tests
```

ThreadSanitizer (on machines where it can map memory):

```bash
cmake -S . -B build-tsan -DCMAKE_BUILD_TYPE=Debug -DFLUX_BUILD_TESTS=ON \
  -DCMAKE_CXX_FLAGS="-fsanitize=thread -fno-omit-frame-pointer"
cmake --build build-tsan --parallel
./build-tsan/engine/tests/flux_tests
```

In the Codespaces container used during Phase 1, TSan exited with
`FATAL: ThreadSanitizer: unexpected memory mapping`; it was not executed there.

## CLI usage

```text
flux-sim [options]
  --particles N     Particle count (default 1024, minimum 1)
  --seed S          Random seed, unsigned 32-bit (default 1337)
  --dt D            Delta time in seconds (default 1/60)
  --steps N         Simulation/benchmark steps (default 600)
  --width W         World width (default 1.0)
  --height H        World height (default 1.0)
  --layout L        Memory layout: aos or soa (default aos)
  --threads N       Worker threads including caller, 1..1024 (default 1)
  --warmup N        Benchmark warmup steps (default 30)
  --repetitions N   Benchmark repetitions (default 5)
  --history N       History captures in the suite (default 3)
  --benchmark       Run one CPU benchmark with the selected settings
  --benchmark-all   Compare AoS/SoA, thread scaling, spatial queries, history
  --json            Print the --benchmark-all result as JSON
  --help            Show this help
```

Exit codes: `0` success, `1` simulation or validation error, `2` bad arguments.

Examples:

```bash
./build/engine/flux-sim
./build/engine/flux-sim --particles 4096 --seed 7 --steps 1000
./build/engine/flux-sim --layout soa --threads 2 --particles 4096 --steps 1000
./build/engine/flux-sim --benchmark --particles 65536 --steps 300
./build/engine/flux-sim --benchmark --layout soa --threads 2 --particles 262144 --steps 100
./build/engine/flux-sim --benchmark-all --particles 65536 --steps 300
./build/engine/flux-sim --benchmark-all --json > studio/src/data/benchmark.json
```

## Benchmark scripts

On Linux or Codespaces:

```bash
chmod +x scripts/benchmark.sh scripts/benchmark-suite.sh
./scripts/benchmark.sh                    # one benchmark, median + spread
PARTICLES=131072 STEPS=500 ./scripts/benchmark.sh
./scripts/benchmark-suite.sh              # full suite + refresh Studio snapshot
```

`scripts/benchmark-suite.sh` runs `--benchmark-all --json` and writes
`studio/src/data/benchmark.json`. Only do this with a completed Release build on the
machine you want to record.

## Studio

```bash
cd studio
npm ci
npm run dev       # development server, default http://localhost:5173
npm run build     # tsc --noEmit + vite build -> studio/dist
npm run preview   # serve the production build locally
```

The Studio reads `studio/src/data/benchmark.json`. Refresh it with the engine command
above after a new benchmark. Do not describe the data as live engine output unless an
actual integration exists. The UI marks sections as Configured or Measured.

## Tests

Tests register themselves with `FLUX_TEST(name)` and use `REQUIRE`, `REQUIRE_EQ`,
`REQUIRE_NEAR`, and `REQUIRE_THROWS`. Add new test files to
`engine/tests/CMakeLists.txt`. `REQUIRE_EQ` needs streamable values; for enum classes
use `REQUIRE(a == b)`.

Coverage areas (49 cases):

- Initialization (count, ranges, determinism, seed differences)
- Stepping and step counter
- Boundary reflection (single and multiple reflections, large delta time)
- Determinism after steps and reset (Phase 0 reference)
- Configuration validation, including layout and thread count
- AoS and SoA storage round trips and memory reporting
- `SimulationEngine` bit-identical state versus the reference, across layouts and
  thread counts
- Boundary conditions with multiple threads and large workloads
- Worker pool index coverage, reuse, small/empty work, exception propagation
- Uniform grid indexing, clamping, empty cells, rebuilds, validation
- Grid radius queries versus brute-force reference (including 20,000 particles)
- Benchmark statistics, layout/thread checksum agreement, environment metadata
- Spatial benchmark verification and suite JSON output
- Renderer implementations and error handling

## CI

`.github/workflows/ci.yml` has three jobs:

- `cpp`: matrix of `ubuntu-latest` and `windows-latest`. Configures CMake, builds,
  runs `ctest`, and smoke-tests the CLI (AoS, SoA with threads, benchmark suite JSON).
- `cpp-sanitizers`: Ubuntu, Debug build with `-fsanitize=address,undefined`, runs the
  tests.
- `studio`: Ubuntu, Node 22, `npm ci`, then `npm run build`.

The workflow has not been run on GitHub from the audit environment.

## Coding conventions

- C++23, no compiler-specific extensions (`CMAKE_CXX_EXTENSIONS OFF`).
- Keep engine code independent of platform and graphics APIs.
- Do not add a dependency without a documented reason. The only link dependency is the
  platform thread library.
- Keep deterministic behavior testable; avoid implementation-defined RNG helpers.
- Update docs and this file when behavior or commands change.
