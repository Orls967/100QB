// Worker thread entrypoint using SharedArrayBuffer + Atomics.add work stealing (TS-06).
// Each worker processes surfaces/rows dynamically and posts deterministic ID-indexed results back.

import { parentPort, workerData } from 'node:worker_threads';
import { RowClassifyWorkspace } from './classify.js';
import { ComplexWorkspace } from './complex_step.js';
import { decodeSurfId } from './ssvi_ts.js';
import { Fnv1a64 } from './treehash.js';
import {
  ATLAS_TOTAL_BUCKETS,
  BfClassifierRef,
  ClassifyTaskConfig,
  OFF_ETA_GAM,
  OFF_GAM_TBIN,
  OFF_RHO_GAM,
  OFF_VVK,
  SampleRowEntry,
  classifyOneSurface,
  evalA7PairRange,
  evalAnchorsA3Row,
  runBruteforceOneRow,
  runNoiseOneTask,
  runPDEOneSurface,
} from './worker_tasks.js';

type WorkerJob =
  | {
      kind: 'classify';
      counterSab: SharedArrayBuffer;
      digestSab: SharedArrayBuffer;
      mirrorSab: SharedArrayBuffer;
      surfIds: Int32Array;
      jList: number[];
      nk: number;
      fullMode: boolean;
      sampleStride: number;
      bfRowIds: number[];
      chunkSize: number;
    }
  | {
      kind: 'bruteforce';
      counterSab: SharedArrayBuffer;
      rowIds: Int32Array;
      a1Flags: Uint8Array;
      nk: number;
    }
  | {
      kind: 'anchors_a3';
      counterSab: SharedArrayBuffer;
      rowIds: Int32Array;
      nk: number;
      kStep: number;
    }
  | {
      kind: 'anchors_a7';
      counterSab: SharedArrayBuffer;
      nkA7: number;
      nwA7: number;
      nSimp: number;
      chunkSize: number;
    }
  | {
      kind: 'pde';
      counterSab: SharedArrayBuffer;
      surfIds: Int32Array;
    }
  | {
      kind: 'noise';
      counterSab: SharedArrayBuffer;
      surfIds: Int32Array;
      ptIdxs: Int32Array;
      seed: number;
      nStreams: number;
    };

const job = workerData as WorkerJob;
const port = parentPort;
if (!port) {
  throw new Error('worker.ts must run inside worker_threads');
}

