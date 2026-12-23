import benchmark from './data/benchmark.json';

const simulation = benchmark.simulation;
const bench = benchmark.benchmark;

function formatInt(value: number): string {
  return value.toLocaleString('en-US');
}

function formatFixed(value: number, digits: number): string {
  return value.toLocaleString('en-US', {
    minimumFractionDigits: digits,
    maximumFractionDigits: digits,
  });
}

function formatCompact(value: number): string {
  if (value >= 1_000_000) {
    return `${formatFixed(value / 1_000_000, 1)} M`;
  }
  if (value >= 1_000) {
    return `${formatFixed(value / 1_000, 1)} k`;
  }
  return formatFixed(value, 1);
}

function Row({ label, value }: { label: string; value: string }) {
  return (
    <div className="row">
      <dt>{label}</dt>
      <dd>{value}</dd>
    </div>
  );
}

function App() {
  return (
    <div className="app">
      <header className="hero">
        <p className="eyebrow">RUCYD / Engineering Laboratory</p>
        <h1>RUCYD FLUX</h1>
        <p className="slogan">Design the Dream, Live the Code.</p>
        <p className="lede">
          A modular real-time graphics and systems laboratory. The core is a C++23 CPU
          particle simulation with deterministic state, delta-time stepping, and a
          backend-neutral renderer interface.
        </p>
        <div className="badges" aria-label="Technology stack">
          <span>C++23</span>
          <span>CMake</span>
          <span>TypeScript</span>
          <span>React</span>
          <span>Vite</span>
          <span>MIT</span>
        </div>
      </header>

      <main className="grid">
        <section className="card stat-card" aria-labelledby="particle-count-title">
          <h2 id="particle-count-title">Particle count</h2>
          <p className="stat">{formatInt(simulation.particleCount)}</p>
          <p className="muted">Particles in the captured benchmark run.</p>
        </section>

        <section className="card" aria-labelledby="project-title">
          <h2 id="project-title">Project information</h2>
          <dl>
            <Row label="Name" value="RUCYD FLUX" />
            <Row label="Organization" value="RUCYD" />
            <Row label="License" value="MIT" />
            <Row label="Target OS" value="Windows 10 x64" />
            <Row label="Development" value="GitHub Codespaces (Linux)" />
            <Row label="Engine language" value="C++23" />
            <Row label="Studio" value="React + TypeScript + Vite" />
            <Row label="Status" value="Phase 0 foundation" />
          </dl>
        </section>

        <section className="card wide" aria-labelledby="config-title">
          <h2 id="config-title">Simulation configuration</h2>
          <div className="rows-2col">
            <dl>
              <Row label="Particle count" value={formatInt(simulation.particleCount)} />
              <Row label="Random seed" value={formatInt(simulation.seed)} />
              <Row label="Delta time" value={`${formatFixed(simulation.deltaTime, 6)} s`} />
              <Row label="Bounds" value={`${simulation.boundsWidth} x ${simulation.boundsHeight}`} />
            </dl>
            <dl>
              <Row label="Min speed" value={`${simulation.minSpeed} units/s`} />
              <Row label="Max speed" value={`${simulation.maxSpeed} units/s`} />
              <Row label="Particle radius" value={`${simulation.particleRadius} units`} />
              <Row label="Boundary handling" value="Elastic reflection" />
            </dl>
          </div>
        </section>

        <section className="card wide" aria-labelledby="benchmark-title">
          <h2 id="benchmark-title">Benchmark results</h2>
          <div className="stats-row">
            <div className="mini-stat">
              <span className="mini-label">Particle updates / s</span>
              <span className="mini-value">{formatCompact(bench.particleUpdatesPerSecond)}</span>
            </div>
            <div className="mini-stat">
              <span className="mini-label">Steps / s</span>
              <span className="mini-value">{formatFixed(bench.stepsPerSecond, 1)}</span>
            </div>
            <div className="mini-stat">
              <span className="mini-label">Best wall time</span>
              <span className="mini-value">{formatFixed(bench.bestWallTimeSeconds * 1000, 1)} ms</span>
            </div>
          </div>
          <dl>
            <Row label="Steps per repetition" value={formatInt(bench.steps)} />
            <Row label="Warmup steps" value={formatInt(bench.warmupSteps)} />
            <Row label="Repetitions (best kept)" value={formatInt(bench.repetitions)} />
            <Row
              label="Particle updates / s (exact)"
              value={formatInt(Math.round(bench.particleUpdatesPerSecond))}
            />
            <Row label="Steps / s (exact)" value={formatFixed(bench.stepsPerSecond, 3)} />
          </dl>
          <p className="note">
            Captured {benchmark.capturedAt} on {benchmark.environment}. Command:{' '}
            <code>{benchmark.source}</code>.
          </p>
          <p className="note">
            {benchmark.note} Benchmark numbers depend on hardware and only describe the
            machine listed above.
          </p>
        </section>
      </main>

      <footer className="footer">
        <p>RUCYD FLUX — Design the Dream, Live the Code.</p>
        <p className="muted">
          Phase 0 foundation. No GPU backend exists yet. This page shows a captured data
          snapshot only.
        </p>
      </footer>
    </div>
  );
}

export default App;
