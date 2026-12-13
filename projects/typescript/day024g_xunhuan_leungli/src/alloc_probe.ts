// Real GC proxy measurement for loop_allocs (QNT-18, TS-06) using PerformanceObserver('gc') + heapUsed (--expose-gc).
import { PerformanceObserver } from 'node:perf_hooks';
import { processSingleClassBlocks } from './classify.js';
import { xunhuanRowBruteforce } from './bruteforce.js';
import { solveSingleClass } from './threshold.js';
import { XUNHUAN_SEED } from './rng.js';
import { SMALL_N_X } from './bigcount.js';

export interface AllocProbeResult {
  gcEvents: number;
  heapDeltaBytes: number;
  exposeGcAvailable: boolean;
}

export async function measureHotLoopAllocsProxy(): Promise<AllocProbeResult> {
  const gcFn = (globalThis as unknown as { gc?: () => void }).gc;
  const exposeGcAvailable = typeof gcFn === 'function';

  // Warm up both monomorphic hot loops (classify + bruteforce) BEFORE observing GC
  const cls = solveSingleClass(49, 75, undefined, false, false);
  const tIdx = new Int32Array([0, 750, 1499]);
  const sIdx = new Int32Array([0, 1, 99, 899]);
  const blockDigests = new Uint32Array(6);
  const blockMap = new Int32Array([0, 1, 2]);
  const sSellHi = new Float64Array(4);
  const sSellLo = new Float64Array(4);
  const sOutCnt = new Float64Array(4);

  processSingleClassBlocks(cls.classId, 49, 75, cls.zStar, tIdx, sIdx, SMALL_N_X, true, blockDigests, blockMap, sSellHi, sSellLo, sOutCnt);
  xunhuanRowBruteforce(0, 750, 99, cls, SMALL_N_X, 200_000, XUNHUAN_SEED);

  // Force GC before registering observer so pre-loop collection is not attributed to the loop
  if (exposeGcAvailable) gcFn();
  await new Promise((r) => setImmediate(r));

  let gcEvents = 0;
  const obs = new PerformanceObserver((list) => {
    gcEvents += list.getEntries().length;
  });
  obs.observe({ entryTypes: ['gc'] });

  const heapBefore = process.memoryUsage().heapUsed;
  // Measure 1,000 classify blocks (4,000 rows) + 2,000,000 brute-force Taylor cells
  for (let rep = 0; rep < 333; rep++) {
    processSingleClassBlocks(cls.classId, 49, 75, cls.zStar, tIdx, sIdx, SMALL_N_X, true, blockDigests, blockMap, sSellHi, sSellLo, sOutCnt);
  }
  xunhuanRowBruteforce(0, 750, 99, cls, SMALL_N_X, SMALL_N_X, XUNHUAN_SEED);
  const heapAfter = process.memoryUsage().heapUsed;

  await new Promise((r) => setImmediate(r));
  obs.disconnect();

  return {
    gcEvents,
    heapDeltaBytes: Math.max(0, heapAfter - heapBefore),
    exposeGcAvailable,
  };
}
