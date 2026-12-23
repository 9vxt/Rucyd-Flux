import benchmark from './data/benchmark.json';

const env = benchmark.environment;
const config = benchmark.configuration;
const results = benchmark.benchmarks;
const spatial = benchmark.spatial;
const history = benchmark.history;

const aosReference = results.find((r) => r.layout === 'AoS' && r.threadCount === 1);
const peakResult = results.reduce((best, r) =>
  r.particleUpdatesPerSecond > best.particleUpdatesPerSecond ? r : best,
);
const bytesPerParticle = results[0]?.memoryBytesPerParticle ?? 0;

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
  if (value >= 1_000_000_000) {
    return `${formatFixed(value / 1_000_000_000, 2)} G`;
  }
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

function Tag({ kind }: { kind: 'measured' | 'configured' }) {
  return (
    <span className={`tag tag-${kind}`}>
      {kind === 'measured' ? 'Measured' : 'Configured'}
    </span>
  );
}

function Bar({ ratio }: { ratio: number }) {
  const width = `${Math.max(2, Math.min(100, ratio * 100)).toFixed(1)}%`;
  return (
    <div className="bar-track" aria-hidden="true">
      <div className="bar-fill" style={{ width }} />
    </div>
  );
}

function App() {
  const maxUpdates = Math.max(...results.map((r) => r.particleUpdatesPerSecond), 1);
  const maxHistoryUpdates = Math.max(...history.map((h) => h.particleUpdatesPerSecond), 1);

  return (
    <div className="app">
      <header className="hero">
        <p className="eyebrow">RUCYD / Engineering Laboratory</p>
        <h1>RUCYD FLUX</h1>
        <p className="slogan">Design the Dream, Live the Code.</p>
        <p className="lede">
          A modular real-time graphics and systems laboratory. Phase 1 adds selectable AoS and
          SoA memory layouts, a reusable worker-thread pool, and an optional uniform spatial
          grid to the deterministic C++23 CPU particle simulation.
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
          <h2 id="particle-count-title">
            Configured particles <Tag kind="configured" />
          </h2>
          <p className="stat">{formatInt(config.particleCount)}</p>
          <p className="muted">Particle count set for the captured benchmark suite.</p>
        </section>

        <section className="card stat-card" aria-labelledby="peak-title">
          <h2 id="peak-title">
            Peak measured throughput <Tag kind="measured" />
          </h2>
          <p className="stat">{formatCompact(peakResult.particleUpdatesPerSecond)}</p>
          <p className="muted">
            Particle updates / s, {peakResult.layout}, {peakResult.threadCount} thread
            {peakResult.threadCount === 1 ? '' : 's'}.
          </p>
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
            <Row label="Status" value="Phase 1 core simulation and systems" />
          </dl>
        </section>

        <section className="card" aria-labelledby="environment-title">
          <h2 id="environment-title">
            Captured environment <Tag kind="measured" />
          </h2>
          <dl>
            <Row label="Operating system" value={env.os} />
            <Row label="CPU" value={env.cpu} />
            <Row label="Compiler" value={env.compiler} />
            <Row label="Build type" value={env.buildType} />
            <Row label="Hardware threads" value={formatInt(env.hardwareThreads)} />
            <Row label="Captured at" value={benchmark.capturedAt} />
          </dl>
          <p className="note">
            Command: <code>{benchmark.command}</code>
          </p>
        </section>

        <section className="card wide" aria-labelledby="config-title">
          <h2 id="config-title">
            Simulation configuration <Tag kind="configured" />
          </h2>
          <div className="rows-2col">
            <dl>
              <Row label="Particle count" value={formatInt(config.particleCount)} />
              <Row label="Random seed" value={formatInt(config.seed)} />
              <Row label="Delta time" value={`${formatFixed(config.deltaTime, 6)} s`} />
              <Row
                label="Bounds"
                value={`${config.boundsWidth} x ${config.boundsHeight}`}
              />
              <Row label="Min speed" value={`${config.minSpeed} units/s`} />
              <Row label="Max speed" value={`${config.maxSpeed} units/s`} />
            </dl>
            <dl>
              <Row label="Particle radius" value={`${config.particleRadius} units`} />
              <Row label="Boundary handling" value="Elastic reflection" />
              <Row label="Benchmark steps" value={formatInt(config.steps)} />
              <Row label="Warmup steps" value={formatInt(config.warmupSteps)} />
              <Row label="Repetitions" value={formatInt(config.repetitions)} />
              <Row label="Spatial cell size" value={`${config.spatialCellSize} units`} />
            </dl>
          </div>
          <p className="note">
            These are inputs to the run. They are not measurements.
          </p>
        </section>

        <section className="card wide" aria-labelledby="backend-title">
          <h2 id="backend-title">
            Backend comparison: memory layout and worker threads <Tag kind="measured" />
          </h2>
          <div className="table-wrap">
            <table>
              <thead>
                <tr>
                  <th>Backend</th>
                  <th>Layout</th>
                  <th>Threads</th>
                  <th>Median step (ms)</th>
                  <th>Median wall (ms)</th>
                  <th>Updates / s</th>
                  <th>Std dev wall (ms)</th>
                  <th>Bytes / particle</th>
                  <th>Speedup vs AoS 1T</th>
                </tr>
              </thead>
              <tbody>
                {results.map((r, index) => {
                  const speedup = aosReference
                    ? aosReference.medianWallTimeSeconds / r.medianWallTimeSeconds
                    : 0;
                  const stepMs = (r.medianWallTimeSeconds * 1000) / r.steps;
                  return (
                    <tr key={r.id}>
                      <td>{index === 0 ? 'CPU simulation' : ''}</td>
                      <td>{r.layout}</td>
                      <td>{r.threadCount}</td>
                      <td>{formatFixed(stepMs, 3)}</td>
                      <td>{formatFixed(r.medianWallTimeSeconds * 1000, 3)}</td>
                      <td>
                        <div className="cell-bar">
                          <span>{formatCompact(r.particleUpdatesPerSecond)}</span>
                          <Bar ratio={r.particleUpdatesPerSecond / maxUpdates} />
                        </div>
                      </td>
                      <td>{formatFixed(r.stdDevWallTimeSeconds * 1000, 3)}</td>
                      <td>{formatFixed(r.memoryBytesPerParticle, 1)}</td>
                      <td>{formatFixed(speedup, 2)}x</td>
                    </tr>
                  );
                })}
              </tbody>
            </table>
          </div>
          <p className="note">
            Measured on the machine above. AoS and SoA both use{' '}
            {formatFixed(bytesPerParticle, 0)} bytes per particle with 64-bit components;
            layout changes memory access order, not size. Speedup is the AoS 1-thread median wall time divided by this row's median wall
            time. Thread timing depends on the CPUs and CPU quota of the shared machine, so more
            threads can be slower.
          </p>
        </section>

        <section className="card wide" aria-labelledby="spatial-title">
          <h2 id="spatial-title">
            Spatial query benchmark: uniform grid vs brute force <Tag kind="measured" />
          </h2>
          <div className="stats-row">
            <div className="mini-stat">
              <span className="mini-label">Grid speedup</span>
              <span className="mini-value">{formatFixed(spatial.gridSpeedup, 2)}x</span>
            </div>
            <div className="mini-stat">
              <span className="mini-label">Grid query time</span>
              <span className="mini-value">
                {formatFixed(spatial.gridSeconds * 1000, 1)} ms
              </span>
            </div>
            <div className="mini-stat">
              <span className="mini-label">Brute force time</span>
              <span className="mini-value">
                {formatFixed(spatial.bruteForceSeconds * 1000, 1)} ms
              </span>
            </div>
          </div>
          <dl>
            <Row label="Particles indexed" value={formatInt(spatial.particleCount)} />
            <Row label="Queries per repetition" value={formatInt(spatial.queryCount)} />
            <Row label="Cell size" value={`${spatial.cellSize} units`} />
            <Row label="Query radius" value={`${spatial.queryRadius} units`} />
            <Row
              label="Grid build time (median)"
              value={`${formatFixed(spatial.gridBuildSeconds * 1000, 3)} ms`}
            />
            <Row
              label="Grid query time (median)"
              value={`${formatFixed(spatial.gridSeconds * 1000, 3)} ms`}
            />
            <Row
              label="Brute force query time (median)"
              value={`${formatFixed(spatial.bruteForceSeconds * 1000, 3)} ms`}
            />
            <Row
              label="Grid matches brute-force reference"
              value={spatial.resultsMatchBruteForce ? 'Yes (all queries)' : 'No'}
            />
            <Row label="Total matches consumed" value={formatInt(spatial.totalMatches)} />
          </dl>
          <p className="note">
            The grid returns the same sorted particle indices as the O(N) reference for every
            query before timing starts. Grid build time is extra work and is reported separately.
          </p>
        </section>

        <section className="card wide" aria-labelledby="history-title">
          <h2 id="history-title">
            Performance history: repeated captures <Tag kind="measured" />
          </h2>
          <div className="table-wrap">
            <table>
              <thead>
                <tr>
                  <th>Capture</th>
                  <th>Layout</th>
                  <th>Threads</th>
                  <th>Median wall (ms)</th>
                  <th>Updates / s</th>
                </tr>
              </thead>
              <tbody>
                {history.map((h, index) => (
                  <tr key={index}>
                    <td>{index + 1}</td>
                    <td>{h.layout}</td>
                    <td>{h.threadCount}</td>
                    <td>{formatFixed(h.medianWallTimeSeconds * 1000, 3)}</td>
                    <td>
                      <div className="cell-bar">
                        <span>{formatCompact(h.particleUpdatesPerSecond)}</span>
                        <Bar ratio={h.particleUpdatesPerSecond / maxHistoryUpdates} />
                      </div>
                    </td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
          <p className="note">
            Each capture is a full benchmark run of the default configuration on the same
            machine in the same suite session. Differences show run-to-run variability from
            CPU contention, not code changes.
          </p>
        </section>

        <section className="card wide" aria-labelledby="data-title">
          <h2 id="data-title">Data provenance</h2>
          <p className="note">
            {benchmark.note} All numbers on this page come from{' '}
            <code>studio/src/data/benchmark.json</code>, written by the engine command above.
            The Studio does not call the C++ engine and does not show live metrics. No GPU
            backend exists.
          </p>
        </section>
      </main>

      <footer className="footer">
        <p>RUCYD FLUX — Design the Dream, Live the Code.</p>
        <p className="muted">
          Phase 1: AoS and SoA storage, reusable worker pool, uniform spatial grid, expanded
          benchmark. Static snapshot data only.
        </p>
      </footer>
    </div>
  );
}

export default App;
