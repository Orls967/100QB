// V8 hot-loop allocation proxy (SPEC Section 4, QNT-18):
// Measures real GC events via PerformanceObserver({ entryTypes: ['gc'] }) and heapUsed delta
// during the mini-grid brute-force hot loop after explicit globalThis.gc() (--expose-gc).

import { PerformanceObserver } from 'node:perf_hooks';
import { nunchiRowBruteforce } from './bruteforce.js';
import { Fnv1a64 } from './treehash.js';

export interface AllocProbeResult {
  gcExposed: boolean;
  gcEvents: number;
  heapDeltaBytes: number;
  cellsTimed: number;
}

export async function measureHotLoopAllocsProxy(): Promise<AllocProbeResult> {
  const gcFn = (globalThis as unknown as { gc?: () => void }).gc;
  const gcExposed = typeof gcFn === 'function';
  const hasher = new Fnv1a64();
  const nk = 200_000;

  // Warm up V8 JIT / IC so compilation allocations do not pollute the measured hot loop.
  for (let w = 0; w < 3; w++) {
    nunchiRowBruteforce(0, 0.04, 1.5, -0.3, 0.4, nk, false, hasher);
  }

  if (gcExposed) gcFn();
  await new Promise<void>((r) => setImmediate(r));

  let gcEvents = 0;
  const obs = new PerformanceObserver((list) => {
    gcEvents += list.getEntries().length;
  });
  obs.observe({ entryTypes: ['gc'] });

  const heapBefore = process.memoryUsage().heapUsed;
  for (let rep = 0; rep < 5; rep++) {
    nunchiRowBruteforce(rep, 0.04, 1.5, -0.3, 0.4, nk, false, hasher);
  }
  const heapAfter = process.memoryUsage().heapUsed;

  await new Promise<void>((r) => setImmediate(r));
  obs.disconnect();

  return {
    gcExposed,
    gcEvents,
    heapDeltaBytes: heapAfter - heapBefore,
    cellsTimed: nk * 5,
  };
}
