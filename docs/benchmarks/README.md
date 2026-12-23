# Benchmarks

## Captured result — 2026-12-23

Environment:

- GitHub Codespaces container
- Linux x86_64
- CPU: AMD EPYC 7763 64-Core Processor, 2 vCPUs allocated to the container
- Compiler: GCC 13.3.0
- Build: CMake Release (`-O3` default from Release flags)
- Engine version: Phase 0 (commit state at audit time)

Command:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DFLUX_BUILD_TESTS=ON
cmake --build build --parallel
./build/engine/flux-sim --benchmark --particles 65536 --steps 300
```

Output:

```text
RUCYD FLUX benchmark (CPU, single thread)
particles: 65536
steps: 300
warmup steps: 30
repetitions: 3
best wall time: 0.049011 s
steps per second: 6121.076984
particle updates per second: 401150901.217386
```

## Method

- Single thread.
- Each repetition creates a fresh `Simulation` with the same seed (1337), runs 30
  untimed warmup steps, then times 300 steps with `std::chrono::steady_clock`.
- Three repetitions; the fastest wall time is reported.
- "Particle updates per second" = particleCount * steps / best wall time.
- The benchmark measures simulation stepping only, not rendering, initialization, or
  process startup.

## Reproduce

```bash
./scripts/benchmark.sh
```

Or run the command above directly. On Windows, substitute
`.\build\engine\Release\flux-sim.exe`.

## Caveats

- These numbers apply only to the machine above. CPU contention in a shared container
  can change timings between runs.
- No baseline exists yet. Do not compare future changes to these numbers without
  re-running both versions on the same machine.
- The Studio displays this snapshot from `studio/src/data/benchmark.json`.