if (job.kind === 'classify') {
  const counter = new Int32Array(job.counterSab);
  const digests = new Uint32Array(job.digestSab);
  const mirrors = new Uint32Array(job.mirrorSab);
  const nSurfs = job.surfIds.length;
  const bfRowMap = new Map<number, number>();
  for (let i = 0; i < job.bfRowIds.length; i++) {
    bfRowMap.set(job.bfRowIds[i], i);
  }
  const cfg: ClassifyTaskConfig = {
    fullMode: job.fullMode,
    nk: job.nk,
    jList: job.jList,
    sampleStride: job.sampleStride,
    bfRowMap,
  };

  const ws = new RowClassifyWorkspace();
  const surfHasher = new Fnv1a64();
  const mirrorHasher = new Fnv1a64();

  // Per-worker BigInt atlas accumulators (3 classes per bucket x 540 buckets).
  const atlasOk = new BigInt64Array(ATLAS_TOTAL_BUCKETS);
  const atlasBut = new BigInt64Array(ATLAS_TOTAL_BUCKETS);
  const atlasCal = new BigInt64Array(ATLAS_TOTAL_BUCKETS);

  let totalOk = 0n;
  let totalBut = 0n;
  let totalCal = 0n;
  let h2CalCells = 0n;
  let h3Viol = 0;
  let h4Viol = 0;
  let h5aApp = 0;
  let h5aPass = 0;
  let h5bApp = 0;
  let h5bPass = 0;
  let h9SelfMis = 0;
  let c2Gt4NoBut = 0;
  let c2Gt4Tot = 0;
  let outOnly = 0;
  let bndFixed = 0;
  let maxA2 = 0.0;
  let nf = 0;
  let bv = 0;
  const samples: SampleRowEntry[] = [];
  const bfRefs: BfClassifierRef[] = [];

  const chunk = job.chunkSize;
  while (true) {
    const start = Atomics.add(counter, 0, chunk);
    if (start >= nSurfs) break;
    const end = start + chunk < nSurfs ? start + chunk : nSurfs;
    for (let idx = start; idx < end; idx++) {
      const sid = job.surfIds[idx];
      const out = classifyOneSurface(sid, cfg, ws, surfHasher, mirrorHasher);
      digests[idx * 2] = out.digestHi;
      digests[idx * 2 + 1] = out.digestLo;
      mirrors[idx * 2] = out.mirrorHi;
      mirrors[idx * 2 + 1] = out.mirrorLo;

      const s = decodeSurfId(sid);
      const bOk = BigInt(out.nOk);
      const bBut = BigInt(out.nButterfly);
      const bCal = BigInt(out.nCalendar);
      totalOk += bOk;
      totalBut += bBut;
      totalCal += bCal;
      h2CalCells += BigInt(out.h2CalCells);

      const b1 = OFF_ETA_GAM + s.iEta * 5 + s.iGam;
      atlasOk[b1] += bOk; atlasBut[b1] += bBut; atlasCal[b1] += bCal;

      const b3 = OFF_RHO_GAM + s.iRho * 5 + s.iGam;
      atlasOk[b3] += bOk; atlasBut[b3] += bBut; atlasCal[b3] += bCal;

      const b4 = OFF_VVK + (s.iV0 * 5 + s.iVinf) * 4 + s.iKap;
      atlasOk[b4] += bOk; atlasBut[b4] += bBut; atlasCal[b4] += bCal;

      const gBase = OFF_GAM_TBIN + s.iGam * 60;
      for (let tb = 0; tb < 60; tb++) {
        if (out.tBinOk[tb] !== 0) atlasOk[gBase + tb] += BigInt(out.tBinOk[tb]);
        if (out.tBinBut[tb] !== 0) atlasBut[gBase + tb] += BigInt(out.tBinBut[tb]);
        if (out.tBinCal[tb] !== 0) atlasCal[gBase + tb] += BigInt(out.tBinCal[tb]);
      }

      h3Viol += out.h3Viol;
      h4Viol += out.h4Viol;
      h5aApp += out.h5aApplicable;
      h5aPass += out.h5aPass;
      h5bApp += out.h5bApplicable;
      h5bPass += out.h5bPass;
      h9SelfMis += out.h9SelfMirrorMis;
      c2Gt4NoBut += out.c2Gt4NoButRows;
      c2Gt4Tot += out.c2Gt4TotalRows;
      outOnly += out.arbOutsideGridOnlyRows;
      bndFixed += out.nBoundaryFixedTotal;
      if (out.maxA2WingErr > maxA2) maxA2 = out.maxA2WingErr;
      nf += out.nonFinite;
      bv += out.boundsViol;
      for (let k = 0; k < out.samples.length; k++) samples.push(out.samples[k]);
      for (let k = 0; k < out.bfRefs.length; k++) bfRefs.push(out.bfRefs[k]);
    }
    Atomics.add(counter, 1, end - start);
  }

  port.postMessage({
    atlasOk,
    atlasBut,
    atlasCal,
    totalOk,
    totalBut,
    totalCal,
    h2CalCells,
    h3Viol,
    h4Viol,
    h5aApp,
    h5aPass,
    h5bApp,
    h5bPass,
    h9SelfMis,
    c2Gt4NoBut,
    c2Gt4Tot,
    outOnly,
    bndFixed,
    maxA2,
    nf,
    bv,
    samples,
    bfRefs,
  });
} else if (job.kind === 'bruteforce') {
  const counter = new Int32Array(job.counterSab);
  const nRows = job.rowIds.length;
  const hasher = new Fnv1a64();
  const rows: Array<{ idx: number; res: ReturnType<typeof runBruteforceOneRow> }> = [];
  while (true) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= nRows) break;
    const res = runBruteforceOneRow(job.rowIds[idx], job.nk, job.a1Flags[idx] !== 0, hasher);
    rows.push({ idx, res });
    Atomics.add(counter, 1, 1);
  }
  port.postMessage({ rows });
} else if (job.kind === 'anchors_a3') {
  const counter = new Int32Array(job.counterSab);
  const nRows = job.rowIds.length;
  const cws = new ComplexWorkspace();
  let maxA3 = 0.0;
  let maxA4 = 0.0;
  let maxA6 = 0.0;
  let maxA10 = 0.0;
  let pointsCount = 0;
  let a6Count = 0;
  let nonFinite = 0;
  while (true) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= nRows) break;
    const r = evalAnchorsA3Row(job.rowIds[idx], job.nk, job.kStep, cws);
    if (r.maxA3 > maxA3) maxA3 = r.maxA3;
    if (r.maxA4 > maxA4) maxA4 = r.maxA4;
    if (r.maxA6 > maxA6) maxA6 = r.maxA6;
    if (r.maxA10 > maxA10) maxA10 = r.maxA10;
    pointsCount += r.pointsCount;
    a6Count += r.a6Count;
    nonFinite += r.nonFinite;
  }
  port.postMessage({ maxA3, maxA4, maxA6, maxA10, pointsCount, a6Count, nonFinite });
} else if (job.kind === 'anchors_a7') {
  const counter = new Int32Array(job.counterSab);
  const total = job.nkA7 * job.nwA7;
  let maxErr = 0.0;
  while (true) {
    const start = Atomics.add(counter, 0, job.chunkSize);
    if (start >= total) break;
    const end = start + job.chunkSize < total ? start + job.chunkSize : total;
    const e = evalA7PairRange(start, end, job.nkA7, job.nwA7, job.nSimp);
    if (e > maxErr) maxErr = e;
  }
  port.postMessage({ maxErr });
} else if (job.kind === 'pde') {
  const counter = new Int32Array(job.counterSab);
  const n = job.surfIds.length;
  const results: Array<{ idx: number; summary: ReturnType<typeof runPDEOneSurface> }> = [];
  while (true) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= n) break;
    results.push({ idx, summary: runPDEOneSurface(job.surfIds[idx]) });
  }
  port.postMessage({ results });
} else if (job.kind === 'noise') {
  const counter = new Int32Array(job.counterSab);
  const n = job.surfIds.length;
  const results: Array<{ idx: number; out: ReturnType<typeof runNoiseOneTask> }> = [];
  while (true) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= n) break;
    results.push({
      idx,
      out: runNoiseOneTask(job.surfIds[idx], job.ptIdxs[idx], job.seed, job.nStreams),
    });
  }
  port.postMessage({ results });
}
