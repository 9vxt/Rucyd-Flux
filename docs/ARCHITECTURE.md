# Architecture

## Overview

RUCYD FLUX is split into three parts with clear boundaries:

1. **Engine (`flux_engine`, C++23 static library)** — simulation logic with no
   platform or graphics API dependencies. Links only the platform thread library.
2. **CLI (`flux-sim`)** — argument parsing, normal runs, single benchmarks, and the
   full comparison suite with optional JSON output.
3. **Studio (`studio/`)** — a static React + TypeScript page that displays
   configuration values and a captured benchmark snapshot. It does not call the engine.

```text
engine/include/flux/
  particle.hpp         Vec2, Particle
  storage.hpp          ParticleLayout, AoSStorage, SoAStorage
  simulation.hpp       SimulationConfig, Simulation (AoS single-thread reference)
  simulation_engine.hpp SimulationEngine (layout + threads), WorkerPool
  worker_pool.hpp      WorkerPool (reusable threads, static slices, parallelFor)
  spatial_grid.hpp     UniformGrid, bruteForceRadiusQuery
  renderer.hpp         Renderer, NullRenderer, AsciiRenderer
  benchmark.hpp        BenchmarkConfig/Result, SpatialBenchmark*, Suite*, JSON export
engine/src/
  simulation.cpp       Deterministic initialization and stepping (reference)
  simulation_engine.cpp Backend using AoS/SoA storage and WorkerPool
  worker_pool.cpp      Thread creation, dispatch, exception propagation
  spatial_grid.cpp     Uniform grid build and radius queries
  benchmark.cpp        Timed runs, statistics, environment, spatial benchmark, suite
  renderer.cpp         Headless and ASCII renderer implementations
  main.cpp             flux-sim command-line interface
engine/tests/
  test_framework.hpp        Minimal self-registering test harness
  test_main.cpp             Runs all registered tests
  simulation_tests.cpp      13 Phase 0 reference tests
  simulation_engine_tests.cpp Engine and worker pool tests
  storage_tests.cpp         AoS/SoA storage tests
  spatial_grid_tests.cpp    Grid and brute-force reference tests
  benchmark_tests.cpp       Benchmark, spatial, environment, and JSON tests
  renderer_tests.cpp        4 renderer tests
```

## Simulation model

- A `Particle` stores a 2D position and velocity (`Vec2`, `double` components).
- `SimulationConfig` sets particle count, seed, delta time, world bounds, speed range,
  particle radius, memory layout (`layout`), and worker thread count (`threadCount`).
- `validateConfig` rejects bad input with `std::invalid_argument`: zero particles,
  non-positive or non-finite delta time or bounds, invalid speed ranges, negative
  radius, bounds that cannot contain a particle, an unknown layout, or `threadCount`
  outside `[1, 1024]`.
- Initial positions are uniform inside `[radius, width - radius]` and
  `[radius, height - radius]`. Initial directions are uniform in `[0, 2*pi)` and speeds
  are uniform in `[minSpeed, maxSpeed]`.
- Random values come from `std::mt19937` seeded with `config.seed`. A local helper maps
  two raw 32-bit outputs to a 53-bit value in `[0, 1)`. The engine does not use
  `std::uniform_real_distribution`, whose output is implementation-defined.
- Stepping advances each particle by `velocity * deltaTime`. Each axis uses elastic
  reflection at `[radius, bounds - radius]`. `reflectAxis` loops until the remaining
  travel is consumed, so one large step can produce several reflections.

## Two simulation classes

### `Simulation` — reference implementation

`Simulation` is the Phase 0 single-threaded AoS reference. Its API is unchanged. It
rejects configurations with `layout != AoS` or `threadCount != 1` so that a caller
cannot silently get different behavior from the requested settings. The existing
Phase 0 tests use it as the source of truth for initialization and stepping.

### `SimulationEngine` — configurable backend

`SimulationEngine` supports AoS and SoA storage and `threadCount` total worker threads
(the calling thread is one of them). It shares the exact initialization code sequence
and RNG mapping with `Simulation`, so the same config produces a bit-identical initial
state. The tests compare it against `Simulation` particle by particle.

Storage (`storage.hpp`):

- `AoSStorage`: `std::vector<Particle>`. Position and velocity of one particle are
  adjacent in memory. Accessors return references to components.
- `SoAStorage`: four `std::vector<double>` arrays (x, y, vx, vy). Each component is
  contiguous.
