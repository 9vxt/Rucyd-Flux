# Roadmap

## Phase 0 — Foundation and toolchain validation

Status: implemented and verified on Linux (GCC 13.3.0, CMake 3.28.3, Node 24).

Delivered:

- C++23 core library with deterministic particle simulation.
- Configurable particle count, seed, delta time, bounds, and speed range.
- Elastic boundary reflection, including multi-reflection steps.
- Renderer abstraction with null and ASCII implementations.
- CLI with validated options and benchmark mode.
- 19 automated test cases; all pass locally.
- React + TypeScript + Vite Studio showing project info, config, particle count, and a
  captured benchmark snapshot.
- GitHub Actions workflow for Linux/Windows C++ and Studio.
- Codespaces devcontainer.
- Documentation and MIT license.

Not yet verified:

- GitHub-hosted CI run (workflow exists, not observed).
- Windows native build.

## Phase 1 — Core simulation and systems

Status: implemented and verified on Linux (GCC 13.3.0, CMake 3.28.3, Node 22.24.0).

Delivered:

- **Memory architecture** — `AoSStorage` and `SoAStorage`, a `ParticleLayout` setting,
  cache-friendly component access, pre-sized allocation, and `memoryUsageBytes()`
  reporting. Measured memory is 32 bytes per particle for both layouts (64-bit
  components); differences between layouts in timing were within noise at 65,536
  particles.
- **Multithreaded simulation** — `SimulationEngine` with configurable `threadCount`
  and a reusable `WorkerPool`. The Phase 0 `Simulation` class remains as the
  single-threaded AoS reference. States are bit-identical across layout and thread
  count. On the 2-vCPU Codespaces container, 2 threads were slower at 65,536 particles;
  a rerun at 262,144 particles was about 11% faster with 2 threads.
- **Spatial partitioning** — optional `UniformGrid` with boundary clamping, empty-cell
  handling, compressed cell storage, sorted radius queries, and a brute-force reference.
  Tested against brute force. Measured speedup was 3.89x for 65,536 particles and 5,000
  queries at radius 0.05 on the test machine.
- **Benchmarking** — median, mean, sample standard deviation, min, max, memory bytes,
  AoS vs SoA, thread scaling, spatial query speedup, checksum consumption, environment
  metadata (OS, CPU, compiler, build type, hardware threads), and JSON export.
- **Testing** — 49 automated tests. AddressSanitizer and UndefinedBehaviorSanitizer run
  clean. ThreadSanitizer could not start in this container.
- **Studio** — shows backend layout, worker thread count, memory per particle,
  benchmark comparisons, spatial benchmark, and repeated-capture history. Every section
  is labelled Configured or Measured. The Studio still reads a static JSON snapshot.
- **Documentation** — architecture, roadmap, development, benchmark details, AI
  contributions, and ADR 0002.

Not yet verified:

- GitHub-hosted CI run (workflow updated, not observed).
- Windows native build.
- ThreadSanitizer (container blocked its memory mapping).
- Studio appearance in a browser (no browser was available).

## Phase 2 — Candidates (not started)

Ideas only; none of these are implemented.

1. **Neighbor-based simulation features** — e.g. short-range repulsion using the
   spatial grid, with tests and a determinism design for particle-particle coupling.
2. **Low-overhead worker synchronization** — compare the current mutex/condvar dispatch
   with a measured alternative on larger particle counts and more cores.
3. **Spatial grid integration** — benchmark grid cell sizes, avoid copying positions,
   and measure real neighbor workloads.
4. **CLI visualization** — optional ASCII frame output through `AsciiRenderer`.
5. **Live Studio path** — a real path from engine to Studio, for example a WASM build.
   Must not be presented as live until it is.
6. **Graphics backend prototype** — evaluate one low-risk backend in an environment
   with a GPU. Keep the `Renderer` boundary.
7. **Windows validation** — run the CI matrix on GitHub and record the result.

## Principles for next phases

- Do not claim a feature is complete without a passing command or test.
- Keep paid services out of the project.
- Preserve the dependency-light design unless a dependency adds clear value.
- Do not claim a performance gain without measurements that show it.
