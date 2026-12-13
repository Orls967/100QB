// Real hot-loop allocation proxy via Node PerformanceObserver('gc') + heapUsed (QNT-18).

import { PerformanceObserver } from 'node:perf_hooks';
import { onggiRowBruteforce } from './bruteforce.js';
import { onggiRowClassify } from './classify.js';
import { ONGGI_SEED } from './rng.js';
import { solveRussianFromRowId } from './russian.js';

export interface AllocProbeResult {
  gcExposed: boolean;
  gcEvents: number;
  heapDeltaBytes: number;
  cellsProbed: number;
}

export async function measureHotLoopAllocsProxy(): Promise<AllocProbeResult> {
  const gcFn = (globalThis as { gc?: () => void }).gc;
  const gcExposed = typeof gcFn === 'function';

  // Warmup JIT compiler on hot loop before probing.
  const sol = solveRussianFromRowId(1500, 1e-6);
  const cls = onggiRowClassify(sol, 5_000_000, 1e-6);
  onggiRowBruteforce(1500, ONGGI_SEED, sol, cls, 5_000_000, 1e-6, 100_000);

  if (gcExposed) gcFn();

  let gcEvents = 0;
  const obs = new PerformanceObserver((list) => {
    gcEvents += list.getEntries().length;
  });
  obs.observe({ entryTypes: ['gc'] });

  const heapBefore = process.memoryUsage().heapUsed;
  const probeCells = 500_000;
  const res = onggiRowBruteforce(1500, ONGGI_SEED, sol, cls, 5_000_000, 1e-6, probeCells);
  const heapAfter = process.memoryUsage().heapUsed;

  await new Promise((r) => setImmediate(r));
  obs.disconnect();

  // Keep res live so V8 never dead-code-eliminates the loop.
  if (res.nStopBf < 0) throw new Error('unreachable');

  return {
    gcExposed,
    gcEvents,
    heapDeltaBytes: heapAfter - heapBefore,
    cellsProbed: probeCells,
  };
}
