// Parallel worker_threads orchestrator with SharedArrayBuffer + Atomics dynamic scheduling
// and canonical ID-ordered reduction (identical checksums for workers = 1, 2, 4, 8).

import { Worker } from 'node:worker_threads';
import { performance } from 'node:perf_hooks';
import { BruteforceRowResult } from './bruteforce.js';
import { RowClassifyWorkspace } from './classify.js';
import { ComplexWorkspace } from './complex_step.js';
import { PDESurfaceSummary } from './dupire_pde.js';
import { NoiseTaskOutput } from './noise_fd.js';
import { decodeSurfId } from './ssvi_ts.js';
import { Fnv1a64, combineDigestPairsBE } from './treehash.js';
import {
  A3RowEvalResult,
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

const WORKER_URL = new URL('./worker.js', import.meta.url);

export interface ClassifyStageResult {
  digestHi: number;
  digestLo: number;
  surfDigests: Uint32Array;
  atlasOk: BigInt64Array;
  atlasBut: BigInt64Array;
  atlasCal: BigInt64Array;
  totalOk: bigint;
  totalBut: bigint;
  totalCal: bigint;
  cellsClassified: bigint;
  rowsProcessed: number;
  surfacesProcessed: number;
  h2CalCells: bigint;
  h3Viol: number;
  h4Viol: number;
  h5aApp: number;
  h5aPass: number;
  h5bApp: number;
  h5bPass: number;
  h9PairMis: number;
  h9SelfMis: number;
  h9PairsChecked: number;
  h9SelfRowsChecked: number;
  c2Gt4NoButRows: number;
  c2Gt4TotalRows: number;
  arbOutsideGridOnlyRows: number;
  nBoundaryFixedTotal: number;
  maxA2WingErr: number;
  nonFinite: number;
  boundsViol: number;
  samples: SampleRowEntry[];
  bfRefs: BfClassifierRef[];
  elapsedSec: number;
}

export interface BruteforceStageResult {
  rows: BruteforceRowResult[];
  digestHi: number;
  digestLo: number;
  cellsEvaluated: bigint;
  maxA1Err: number;
  h2CalCellsBf: bigint;
  nonFinite: number;
  boundsViol: number;
  elapsedSec: number;
}

function spawnWorkers<T>(count: number, job: object, progressFn?: () => void): Promise<T[]> {
  return new Promise((resolve, reject) => {
    const out: T[] = [];
    let done = 0;
    let failed = false;
    const timer = progressFn ? setInterval(progressFn, 15000) : null;
    if (timer) timer.unref();

    for (let w = 0; w < count; w++) {
      const worker = new Worker(WORKER_URL, { workerData: job });
      worker.on('message', (msg: T) => {
        out.push(msg);
      });
      worker.on('error', (err) => {
        if (!failed) {
          failed = true;
          if (timer) clearInterval(timer);
          reject(err);
        }
      });
      worker.on('exit', (code) => {
        if (code !== 0 && !failed) {
          failed = true;
          if (timer) clearInterval(timer);
          reject(new Error(`Worker exited with code ${code}`));
          return;
        }
        done++;
        if (done === count && !failed) {
          if (timer) clearInterval(timer);
          resolve(out);
        }
      });
    }
  });
}

export async function runClassifyStage(
  surfIds: Int32Array,
  jList: number[],
  nk: number,
  fullMode: boolean,
  sampleStride: number,
  bfRowIds: number[],
  workers: number,
  logProgress: boolean,
  dumpCallback?: (lines: string[]) => void,
): Promise<ClassifyStageResult> {
  const t0 = performance.now();
  const nSurfs = surfIds.length;
  const nJ = jList.length;

  const atlasOk = new BigInt64Array(ATLAS_TOTAL_BUCKETS);
  const atlasBut = new BigInt64Array(ATLAS_TOTAL_BUCKETS);
  const atlasCal = new BigInt64Array(ATLAS_TOTAL_BUCKETS);
  const surfDigests = new Uint32Array(nSurfs * 2);
  const surfMirrors = new Uint32Array(nSurfs * 2);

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

  if (workers <= 1 || dumpCallback !== undefined) {
    const bfRowMap = new Map<number, number>();
    for (let i = 0; i < bfRowIds.length; i++) bfRowMap.set(bfRowIds[i], i);
    const cfg: ClassifyTaskConfig = { fullMode, nk, jList, sampleStride, bfRowMap };
    const ws = new RowClassifyWorkspace();
    const surfHasher = new Fnv1a64();
    const mirrorHasher = new Fnv1a64();

    for (let idx = 0; idx < nSurfs; idx++) {
      const sid = surfIds[idx];
      const dumpBuf = dumpCallback ? [] : undefined;
      const out = classifyOneSurface(sid, cfg, ws, surfHasher, mirrorHasher, dumpBuf);
      if (dumpCallback && dumpBuf) dumpCallback(dumpBuf);

      surfDigests[idx * 2] = out.digestHi;
      surfDigests[idx * 2 + 1] = out.digestLo;
      surfMirrors[idx * 2] = out.mirrorHi;
      surfMirrors[idx * 2 + 1] = out.mirrorLo;

      const s = decodeSurfId(sid);
      const bOk = BigInt(out.nOk);
      const bBut = BigInt(out.nButterfly);
      const bCal = BigInt(out.nCalendar);
      totalOk += bOk; totalBut += bBut; totalCal += bCal;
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
  } else {
    const counterSab = new SharedArrayBuffer(8);
    const digestSab = new SharedArrayBuffer(nSurfs * 8);
    const mirrorSab = new SharedArrayBuffer(nSurfs * 8);
    const counterView = new Int32Array(counterSab);
    const chunkSize = fullMode ? 50 : 5;
    let lastLogged = 0;

    interface WorkerClassifyReply {
      atlasOk: BigInt64Array;
      atlasBut: BigInt64Array;
      atlasCal: BigInt64Array;
      totalOk: bigint;
      totalBut: bigint;
      totalCal: bigint;
      h2CalCells: bigint;
      h3Viol: number;
      h4Viol: number;
      h5aApp: number;
      h5aPass: number;
      h5bApp: number;
      h5bPass: number;
      h9SelfMis: number;
      c2Gt4NoBut: number;
      c2Gt4Tot: number;
      outOnly: number;
      bndFixed: number;
      maxA2: number;
      nf: number;
      bv: number;
      samples: SampleRowEntry[];
      bfRefs: BfClassifierRef[];
    }

    const replies = await spawnWorkers<WorkerClassifyReply>(
      Math.min(workers, nSurfs),
      {
        kind: 'classify',
        counterSab,
        digestSab,
        mirrorSab,
        surfIds,
        jList,
        nk,
        fullMode,
        sampleStride,
        bfRowIds,
        chunkSize,
      },
      logProgress
        ? () => {
            const done = Atomics.load(counterView, 1);
            if (done > lastLogged) {
              lastLogged = done;
              const dt = ((performance.now() - t0) / 1000).toFixed(1);
              console.log(`[stage_a1_classify] ${done}/${nSurfs} surfaces (${dt}s)`);
            }
          }
        : undefined,
    );

    surfDigests.set(new Uint32Array(digestSab));
    surfMirrors.set(new Uint32Array(mirrorSab));

    for (const r of replies) {
      totalOk += r.totalOk;
      totalBut += r.totalBut;
      totalCal += r.totalCal;
      h2CalCells += r.h2CalCells;
      for (let b = 0; b < ATLAS_TOTAL_BUCKETS; b++) {
        atlasOk[b] += r.atlasOk[b];
        atlasBut[b] += r.atlasBut[b];
        atlasCal[b] += r.atlasCal[b];
      }
      h3Viol += r.h3Viol;
      h4Viol += r.h4Viol;
      h5aApp += r.h5aApp;
      h5aPass += r.h5aPass;
      h5bApp += r.h5bApp;
      h5bPass += r.h5bPass;
      h9SelfMis += r.h9SelfMis;
      c2Gt4NoBut += r.c2Gt4NoBut;
      c2Gt4Tot += r.c2Gt4Tot;
      outOnly += r.outOnly;
      bndFixed += r.bndFixed;
      if (r.maxA2 > maxA2) maxA2 = r.maxA2;
      nf += r.nf;
      bv += r.bv;
      for (let k = 0; k < r.samples.length; k++) samples.push(r.samples[k]);
      for (let k = 0; k < r.bfRefs.length; k++) bfRefs.push(r.bfRefs[k]);
    }
  }

  // Canonical sort by ID so digest, samples, and bfRefs are order-independent!
  samples.sort((a, b) => a.rowId - b.rowId);
  bfRefs.sort((a, b) => a.bfIdx - b.bfIdx);

  // Build canonical surface-ID-sorted digest (even if surfIds was passed in shuffled PLB_ORDER).
  const orderIdx = new Int32Array(nSurfs);
  for (let i = 0; i < nSurfs; i++) orderIdx[i] = i;
  orderIdx.sort((a, b) => surfIds[a] - surfIds[b]);
  const orderedDigests = new Uint32Array(nSurfs * 2);
  const surfIdToSlot = new Map<number, number>();
  for (let pos = 0; pos < nSurfs; pos++) {
    const orig = orderIdx[pos];
    orderedDigests[pos * 2] = surfDigests[orig * 2];
    orderedDigests[pos * 2 + 1] = surfDigests[orig * 2 + 1];
    surfIdToSlot.set(surfIds[orig], orig);
  }
  const [digestHi, digestLo] = combineDigestPairsBE(orderedDigests, nSurfs);

  // H9 PLB_MIRROR check across all distinct mirror pairs (..., iRho) <-> (..., 14 - iRho).
  let h9PairMis = 0;
  let h9PairsChecked = 0;
  let h9SelfRowsChecked = 0;
  for (let pos = 0; pos < nSurfs; pos++) {
    const orig = orderIdx[pos];
    const sid = surfIds[orig];
    const iRho = sid % 15;
    if (iRho < 7) {
      const mSid = sid - iRho + (14 - iRho);
      const mOrig = surfIdToSlot.get(mSid);
      if (mOrig !== undefined) {
        h9PairsChecked += nJ;
        if (
          surfMirrors[orig * 2] !== surfMirrors[mOrig * 2] ||
          surfMirrors[orig * 2 + 1] !== surfMirrors[mOrig * 2 + 1]
        ) {
          h9PairMis += nJ;
        }
      }
    } else if (iRho === 7) {
      h9SelfRowsChecked += nJ;
    }
  }

  const elapsedSec = (performance.now() - t0) / 1000.0;
  if (logProgress) {
    console.log(`[stage_a1_classify] DONE ${nSurfs}/${nSurfs} surfaces (${elapsedSec.toFixed(2)}s)`);
  }

  return {
    digestHi,
    digestLo,
    surfDigests: orderedDigests,
    atlasOk,
    atlasBut,
    atlasCal,
    totalOk,
    totalBut,
    totalCal,
    cellsClassified: totalOk + totalBut + totalCal,
    rowsProcessed: nSurfs * nJ,
    surfacesProcessed: nSurfs,
    h2CalCells,
    h3Viol,
    h4Viol,
    h5aApp,
    h5aPass,
    h5bApp,
    h5bPass,
    h9PairMis,
    h9SelfMis,
    h9PairsChecked,
    h9SelfRowsChecked,
    c2Gt4NoButRows: c2Gt4NoBut,
    c2Gt4TotalRows: c2Gt4Tot,
    arbOutsideGridOnlyRows: outOnly,
    nBoundaryFixedTotal: bndFixed,
    maxA2WingErr: maxA2,
    nonFinite: nf,
    boundsViol: bv,
    samples,
    bfRefs,
    elapsedSec,
  };
}

export async function runBruteforceStage(
  rowIds: Int32Array,
  a1Flags: Uint8Array,
  nk: number,
  workers: number,
  logProgress: boolean,
): Promise<BruteforceStageResult> {
  const t0 = performance.now();
  const nRows = rowIds.length;
  const rows: BruteforceRowResult[] = new Array(nRows);

  if (workers <= 1) {
    const hasher = new Fnv1a64();
    for (let idx = 0; idx < nRows; idx++) {
      rows[idx] = runBruteforceOneRow(rowIds[idx], nk, a1Flags[idx] !== 0, hasher);
    }
  } else {
    const counterSab = new SharedArrayBuffer(8);
    const counterView = new Int32Array(counterSab);
    let lastLogged = 0;
    const replies = await spawnWorkers<{ rows: Array<{ idx: number; res: BruteforceRowResult }> }>(
      Math.min(workers, nRows),
      { kind: 'bruteforce', counterSab, rowIds, a1Flags, nk },
      logProgress
        ? () => {
            const done = Atomics.load(counterView, 1);
            if (done > lastLogged) {
              lastLogged = done;
              const dt = ((performance.now() - t0) / 1000).toFixed(1);
              console.log(`[stage_a2_bruteforce] ${done}/${nRows} rows (${dt}s)`);
            }
          }
        : undefined,
    );
    for (const rep of replies) {
      for (const item of rep.rows) {
        rows[item.idx] = item.res;
      }
    }
  }

  const pairBuf = new Uint32Array(nRows * 2);
  let cellsEvaluated = 0n;
  let maxA1Err = 0.0;
  let h2CalCellsBf = 0n;
  let nf = 0;
  let bv = 0;

  for (let i = 0; i < nRows; i++) {
    const r = rows[i];
    pairBuf[i * 2] = r.digestHi;
    pairBuf[i * 2 + 1] = r.digestLo;
    cellsEvaluated += BigInt(r.nOk + r.nButterfly + r.nCalendar);
    h2CalCellsBf += BigInt(r.nCalendar);
    if (r.maxA1Err > maxA1Err) maxA1Err = r.maxA1Err;
    nf += r.nonFinite;
    bv += r.boundsViol;
  }
  const [digestHi, digestLo] = combineDigestPairsBE(pairBuf, nRows);
  const elapsedSec = (performance.now() - t0) / 1000.0;
  if (logProgress) {
    console.log(`[stage_a2_bruteforce] DONE ${nRows}/${nRows} rows (${elapsedSec.toFixed(2)}s)`);
  }

  return {
    rows,
    digestHi,
    digestLo,
    cellsEvaluated,
    maxA1Err,
    h2CalCellsBf,
    nonFinite: nf,
    boundsViol: bv,
    elapsedSec,
  };
}

export async function runAnchorsA3Stage(
  rowIds: Int32Array,
  nk: number,
  kStep: number,
  workers: number,
): Promise<A3RowEvalResult> {
  if (workers <= 1 || rowIds.length <= 1) {
    const cws = new ComplexWorkspace();
    let maxA3 = 0.0, maxA4 = 0.0, maxA6 = 0.0, maxA10 = 0.0;
    let pointsCount = 0, a6Count = 0, nonFinite = 0;
    for (let i = 0; i < rowIds.length; i++) {
      const r = evalAnchorsA3Row(rowIds[i], nk, kStep, cws);
      if (r.maxA3 > maxA3) maxA3 = r.maxA3;
      if (r.maxA4 > maxA4) maxA4 = r.maxA4;
      if (r.maxA6 > maxA6) maxA6 = r.maxA6;
      if (r.maxA10 > maxA10) maxA10 = r.maxA10;
      pointsCount += r.pointsCount;
      a6Count += r.a6Count;
      nonFinite += r.nonFinite;
    }
    return { maxA3, maxA4, maxA6, maxA10, pointsCount, a6Count, nonFinite };
  }
  const counterSab = new SharedArrayBuffer(4);
  const replies = await spawnWorkers<A3RowEvalResult>(
    Math.min(workers, rowIds.length),
    { kind: 'anchors_a3', counterSab, rowIds, nk, kStep },
  );
  let maxA3 = 0.0, maxA4 = 0.0, maxA6 = 0.0, maxA10 = 0.0;
  let pointsCount = 0, a6Count = 0, nonFinite = 0;
  for (const r of replies) {
    if (r.maxA3 > maxA3) maxA3 = r.maxA3;
    if (r.maxA4 > maxA4) maxA4 = r.maxA4;
    if (r.maxA6 > maxA6) maxA6 = r.maxA6;
    if (r.maxA10 > maxA10) maxA10 = r.maxA10;
    pointsCount += r.pointsCount;
    a6Count += r.a6Count;
    nonFinite += r.nonFinite;
  }
  return { maxA3, maxA4, maxA6, maxA10, pointsCount, a6Count, nonFinite };
}

export async function runAnchorA7Stage(
  nkA7: number,
  nwA7: number,
  nSimp: number,
  workers: number,
): Promise<number> {
  const total = nkA7 * nwA7;
  if (workers <= 1) {
    return evalA7PairRange(0, total, nkA7, nwA7, nSimp);
  }
  const counterSab = new SharedArrayBuffer(4);
  const chunkSize = Math.max(10, Math.floor(total / (workers * 16)));
  const replies = await spawnWorkers<{ maxErr: number }>(
    Math.min(workers, total),
    { kind: 'anchors_a7', counterSab, nkA7, nwA7, nSimp, chunkSize },
  );
  let maxErr = 0.0;
  for (const r of replies) if (r.maxErr > maxErr) maxErr = r.maxErr;
  return maxErr;
}

export async function runPDEStage(
  surfIds: Int32Array,
  workers: number,
): Promise<PDESurfaceSummary[]> {
  const n = surfIds.length;
  const out: PDESurfaceSummary[] = new Array(n);
  if (workers <= 1 || n <= 1) {
    for (let i = 0; i < n; i++) out[i] = runPDEOneSurface(surfIds[i]);
    return out;
  }
  const counterSab = new SharedArrayBuffer(4);
  const replies = await spawnWorkers<{ results: Array<{ idx: number; summary: PDESurfaceSummary }> }>(
    Math.min(workers, n),
    { kind: 'pde', counterSab, surfIds },
  );
  for (const rep of replies) {
    for (const item of rep.results) out[item.idx] = item.summary;
  }
  return out;
}

export async function runNoiseStage(
  surfIds: Int32Array,
  ptIdxs: Int32Array,
  seed: number,
  nStreams: number,
  workers: number,
): Promise<NoiseTaskOutput[]> {
  const n = surfIds.length;
  const out: NoiseTaskOutput[] = new Array(n);
  if (workers <= 1 || n <= 1) {
    for (let i = 0; i < n; i++) out[i] = runNoiseOneTask(surfIds[i], ptIdxs[i], seed, nStreams);
    return out;
  }
  const counterSab = new SharedArrayBuffer(4);
  const replies = await spawnWorkers<{ results: Array<{ idx: number; out: NoiseTaskOutput }> }>(
    Math.min(workers, n),
    { kind: 'noise', counterSab, surfIds, ptIdxs, seed, nStreams },
  );
  for (const rep of replies) {
    for (const item of rep.results) out[item.idx] = item.out;
  }
  return out;
}
