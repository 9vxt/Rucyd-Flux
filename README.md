# RUCYD FLUX

**Design the Dream, Live the Code.**

RUCYD FLUX is a modular real-time graphics and systems engineering laboratory.
This repository contains the Phase 1 core: a deterministic C++23 CPU particle
simulation with selectable AoS/SoA memory layouts, reusable worker threads, an
optional uniform spatial grid, an expanded benchmark, automated tests, a CLI, and
a static TypeScript/React Studio.

- Organization: RUCYD
- License: MIT
- Target OS: Windows 10 x64 (CI also targets Ubuntu Linux)
- Development environment: GitHub Codespaces
- Status: Phase 0 and Phase 1 implemented and verified on Linux. See "Known limitations".

## What exists and is verified

| Component | Status | Evidence |
| --- | --- | --- |
| C++23 engine (particles, simulation, reflection) | Implemented | Builds with GCC 13.3.0, no warnings |
| Phase 0 `Simulation` (single-threaded AoS reference) | Preserved | Existing 19 tests still pass |
| AoS and SoA storage (`storage.hpp`, `SimulationEngine`) | Implemented | Tests + bit-identical state checks |
| Worker pool with configurable threads | Implemented | Tests + thread scaling benchmark |
| Deterministic single- vs multithread results | Implemented | Bit-identical snapshots + same checksum |
| Optional uniform spatial grid + brute-force reference | Implemented | Query tests against brute force |
| CLI (`flux-sim`) with validation, benchmark, suite, JSON | Implemented | Manual runs, invalid input exits with code 2 |
| Renderer abstraction + `NullRenderer` + `AsciiRenderer` | Preserved | Tests |
| Expanded CPU benchmark (median, spread, memory, scaling, spatial) | Implemented | Measured results below |
| Automated tests (49 cases) | Passing | `ctest`: 1/1 test executable passed |
| Sanitizers (AddressSanitizer + UndefinedBehaviorSanitizer) | Passing locally | 49/49 tests under `-fsanitize=address,undefined` |
| Studio (React + TypeScript + Vite) | Builds | `tsc --noEmit && vite build` succeeded |
| GitHub Actions CI (Linux + Windows C++, Studio, sanitizers) | Workflow exists | Not yet observed on GitHub |
| Documentation | Written | Matches code in this repository |

## Repository structure

```text
rucyd-flux/
├── .devcontainer/            Codespaces setup
├── .github/workflows/ci.yml  C++ (Linux/Windows), sanitizers, Studio CI
├── docs/
│   ├── ARCHITECTURE.md
│   ├── ROADMAP.md
│   ├── DEVELOPMENT.md
│   ├── AI_CONTRIBUTIONS.md
│   ├── architecture/adr-0001-phase-0.md
│   ├── architecture/adr-0002-phase-1.md
│   └── benchmarks/README.md
├── engine/
│   ├── include/flux/         Public headers
│   ├── src/                  Implementation + CLI
│   ├── tests/                Dependency-free test runner and 49 tests
│   └── CMakeLists.txt
├── scripts/
│   ├── benchmark.sh          Build Release and run one benchmark
│   └── benchmark-suite.sh    Build Release and refresh the Studio snapshot
├── studio/                   React + TypeScript + Vite Studio
├── CMakeLists.txt
├── LICENSE
└── README.md
```

## Quick start

### C++ engine

Requires CMake 3.20+ and a C++23 compiler (tested with GCC 13.3.0).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DFLUX_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/engine/flux-sim --particles 1024 --seed 1337 --steps 600
./build/engine/flux-sim --layout soa --threads 2 --particles 1024 --steps 600
./build/engine/flux-sim --benchmark --layout soa --threads 2 --particles 65536 --steps 300
./build/engine/flux-sim --benchmark-all --particles 65536 --steps 300
```

On Windows with Visual Studio generators, add `--config Release` to the build and
`-C Release` to `ctest`. The CLI path is then
`.\build\engine\Release\flux-sim.exe`.

### Studio

Requires Node.js 20+ (tested with Node 22/24 locally; CI uses Node 22).

```bash
cd studio
npm ci
npm run dev       # local development server
npm run build     # type-check and production build in studio/dist
```

## Measured benchmark snapshot

Measured on 2026-12-23 in a GitHub Codespaces container (Linux x86_64, AMD EPYC 7763,
2 vCPUs, GCC 13.3.0, Release build, 5 repetitions, median reported):

```text
layout  threads  median_wall_s  median_updates_per_s  bytes/particle
AoS     1        0.109581       179,418,495           32
AoS     2        0.131354       149,678,175           32
SoA     1        0.108241       181,639,765           32
SoA     2        0.130803       150,308,984           32
```

Spatial query benchmark (65,536 particles, 5,000 queries, radius 0.05, cell size 0.05):
grid speedup 3.89x over brute force; all results matched the brute-force reference.

Threading on this 2-vCPU shared container was not faster than single-thread at this
size. A rerun at 262,144 particles showed 2 threads about 11% faster than 1 thread.
These numbers describe only this machine. Reproduce them with
`./scripts/benchmark-suite.sh`; full details are in
[docs/benchmarks/README.md](docs/benchmarks/README.md).

## Known limitations

- **No GPU backend.** The simulation is CPU-only. `Renderer` is an interface with a
  null implementation and an ASCII implementation. D3D11, Vulkan, OpenGL, and bgfx are
  not integrated.
- **The Studio is not connected to the C++ engine.** It shows a checked-in snapshot
  built from real benchmark output. It does not run simulations or call the engine.
- **Memory layout is not a win by itself.** AoS and SoA use the same 32 bytes per
  particle with 64-bit components. Measured differences at this size are within noise.
- **Multithreading has overhead.** The worker pool uses a mutex/condition-variable
  dispatch per `parallelFor` call. Gains depend on machine cores and CPU quota. At
  65,536 particles and 300 steps on the 2-vCPU container, 2 threads were slower than 1.
- **Spatial grid is an index only.** The simulation step does not use neighbor queries
  yet. The grid stores a copy of particle positions in addition to the particle data.
- **Windows build not executed in the audit environment.** The code avoids
  platform-specific APIs and CI includes a `windows-latest` job, but that job has not
  been observed running yet.
- **No CI run observed.** The workflow file exists and the same commands pass locally
  on Linux.
- **ThreadSanitizer not executed locally.** It could not start in this container
  (`unexpected memory mapping`). ASan/UBSan ran clean.
- **Determinism scope.** Initial state and stepping are deterministic across layouts
  and thread counts on the same build and machine. Results can still depend on compiler
  floating-point optimizations (for example fused multiply-add) if those differ between
  builds.

## Documentation

- [Architecture](docs/ARCHITECTURE.md)
- [Development](docs/DEVELOPMENT.md)
- [Roadmap](docs/ROADMAP.md)
- [AI contributions](docs/AI_CONTRIBUTIONS.md)
- [Benchmark details](docs/benchmarks/README.md)
