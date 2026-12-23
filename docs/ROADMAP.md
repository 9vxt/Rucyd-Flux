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

## Phase 1 — Candidates (not started)

Ideas only; none of these are implemented.

1. **Spatial acceleration** — uniform grid or spatial hash for neighbor queries, with
   before/after benchmark numbers.
2. **Simulation features** — gravity, drag, or particle collisions, each with tests and
   determinism checks.
3. **CLI visualization** — optional ASCII frame output through `AsciiRenderer`.
4. **Studio integration** — a real path from the engine to the Studio, for example an
   exported JSON snapshot command (`flux-sim --export`) or a WASM build. Must not be
   presented as live until it is.
5. **Graphics backend prototype** — evaluate one low-risk backend in an environment
   with a GPU. Keep the `Renderer` boundary.
6. **Test depth** — property tests for conservation of speed, energy checks, and
   long-run stability.
7. **Windows validation** — run the CI matrix on GitHub and record the result.

## Principles for next phases

- Do not claim a feature is complete without a passing command or test.
- Keep paid services out of the project.
- Preserve the dependency-light design unless a dependency adds clear value.
