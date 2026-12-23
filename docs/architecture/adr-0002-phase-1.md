# ADR 0002 — Phase 1 core simulation and systems

Date: 2026-12-23
Status: Accepted

## Context

Phase 0 provided a single-threaded AoS simulation, a CLI, a best-only benchmark, and
a static Studio. Phase 1 asked for AoS and SoA storage, multithreading, spatial
partitioning, trustworthy benchmark statistics, tests with sanitizers, and Studio
visibility. Existing Phase 0 behavior had to keep working.

## Decisions

### 1. Keep `Simulation` as the reference and add `SimulationEngine`

`Simulation` stays as the single-threaded AoS reference with its original API, so the
19 Phase 0 tests keep checking the same behavior. `SimulationEngine` adds layout and
thread choices. It reuses the exact RNG sequence and step arithmetic, and tests compare
it bit-for-bit against `Simulation`.

Tradeoff: two simulation classes exist. `Simulation` rejects non-default layout and
thread settings instead of silently ignoring them, so mismatch is explicit. The shared
logic is small (validation, reflection, RNG mapping).

### 2. Storage as two concrete types, steps as a template

`AoSStorage` and `SoAStorage` expose the same `posX/posY/velX/velY/set/get/size`
interface. The step loop is a function template over the storage type. This keeps
benchmark code identical for both layouts and lets the compiler inline accessors.

Tradeoff: SoA step uses four memory streams (one per component); AoS uses one interleaved
stream. Both store 32 bytes per particle with `double`. AoS and SoA are therefore a fair
access-pattern comparison, not a memory-size comparison. The measurement shows no clear
winner at the tested sizes on this machine.

### 3. Reusable `WorkerPool` with static contiguous slices

The pool is created once per simulation and reused for every step. `parallelFor` uses
static slices so the assignment of particles to threads is deterministic and no work
stealing state exists. The calling thread does slice 0. No per-step heap allocation of
threads, no atomics in the particle loop.

Tradeoff: one mutex/condition-variable dispatch per step. At 65,536 particles the
synchronization and wake-up cost was large enough that 2 threads were slower than 1 on
the 2-vCPU shared container. The threshold of 256 particles avoids the cost for tiny
workloads. Alternative: a persistent spin-wait barrier could reduce latency but would
burn CPU while idle; this was not measured, so it is not claimed as an improvement.

### 4. Determinism is a property of the algorithm, not of timing

Particles are independent in the current model, so thread partitioning does not affect
results. Tests enforce bit-identical states across layout and thread count. If future
features couple particles (for example collisions), this guarantee will need a different
design and must not be assumed.

### 5. Spatial grid as an optional index with a reference query

`UniformGrid` stores compressed cell index arrays and copied positions, and provides a
sorted radius query. `bruteForceRadiusQuery` is the reference. The grid is not wired
into the step; no simulation feature currently needs neighbor queries. Keeping it
separate avoids paying build cost when unused and keeps the step deterministic and
simple.

Tradeoff: the grid copies positions (memory overhead) and returns a sorted vector per
query (allocation cost included in the benchmark for both methods). Cell count has a
16.7M guard against tiny cell sizes.

### 6. Benchmark reports median and spread, and consumes results

All benchmark timings keep every repetition and report median, mean, sample standard
deviation, min, and max. Median wall time drives throughput. Final state checksum is
recorded in the result; repeated checksums must match. Environment facts are read from
the OS and compiler, with `"unknown"` fallback.

Tradeoff: benchmark results are noisier on shared cloud containers; the spread fields
show that instead of hiding it behind a single best number.

### 7. Studio reads a generated JSON snapshot and labels provenance

`flux-sim --benchmark-all --json` writes the snapshot that the Studio imports. Every
section is labelled Configured or Measured. History points are real repeated captures
on the same machine in one suite session; they show run-to-run variability, not code
changes across versions.

Tradeoff: the Studio still does not call the engine live. A WASM build or native bridge
remains future work and must not be described as live before it exists.

## Consequences

- Phase 0 API and tests remain valid.
- New tests raise the suite from 19 to 49 cases; ASan/UBSan pass locally. TSan could not
  start in this container.
- Two threads did not improve throughput at 65,536 particles on the 2-vCPU container; a
  rerun at 262,144 particles showed about 11% improvement. Both measurements are
  recorded honestly instead of assuming scaling.
- Windows CI and GitHub-hosted CI runs remain unverified from this environment.
