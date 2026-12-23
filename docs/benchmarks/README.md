# Benchmarks

All values below are real outputs from the built engine. No number is estimated.

## Captured Phase 1 suite — 2026-12-23T07:50:09

Environment (read by `collectEnvironment()` from the machine):

- GitHub Codespaces container
- OS: Linux x86_64
- CPU: AMD EPYC 7763 64-Core Processor, 2 vCPUs assigned to the container
- Compiler: GCC 13.3.0
- Build: CMake Release (`FLUX_BUILD_TYPE=Release`)
- Hardware threads reported: 2

Command:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DFLUX_BUILD_TESTS=ON
cmake --build build --parallel
./build/engine/flux-sim --benchmark-all --particles 65536 --steps 300 \
  --repetitions 5 --history 3 --json > studio/src/data/benchmark.json
```

Shared simulation configuration (inputs): 65,536 particles, seed 1337, delta time
1/60 s, bounds 1.0 x 1.0, speed range 0.05..0.5, radius 0.005, 300 timed steps,
30 warmup steps, 5 repetitions.

### Layout and thread comparison

Each entry is the median over 5 repetitions. Bytes per particle come from
`memoryUsageBytes() / particleCount`.

| Layout | Threads | Best wall (s) | Median wall (s) | Mean wall (s) | Std dev (s) | Min (s) | Max (s) | Median updates / s | Bytes / particle |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| AoS | 1 | 0.104965 | 0.109581 | 0.111987 | 0.007590 | 0.104965 | 0.122800 | 179,418,495 | 32 |
| AoS | 2 | 0.119687 | 0.131354 | 0.142425 | 0.024502 | 0.119687 | 0.174562 | 149,678,175 | 32 |
| SoA | 1 | 0.098707 | 0.108241 | 0.116211 | 0.017520 | 0.098707 | 0.142772 | 181,639,765 | 32 |
| SoA | 2 | 0.112332 | 0.130803 | 0.129520 | 0.014715 | 0.112332 | 0.151131 | 150,308,984 | 32 |

State checksum after the run (all four entries identical): `65618.929982442` (shown
to 9 decimal places here; the JSON file stores full precision). All layouts and
thread counts produced the same state.

Observations from this run:

- AoS and SoA use the same 32 bytes per particle. SoA's median was about 1.2% lower
  wall time than AoS at 1 thread, well inside the spread; this is not evidence that
  SoA is faster.
- 2 threads were **slower** than 1 thread at this particle count on this 2-vCPU shared
  container. Standard deviations are large relative to the differences, and the
  container's CPU quota is shared.

Additional single benchmark rerun (not part of the Studio snapshot), same machine and
build, to check whether more work per step changes scaling:

| Layout | Threads | Particles | Steps | Median wall (s) | Median step (ms) | Std dev (s) | Median updates / s |
| --- | --- | --- | --- | --- | --- | --- | --- |
| AoS | 1 | 262,144 | 100 | 0.165632 | 1.656316 | 0.007340 | 158,269,296 |
| AoS | 2 | 262,144 | 100 | 0.148860 | 1.488603 | 0.014692 | 176,100,628 |

At 262,144 particles, 2 threads were about 11% faster than 1 thread. This remains
modest because the container has 2 vCPUs and the pool pays a mutex/condition-variable
dispatch per step.

### Spatial query benchmark

| Measure | Value |
| --- | --- |
| Particles indexed | 65,536 |
| Queries per repetition | 5,000 |
| Cell size | 0.05 |
| Query radius | 0.05 |
| Grid build time (median) | 0.001784 s |
| Grid query time (median) | 0.105001 s |
| Brute force query time (median) | 0.408141 s |
| Grid speedup | 3.89x |
| Grid matches brute-force reference | true (all queries) |
| Total matches consumed (grid + brute passes) | 24,811,440 |

The correctness pass verifies every grid result against `bruteForceRadiusQuery` before
timing starts. Grid build time is extra work and is reported separately.

### History captures

Three repeated headline captures (AoS, 1 thread, same configuration) in the same
suite session:

| Capture | Median wall (s) | Steps / s | Median updates / s |
| --- | --- | --- | --- |
| 1 | 0.108936 | 2753.912 | 180,480,373 |
| 2 | 0.103834 | 2889.224 | 189,348,161 |
| 3 | 0.146179 | 2052.285 | 134,498,567 |

These differ only because of run-to-run variability on the shared machine. All three
history entries share the suite timestamp; they are not measurements from earlier days
or earlier code versions.

## Method

- Each repetition creates a fresh `SimulationEngine` (which creates the worker pool
  before timing), runs `warmupSteps` untimed steps, then times `steps` calls to
  `SimulationEngine::step` with `std::chrono::steady_clock`.
- Every repetition wall time is kept. Reported values: best/min, median, mean, max, and
  sample standard deviation. Throughput uses the median wall time.
- The final state checksum is read after timing and stored in the result; timed work
  therefore affects a consumed value and is not dead code. If repetitions disagree on
  the checksum, `runBenchmark` throws.
- "Median step time" = median wall time / steps.
- "Particle updates per second" = particleCount * steps / median wall time.
- Memory is particle data bytes (`memoryUsageBytes()`), excluding container overhead.
- The benchmark measures simulation stepping only, not rendering, initialization,
  process startup, or `collectEnvironment()`.
- Thread scaling defaults to 1 and powers of two up to the hardware thread count. On
  this machine that is 1 and 2.

## Reproduce

```bash
./scripts/benchmark.sh
./scripts/benchmark-suite.sh
```

Or run the commands above directly. On Windows, substitute
`.\build\engine\Release\flux-sim.exe` and note that `collectEnvironment()` reads
`PROCESSOR_IDENTIFIER` for the CPU name.

## Caveats

- These numbers apply only to the machine and container above. CPU contention in a
  shared container changes timings between runs and between sessions.
- Do not compare future changes to these numbers without re-running both versions on
  the same machine in the same session.
- The Studio displays this snapshot from `studio/src/data/benchmark.json`.
- Multithread results are honest measurements of this implementation on this machine;
  they are not a general claim about thread scaling.
