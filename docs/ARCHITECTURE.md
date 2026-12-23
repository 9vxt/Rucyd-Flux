# Architecture

## Overview

RUCYD FLUX is split into three parts with clear boundaries:

1. **Engine (`flux_engine`, C++23 static library)** — pure simulation logic with no
   platform or graphics API dependencies.
2. **CLI (`flux-sim`)** — argument parsing, normal runs, and benchmark runs.
3. **Studio (`studio/`)** — a static React + TypeScript page that displays project
   information and a captured benchmark snapshot. It does not call the engine.

```text
engine/include/flux/
  particle.hpp     Vec2, Particle
  simulation.hpp   SimulationConfig, Simulation, validateConfig, reflectAxis
  renderer.hpp     Renderer, NullRenderer, AsciiRenderer
  benchmark.hpp    BenchmarkConfig, BenchmarkResult, runBenchmark
engine/src/
  simulation.cpp   Deterministic initialization and stepping
  renderer.cpp     Headless and ASCII renderer implementations
  benchmark.cpp    Timed simulation runs using std::chrono::steady_clock
  main.cpp         flux-sim command-line interface
engine/tests/
  test_framework.hpp   Minimal self-registering test harness
  test_main.cpp        Runs all registered tests
  simulation_tests.cpp 13 tests
  benchmark_tests.cpp  2 tests
  renderer_tests.cpp   4 tests
```

## Simulation model

- A `Particle` stores a 2D position and velocity (`Vec2`, `double` components).
- `SimulationConfig` sets particle count, seed, delta time, world bounds, speed range,
  and particle radius.
- `validateConfig` rejects bad input with `std::invalid_argument`: zero particles,
  non-positive or non-finite delta time or bounds, invalid speed ranges, negative
  radius, and bounds that cannot contain a particle.
- Initial positions are uniform inside `[radius, width - radius]` and
  `[radius, height - radius]`. Initial directions are uniform in `[0, 2*pi)` and speeds
  are uniform in `[minSpeed, maxSpeed]`.
- Random values come from `std::mt19937` seeded with `config.seed`. A local helper maps
  two raw 32-bit outputs to a 53-bit value in `[0, 1)`. The engine does not use
  `std::uniform_real_distribution`, whose output is implementation-defined.
- `Simulation::step` advances each particle by `velocity * deltaTime`. Each axis uses
  elastic reflection at `[radius, bounds - radius]`. `reflectAxis` loops until the
  remaining travel is consumed, so one large step can produce several reflections.
- `Simulation::reset` recreates the initial state from the seed and resets `stepCount`.
- `kineticEnergy` returns the sum of `0.5 * speed^2` (mass = 1). `meanSpeed` returns
  the arithmetic mean speed.

## Renderer abstraction

`Renderer` defines `beginFrame`, `drawParticles`, and `endFrame`. Two implementations
exist:

- `NullRenderer`: discards all calls; used for headless operation.
- `AsciiRenderer`: rasterizes particles into a character grid and returns it through
  `frame()`. Row 0 corresponds to world `y = 0`. Out-of-range positions are clamped.

No GPU backend is implemented. A future backend must implement `Renderer` without
changing the simulation core.

## Benchmark

`runBenchmark` validates its configuration, then for each repetition:

1. Constructs a fresh `Simulation` from the same configuration.
2. Runs `warmupSteps` untimed steps.
3. Times `steps` calls to `Simulation::step` with `std::chrono::steady_clock`.
4. Keeps the fastest repetition.

It reports wall time, steps per second, and particle updates per second. It is
single-threaded and CPU-only.

## Test framework choice

The project uses a small header-only test harness (`engine/tests/test_framework.hpp`)
instead of GoogleTest. Reason: zero external dependency, offline builds, and simple
CI. The tradeoff is fewer built-in features than GoogleTest (no fixtures, parameterized
tests, or test discovery beyond the macro). If the test suite grows, switching to
GoogleTest via CMake `FetchContent` is a reasonable next step.

## Studio data flow

`studio/src/data/benchmark.json` is a checked-in snapshot produced by a real benchmark
run. `App.tsx` imports it at build time and renders it. There is no runtime bridge to
the engine. The UI states this explicitly.

## Decisions

See [ADR 0001](architecture/adr-0001-phase-0.md) for Phase 0 choices and tradeoffs.
