# RUCYD FLUX

**Design the Dream, Live the Code.**

RUCYD FLUX is a modular real-time graphics and systems engineering laboratory.
This repository contains the Phase 0 foundation: a deterministic C++23 CPU particle
simulation, automated tests, a CLI, a benchmark, and a static TypeScript/React Studio.

- Organization: RUCYD
- License: MIT
- Target OS: Windows 10 x64 (CI also targets Ubuntu Linux)
- Development environment: GitHub Codespaces
- Status: Phase 0 foundation implemented and verified on Linux. See "Known limitations".

## What exists and is verified

| Component | Status | Evidence |
| --- | --- | --- |
| C++23 engine (particles, simulation, reflection) | Implemented | Builds with GCC 13.3.0, no warnings |
| Deterministic simulation (fixed seed) | Implemented | Tests + identical CLI output across two runs |
| Configurable particle count, delta time, bounds | Implemented | Tests + CLI |
| CLI (`flux-sim`) with `--help` and validation | Implemented | Manual runs, invalid input exits with code 2 |
| Renderer abstraction + `NullRenderer` + `AsciiRenderer` | Implemented | Tests |
| CPU benchmark | Implemented | Measured result below |
| Automated tests (19 cases) | Passing | `ctest`: 1/1 test executable passed |
| Studio (React + TypeScript + Vite) | Builds | `tsc --noEmit && vite build` succeeded |
| GitHub Actions CI (Linux + Windows C++, Studio) | Workflow added | Not yet observed on GitHub |
| Documentation | Written | Matches code in this repository |

## Repository structure

```text
rucyd-flux/
├── .devcontainer/            Codespaces setup
├── .github/workflows/ci.yml  C++ and Studio CI
├── docs/
│   ├── ARCHITECTURE.md
│   ├── ROADMAP.md
│   ├── DEVELOPMENT.md
│   ├── AI_CONTRIBUTIONS.md
│   ├── architecture/adr-0001-phase-0.md
│   └── benchmarks/README.md
├── engine/
│   ├── include/flux/         Public headers
│   ├── src/                  Implementation + CLI
│   ├── tests/                Dependency-free test runner and 19 tests
│   └── CMakeLists.txt
├── scripts/benchmark.sh      Build Release and run benchmark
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
./build/engine/flux-sim --benchmark --particles 65536 --steps 300
```

On Windows with Visual Studio generators, add `--config Release` to the build and
`-C Release` to `ctest`. The CLI path is then
`.\build\engine\Release\flux-sim.exe`.

### Studio

Requires Node.js 20+ (tested with Node 24 locally; CI uses Node 22).

```bash
cd studio
npm ci
npm run dev       # local development server
npm run build     # type-check and production build in studio/dist
```

## Measured benchmark snapshot

Measured on 2026-12-23 in a GitHub Codespaces container (Linux x86_64, AMD EPYC 7763,
2 vCPU, GCC 13.3.0, Release build):

```text
$ ./build/engine/flux-sim --benchmark --particles 65536 --steps 300
particles: 65536
steps: 300
warmup steps: 30
repetitions: 3
best wall time: 0.049011 s
steps per second: 6121.076984
particle updates per second: 401150901.217386
```

These numbers describe only that machine. Reproduce them with `scripts/benchmark.sh`.
The Studio displays this same snapshot from a checked-in JSON file.

## Known limitations

- **No GPU backend.** The simulation is CPU-only. `Renderer` is an interface with a
  null implementation and an ASCII implementation. D3D11, Vulkan, OpenGL, and bgfx are
  not integrated.
- **The Studio is not connected to the C++ engine.** It shows a static benchmark
  snapshot. It does not run simulations or call the engine.
- **Windows build not executed in the audit environment.** The code avoids
  platform-specific APIs and CI includes a `windows-latest` job, but that job has not
  been observed running yet.
- **No CI run observed.** The workflow file exists and the same commands pass locally
  on Linux.
- **Determinism scope.** Initial state and stepping are deterministic across platforms
  for the same seed because the engine uses raw `std::mt19937` output and its own
  mapping to floating point. Results can still depend on compiler floating-point
  optimizations (for example fused multiply-add) if those differ between builds.
- **Studio dependencies**: npm reported an install-script notice for `esbuild` during
  local install. The build still completed and produced `studio/dist`.

## Documentation

- [Architecture](docs/ARCHITECTURE.md)
- [Development](docs/DEVELOPMENT.md)
- [Roadmap](docs/ROADMAP.md)
- [AI contributions](docs/AI_CONTRIBUTIONS.md)
- [Benchmark details](docs/benchmarks/README.md)
