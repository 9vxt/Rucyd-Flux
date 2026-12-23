# ADR 0001 — Phase 0 foundation decisions

Status: accepted
Date: 2026-12-23

## Context

The repository started with only a one-line README. Phase 0 requires a verified
foundation: C++23 particle simulation, tests, a static Studio, CI, and honest
documentation. The development environment is GitHub Codespaces with no reliable GPU.

## Decisions

### 1. CPU-only simulation with a renderer interface

The engine stores particles as plain structs and steps them on the CPU. Rendering is
behind an abstract `Renderer` class. Phase 0 ships `NullRenderer` and `AsciiRenderer`.

Reason: the environment has no guaranteed GPU. A stable interface keeps future D3D11,
Vulkan, OpenGL, or bgfx work separable from simulation logic.

### 2. Determinism from raw MT19937 output

Initialization uses raw `std::mt19937` outputs mapped to `[0, 1)` with 53 bits. It
avoids `std::uniform_real_distribution`, whose mapping is implementation-defined.

Reason: same seed should give the same result across compilers. Floating-point
optimization differences can still affect long runs; this is documented.

### 3. Dependency-free test harness

Tests use a ~100-line header-only harness instead of GoogleTest.

Reason: no network or package dependency for local builds and CI, small footprint.
Tradeoff: fewer features than GoogleTest. Can be replaced later if needed.

### 4. Static Studio data snapshot

The Studio imports `benchmark.json` at build time.

Reason: Phase 0 does not require an engine-to-Studio bridge. Presenting a real measured
snapshot and labeling it clearly avoids fake live integration.

### 5. Shallow structure with clear ownership

`engine/` owns C++ code. `studio/` owns web code. `docs/` holds project documents.
Root `CMakeLists.txt` only configures options and adds subdirectories.

Reason: easy to navigate and extend without circular build dependencies.
