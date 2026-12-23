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

## CLI usage

```text
flux-sim [options]
  --particles N     Particle count (default 1024, minimum 1)
  --seed S          Random seed, unsigned 32-bit (default 1337)
  --dt D            Delta time in seconds (default 1/60)
  --steps N         Simulation steps to run (default 600)
  --width W         World width (default 1.0)
  --height H        World height (default 1.0)
  --benchmark       Run the CPU benchmark instead of a normal run
  --help            Show this help
```

Exit codes: `0` success, `1` simulation or validation error, `2` bad arguments.

Examples:

```bash
./build/engine/flux-sim
./build/engine/flux-sim --particles 4096 --seed 7 --steps 1000
./build/engine/flux-sim --benchmark --particles 65536 --steps 300
```

## Benchmark script

On Linux or Codespaces:

```bash
chmod +x scripts/benchmark.sh
./scripts/benchmark.sh
PARTICLES=131072 STEPS=500 ./scripts/benchmark.sh
```

## Studio

```bash
cd studio
npm ci
npm run dev       # development server, default http://localhost:5173
npm run build     # tsc --noEmit + vite build -> studio/dist
npm run preview   # serve the production build locally
```

The Studio reads `studio/src/data/benchmark.json`. To refresh the snapshot after a new
benchmark, run the benchmark and update that file manually. Do not describe the data as
live engine output unless an actual integration exists.

## Tests

Tests register themselves with `FLUX_TEST(name)` and use `REQUIRE`, `REQUIRE_EQ`,
`REQUIRE_NEAR`, and `REQUIRE_THROWS`. Add new test files to
`engine/tests/CMakeLists.txt`.

Coverage areas:

- Initialization (count, ranges, determinism, seed differences)
- Stepping and step counter
- Boundary reflection (single and multiple reflections, large delta time)
- Determinism after steps and reset
- Configuration validation
- Benchmark results and validation
- Renderer implementations and error handling

## CI

`.github/workflows/ci.yml` has two jobs:

- `cpp`: matrix of `ubuntu-latest` and `windows-latest`. Configures CMake, builds,
  runs `ctest`, and smoke-tests the CLI.
- `studio`: Ubuntu, Node 22, `npm ci`, then `npm run build`.

The workflow has not been run on GitHub from the audit environment.

## Coding conventions

- C++23, no compiler-specific extensions (`CMAKE_CXX_EXTENSIONS OFF`).
- Keep engine code independent of platform and graphics APIs.
- Do not add a dependency without a documented reason.
- Keep deterministic behavior testable; avoid implementation-defined RNG helpers.
- Update docs and this file when behavior or commands change.