- Both report data bytes through `memoryUsageBytes()`; container overhead is excluded.
  With `double` components both layouts use 32 bytes per particle. The difference is
  access order, not size.

Stepping uses a template over the storage type:

```text
for i in [begin, end):
    reflectAxis(posX(i), velX(i), lowX, highX, dt)
    reflectAxis(posY(i), velY(i), lowY, highY, dt)
```

Every particle depends only on its own state. A slice of particle indices is
independent of every other slice, so splitting work across threads does not change any
per-particle arithmetic or floating-point operation order. The tests verify that AoS
and SoA, single-thread and multithread runs are bit-identical after 120 steps.

`SimulationEngine` creates one `WorkerPool` in its constructor. Steps reuse the pool;
no threads are created per step. `threadCount == 1`, or a particle count below 256,
runs inline on the calling thread.

## Worker pool

`WorkerPool(threadCount)` spawns `threadCount - 1` threads once and keeps them until
destruction. `parallelFor(count, fn)` splits `[0, count)` into contiguous static slices
and calls `fn(begin, end, workerIndex)`. The calling thread handles slice 0 and waits
for the other slices. Synchronization uses one mutex and two condition variables per
dispatch. Exceptions in any slice are stored and rethrown on the calling thread after
all slices finish; the pool stays usable. Calls are blocking and not reentrant.

## Spatial grid

`UniformGrid(worldWidth, worldHeight, cellSize)` is an optional acceleration index; the
simulation step does not use it. Cells use ceiling division, so partial edge cells are
covered. `build` stores particles in compressed row form (`offsets_` + `indices_`) and
copies particle positions for distance checks. Positions outside the world clamp to the
nearest border cell. Empty cells cost only one offset. `kMaxCells` (16,777,216) guards
against tiny cell sizes.

`queryRadius(x, y, radius, out)` visits only cells intersecting the query box, filters
by squared distance, and sorts indices ascending. `bruteForceRadiusQuery` is the simple
O(N) reference with the same contract. Tests compare the two for many query points,
radii (including 0), out-of-world points, empty input, and 20,000 particles.

## Benchmark

`runBenchmark` validates its configuration, then for each repetition:

1. Constructs a fresh `SimulationEngine` from the same configuration (this also builds
   the thread pool before timing starts).
2. Runs `warmupSteps` untimed steps.
3. Times `steps` calls to `SimulationEngine::step` with `std::chrono::steady_clock`.
4. Reads `stateChecksum()` after timing and stores it in the result, so the final state
   is consumed and the timed work cannot be discarded as dead code. If repetitions
   produce different checksums, the benchmark throws `std::logic_error`.
5. Records per-repetition wall times, then reports min, median, mean, max, sample
   standard deviation, and throughput from the median wall time.

`collectEnvironment()` reads the CPU model from `/proc/cpuinfo` on Linux or
`PROCESSOR_IDENTIFIER` on Windows, plus OS, architecture, compiler macros, build type
(compile-time `FLUX_BUILD_TYPE` from CMake), and `std::thread::hardware_concurrency()`.
Unknown values are reported as `"unknown"`, never invented.

`runSpatialBenchmark` builds a real simulation state, indexes it, generates
deterministic query points from a separate MT19937 seed, verifies every grid result
against brute force, then times grid build, grid queries, and brute-force queries over
repetitions. It reports median times and the median speedup. Hit counts are summed and
stored so query work is consumed.

`runBenchmarkSuite` runs AoS and SoA across each selected thread count (default: 1 and
powers of two up to the hardware thread count), the spatial benchmark, and repeated
headline captures for the history list. `suiteToJson` writes the Studio snapshot schema.

## Test framework choice

The project uses a small header-only test harness (`engine/tests/test_framework.hpp`)
instead of GoogleTest. Reason: zero external dependency, offline builds, and simple
CI. The tradeoff is fewer built-in features than GoogleTest (no fixtures, parameterized
tests, or test discovery beyond the macro).

## Studio data flow

`studio/src/data/benchmark.json` is a checked-in JSON snapshot produced by
`flux-sim --benchmark-all --json`. `App.tsx` imports it at build time and renders it.
The UI labels every section as **Configured** (inputs) or **Measured** (results). There
is no runtime bridge to the engine.

## Decisions

See [ADR 0001](architecture/adr-0001-phase-0.md) and
[ADR 0002](architecture/adr-0002-phase-1.md).
