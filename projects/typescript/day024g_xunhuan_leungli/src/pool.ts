// Parallel worker_threads coordinator with SharedArrayBuffer + Atomics dynamic load balancing
// and deterministic ID-ordered reduction (worker parity 1/2/4/8, QNT-10, TS-06).
import { Worker } from 'node:worker_threads';
import { performance } from 'node:perf_hooks';
import {
  ClassRecord,
  FULL_CLASSES,
  FULL_NC,
  FULL_NT,
  FULL_NS,
  decodeBlockId,
  decodeRowId,
} from './threshold.js';
import { ClassChunkSummary, SampleRowRecord } from './classify.js';
import { BruteforceRowResult } from './bruteforce.js';
import { McJobResult, LcpJobResult, buildLayerCMcJobs } from './worker_tasks.js';
import { LayerBResult, ThresholdLcpResult, olsSlope, LCP_DZS } from './lcp.js';
import { Fnv1a64, combineDigestsBE, digestPairToHex, doubleToHexBE } from './treehash.js';
import { Xoshiro256PP, deriveStreamSeed } from './rng.js';

const WORKER_URL = new URL('./worker.js', import.meta.url);
const TWO32_BIG = 4294967296n;

function runWorkerPool<T>(
  workers: number,
  totalItems: number,
  makePayload: (counterBuf: SharedArrayBuffer) => Record<string, unknown>,
  progressLabel?: string
): Promise<T[]> {
  const counterBuf = new SharedArrayBuffer(4);
  const counterView = new Int32Array(counterBuf);
  const nW = Math.max(1, Math.min(workers, totalItems));
  const payload = makePayload(counterBuf);

  return new Promise<T[]>((resolve, reject) => {
    const out: T[] = [];
    let finished = 0;
    let failed = false;
    const t0 = performance.now();

    let timer: NodeJS.Timeout | null = null;
    if (progressLabel) {
      timer = setInterval(() => {
        const cur = Math.min(totalItems, Atomics.load(counterView, 0));
        const el = ((performance.now() - t0) / 1000.0).toFixed(1);
        process.stderr.write(`[${progressLabel}] ${cur}/${totalItems} (${el}s)\n`);
      }, 15000);
      timer.unref();
    }

    for (let w = 0; w < nW; w++) {
      const wk = new Worker(WORKER_URL, { workerData: payload });
      wk.on('message', (msg: T) => {
        out.push(msg);
      });
      wk.on('error', (err) => {
        if (!failed) {
          failed = true;
          if (timer) clearInterval(timer);
          reject(err);
        }
      });
      wk.on('exit', (code) => {
        if (code !== 0 && !failed) {
          failed = true;
          if (timer) clearInterval(timer);
          reject(new Error(`Worker exited with code ${code}`));
          return;
        }
        finished++;
        if (finished === nW && !failed) {
          if (timer) clearInterval(timer);
          if (progressLabel) {
            const el = ((performance.now() - t0) / 1000.0).toFixed(2);
            process.stderr.write(`[${progressLabel}] DONE ${totalItems}/${totalItems} (${el}s)\n`);
          }
          resolve(out);
        }
      });
    }
  });
}

export interface ClassStageResult {
  classes: ClassRecord[]; // sorted by classId
  zStarBuf: SharedArrayBuffer;
  zStarTable: Float64Array; // length FULL_CLASSES (22,500), indexed by classId
  classDigestHi: number;
  classDigestLo: number;
  classDigestHex: string;
  a1MaxOdeResid: number;
  a2MaxThreshErr: number;
  a3MaxRk45RelErr: number;
  a4MaxGoldenDiff: number;
  h3Violations: number;
  h4PassSeries: number;
  h4TotalSeries: number;
  h6Violations: number;
  minZStar: number;
  maxZStar: number;
  elapsedSec: number;
}

export async function runClassStage(
  kIndices: Int32Array,
  cIndices: Int32Array,
  fullMode: boolean,
  workers: number,
  logProgress: boolean
): Promise<ClassStageResult> {
  const t0 = performance.now();
  const batches = await runWorkerPool<{ results: { idx: number; records: ClassRecord[] }[] }>(
    workers,
    kIndices.length,
    (counterBuf) => ({
      taskKind: 'solve_classes',
      counterBuf,
      totalItems: kIndices.length,
      kIndices,
      cIndices,
      fullMode,
    }),
    logProgress ? 'stage_classes' : undefined
  );

  const strips: ClassRecord[][] = new Array(kIndices.length);
  for (const b of batches) {
    for (const item of b.results) {
      strips[item.idx] = item.records;
    }
  }

  const classes: ClassRecord[] = [];
  const zStarBuf = new SharedArrayBuffer(FULL_CLASSES * 8);
  const zStarTable = new Float64Array(zStarBuf);
  const hClass = new Fnv1a64();

  let a1MaxOdeResid = 0.0;
  let a2MaxThreshErr = 0.0;
  let a3MaxRk45RelErr = 0.0;
  let a4MaxGoldenDiff = 0.0;
  let h3Violations = 0;
  let h6Violations = 0;
  let minZStar = Number.POSITIVE_INFINITY;
  let maxZStar = Number.NEGATIVE_INFINITY;

  const nK = kIndices.length;
  const nC = cIndices.length;

  for (let ki = 0; ki < nK; ki++) {
    const strip = strips[ki];
    let prevZ = Number.NEGATIVE_INFINITY;
    for (let ci = 0; ci < nC; ci++) {
      const rec = strip[ci];
      classes.push(rec);
      zStarTable[rec.classId] = rec.zStar;

      if (rec.odeResidMax > a1MaxOdeResid) a1MaxOdeResid = rec.odeResidMax;
      if (rec.a2Err > a2MaxThreshErr) a2MaxThreshErr = rec.a2Err;
      if (rec.a3RelErr >= 0 && rec.a3RelErr > a3MaxRk45RelErr) a3MaxRk45RelErr = rec.a3RelErr;
      if (rec.goldenDiff > a4MaxGoldenDiff) a4MaxGoldenDiff = rec.goldenDiff;
      h6Violations += rec.h6Viol;
      if (rec.zStar < minZStar) minZStar = rec.zStar;
      if (rec.zStar > maxZStar) maxZStar = rec.zStar;

      // H3: z* strictly increasing in cHat for each fixed kappa
      if (ci > 0 && !(rec.zStar > prevZ)) h3Violations++;
      prevZ = rec.zStar;

      // Canonical class record digest
      hClass.updateAscii(
        `${rec.classId},${doubleToHexBE(rec.zStar)},${doubleToHexBE(rec.fStarScaled)},${doubleToHexBE(rec.f1StarScaled)},${doubleToHexBE(rec.f2StarScaled)}\n`
      );
    }
  }

  // H4: z* decreasing in kappa for each fixed cHat
  let h4PassSeries = 0;
  for (let ci = 0; ci < nC; ci++) {
    let ok = true;
    for (let ki = 1; ki < nK; ki++) {
      if (!(strips[ki][ci].zStar < strips[ki - 1][ci].zStar)) {
        ok = false;
        break;
      }
    }
    if (ok) h4PassSeries++;
  }

  return {
    classes,
    zStarBuf,
    zStarTable,
    classDigestHi: hClass.hi,
    classDigestLo: hClass.lo,
    classDigestHex: hClass.digestHex(),
    a1MaxOdeResid,
    a2MaxThreshErr,
    a3MaxRk45RelErr,
    a4MaxGoldenDiff,
    h3Violations,
    h4PassSeries,
    h4TotalSeries: nC,
    h6Violations,
    minZStar,
    maxZStar,
    elapsedSec: (performance.now() - t0) / 1000.0,
  };
}

export interface AtlasKappaChatRow {
  ik: number;
  ic: number;
  rowCount: number;
  outsideCount: number;
  nSell: bigint;
  nHold: bigint;
  zStar: number;
}

export interface AtlasKappaSRow {
  ik: number;
  is: number;
  rowCount: number;
  outsideCount: number;
  nSell: bigint;
  nHold: bigint;
}

export interface ClassifyStageResult {
  cellsClassified: bigint;
  totalSellCells: bigint;
  totalHoldCells: bigint;
  rowsProcessed: number;
  outsideRows: number;
  boundaryFixedTotal: number;
  nonFiniteCount: number;
  badPhysCount: number;
  h8BlocksChecked: number;
  h8BlocksPass: number;
  h9Checked: number;
  h9Mismatch: number;
  layerADigestHi: number;
  layerADigestLo: number;
  layerADigestHex: string;
  blockDigestsBuf: SharedArrayBuffer; // retained briefly for A9 PLB_ORDER check
  atlasKappaChat: AtlasKappaChatRow[];
  atlasKappaS: AtlasKappaSRow[];
  sampleRows: SampleRowRecord[];
  elapsedSec: number;
}

export async function runClassifyStage(
  classes: ClassRecord[],
  zStarBuf: SharedArrayBuffer,
  kIndices: Int32Array,
  tIndices: Int32Array,
  sIndices: Int32Array,
  nX: number,
  fullMode: boolean,
  workers: number,
  logProgress: boolean
): Promise<ClassifyStageResult> {
  const t0 = performance.now();
  const nClasses = classes.length;
  const nT = tIndices.length;
  const nS = sIndices.length;
  const nK = kIndices.length;
  const totalBlocks = fullMode ? FULL_CLASSES * FULL_NT : nClasses * nT;

  // Shared buffer for block digests: 33,750,000 * 8 B = 270 MB shared once across all workers
  const blockDigestsBuf = new SharedArrayBuffer(totalBlocks * 8);
  const blockDigests = new Uint32Array(blockDigestsBuf);

  const classIds = new Int32Array(nClasses);
  const classIks = new Int32Array(nClasses);
  const classIcs = new Int32Array(nClasses);
  for (let i = 0; i < nClasses; i++) {
    classIds[i] = classes[i].classId;
    classIks[i] = classes[i].ik;
    classIcs[i] = classes[i].ic;
  }

  const workerOuts = await runWorkerPool<{
    summaries: ClassChunkSummary[];
    ksSellHi: Float64Array;
    ksSellLo: Float64Array;
    ksOutCnt: Float64Array;
  }>(
    workers,
    nClasses,
    (counterBuf) => ({
      taskKind: 'classify_classes',
      counterBuf,
      totalItems: nClasses,
      classIds,
      classIks,
      classIcs,
      kIndices,
      tIndices,
      sIndices,
      nX,
      fullMode,
      zStarBuf,
      blockDigestsBuf,
    }),
    logProgress ? 'stage_a1_classify' : undefined
  );

  // Merge summaries in deterministic classId order
  const sumByCid = new Map<number, ClassChunkSummary>();
  const ksSellBig = new Array<bigint>(nK * nS).fill(0n);
  const ksOutTot = new Float64Array(nK * nS);

  for (const wo of workerOuts) {
    for (const s of wo.summaries) {
      sumByCid.set(s.classId, s);
    }
    for (let idx = 0; idx < nK * nS; idx++) {
      const sellBig = BigInt(wo.ksSellHi[idx]) * TWO32_BIG + BigInt(wo.ksSellLo[idx]);
      ksSellBig[idx] += sellBig;
      ksOutTot[idx] += wo.ksOutCnt[idx];
    }
  }

  let totalSellCells = 0n;
  let totalHoldCells = 0n;
  let outsideRows = 0;
  let boundaryFixedTotal = 0;
  let nonFiniteCount = 0;
  let badPhysCount = 0;
  let h8BlocksChecked = 0;
  let h8BlocksPass = 0;
  let h9Checked = 0;
  let h9Mismatch = 0;
  const atlasKappaChat: AtlasKappaChatRow[] = [];
  const sampleRows: SampleRowRecord[] = [];
  const rowsPerClass = nT * nS;

  for (let i = 0; i < nClasses; i++) {
    const cls = classes[i];
    const sum = sumByCid.get(cls.classId)!;
    const nSellBig = BigInt(sum.classSellHi) * TWO32_BIG + BigInt(sum.classSellLo);
    const nHoldBig = BigInt(sum.classHoldHi) * TWO32_BIG + BigInt(sum.classHoldLo);
    totalSellCells += nSellBig;
    totalHoldCells += nHoldBig;
    outsideRows += sum.outsideRows;
    boundaryFixedTotal += sum.boundaryFixedTotal;
    nonFiniteCount += sum.nonFiniteCount;
    badPhysCount += sum.badPhysCount;
    h8BlocksChecked += sum.h8BlocksChecked;
    h8BlocksPass += sum.h8BlocksPass;
    h9Checked += sum.h9Checked;
    h9Mismatch += sum.h9Mismatch;

    atlasKappaChat.push({
      ik: cls.ik,
      ic: cls.ic,
      rowCount: rowsPerClass,
      outsideCount: sum.outsideRows,
      nSell: nSellBig,
      nHold: nHoldBig,
      zStar: cls.zStar,
    });
    for (const sr of sum.samples) sampleRows.push(sr);
  }

  sampleRows.sort((a, b) => a.rowId - b.rowId);

  const nCPerK = Math.round(nClasses / nK);
  const rowsPerKS = nCPerK * nT;
  const cellsPerKS = BigInt(rowsPerKS) * BigInt(nX);
  const atlasKappaS: AtlasKappaSRow[] = [];
  for (let ki = 0; ki < nK; ki++) {
    for (let si = 0; si < nS; si++) {
      const idx = ki * nS + si;
      const nSell = ksSellBig[idx];
      atlasKappaS.push({
        ik: kIndices[ki],
        is: sIndices[si],
        rowCount: rowsPerKS,
        outsideCount: ksOutTot[idx],
        nSell,
        nHold: cellsPerKS - nSell,
      });
    }
  }

  // Stream all block digests in strict block_id order through FNV-1a 64-bit
  const [laHi, laLo] = combineDigestsBE(blockDigests, totalBlocks);

  return {
    cellsClassified: totalSellCells + totalHoldCells,
    totalSellCells,
    totalHoldCells,
    rowsProcessed: nClasses * rowsPerClass,
    outsideRows,
    boundaryFixedTotal,
    nonFiniteCount,
    badPhysCount,
    h8BlocksChecked,
    h8BlocksPass,
    h9Checked,
    h9Mismatch,
    layerADigestHi: laHi,
    layerADigestLo: laLo,
    layerADigestHex: digestPairToHex(laHi, laLo),
    blockDigestsBuf,
    atlasKappaChat,
    atlasKappaS,
    sampleRows,
    elapsedSec: (performance.now() - t0) / 1000.0,
  };
}

export interface BruteforceStageResult {
  rows: BruteforceRowResult[];
  cellsEvaluated: bigint;
  h1FailedWindows: number;
  h2DomViolations: number;
  totalDiffCells: number;
  h7WindowsWithBStar: number;
  h7MisclassPassWindows: number;
  h7FuzzyCountPassWindows: number;
  totalFuzzyCount: bigint;
  totalFuzzyMisclass: bigint;
  totalFuzzyMisclassLeft: bigint;
  bruteforceDigestHi: number;
  bruteforceDigestLo: number;
  bruteforceDigestHex: string;
  elapsedSec: number;
}

export async function runBruteforceStage(
  bfRowIds: number[],
  classes: ClassRecord[],
  nX: number,
  winLen: number,
  seed: number,
  workers: number,
  logProgress: boolean
): Promise<BruteforceStageResult> {
  const t0 = performance.now();
  const neededClassIds = new Set<number>();
  for (const rid of bfRowIds) {
    const { ik, ic } = decodeRowId(rid);
    neededClassIds.add(ik * FULL_NC + ic);
  }
  const classRecordsById: Record<number, ClassRecord> = {};
  for (const cls of classes) {
    if (neededClassIds.has(cls.classId)) classRecordsById[cls.classId] = cls;
  }

  const bfArr = Float64Array.from(bfRowIds);
  const batches = await runWorkerPool<{ results: { idx: number; res: BruteforceRowResult }[] }>(
    workers,
    bfRowIds.length,
    (counterBuf) => ({
      taskKind: 'bruteforce',
      counterBuf,
      totalItems: bfRowIds.length,
      bfRowIds: bfArr,
      classRecordsById,
      nX,
      winLen,
      seed,
    }),
    logProgress ? 'stage_a2_bruteforce' : undefined
  );

  const rows: BruteforceRowResult[] = new Array(bfRowIds.length);
  for (const b of batches) {
    for (const item of b.results) rows[item.idx] = item.res;
  }

  let cellsEvaluated = 0n;
  let h1FailedWindows = 0;
  let h2DomViolations = 0;
  let totalDiffCells = 0;
  let h7WindowsWithBStar = 0;
  let h7MisclassPassWindows = 0;
  let h7FuzzyCountPassWindows = 0;
  let totalFuzzyCount = 0n;
  let totalFuzzyMisclass = 0n;
  let totalFuzzyMisclassLeft = 0n;
  const hBf = new Fnv1a64();

  for (const r of rows) {
    cellsEvaluated += BigInt(r.winLen);
    if (r.h1Pass === 0) h1FailedWindows++;
    h2DomViolations += r.domViol;
    totalDiffCells += r.diffCells;
    totalFuzzyCount += BigInt(r.fuzzyCount);
    totalFuzzyMisclass += BigInt(r.fuzzyMisclass);
    totalFuzzyMisclassLeft += BigInt(r.fuzzyMisclassLeft);
    if (r.hasBStar === 1 && r.fuzzyPred > 0.0) {
      h7WindowsWithBStar++;
      const ratioMis = r.fuzzyMisclass / r.fuzzyPred;
      if (ratioMis >= 1.0 / 3.0 && ratioMis <= 3.0) h7MisclassPassWindows++;
      const ratioCnt = r.fuzzyCount / r.fuzzyPred;
      if (ratioCnt >= 1.0 / 3.0 && ratioCnt <= 3.0) h7FuzzyCountPassWindows++;
    }
    hBf.updateAscii(
      `${r.rowId},${r.i0},${r.nSellBf},${r.nSellCls},${r.domViol},${r.fuzzyCount},${r.fuzzyMisclass},${doubleToHexBE(r.bStar)}\n`
    );
  }

  return {
    rows,
    cellsEvaluated,
    h1FailedWindows,
    h2DomViolations,
    totalDiffCells,
    h7WindowsWithBStar,
    h7MisclassPassWindows,
    h7FuzzyCountPassWindows,
    totalFuzzyCount,
    totalFuzzyMisclass,
    totalFuzzyMisclassLeft,
    bruteforceDigestHi: hBf.hi,
    bruteforceDigestLo: hBf.lo,
    bruteforceDigestHex: hBf.digestHex(),
    elapsedSec: (performance.now() - t0) / 1000.0,
  };
}

export async function runLayerBStage(
  s12Classes: ClassRecord[],
  workers: number
): Promise<{ layerB: LayerBResult; layerBDigestHi: number; layerBDigestLo: number; layerBDigestHex: string; elapsedSec: number }> {
  const t0 = performance.now();
  const totalJobs = s12Classes.length * LCP_DZS.length;
  const batches = await runWorkerPool<{ results: LcpJobResult[] }>(
    workers,
    totalJobs,
    (counterBuf) => ({
      taskKind: 'lcp_jobs',
      counterBuf,
      totalItems: totalJobs,
      s12Classes,
    })
  );

  const grid: ThresholdLcpResult[][] = Array.from({ length: s12Classes.length }, () => new Array(LCP_DZS.length));
  for (const b of batches) {
    for (const item of b.results) {
      grid[item.s12Idx][item.dzIdx] = item.res;
    }
  }

  const rows: ThresholdLcpResult[] = [];
  const h5Slopes: number[] = [];
  let maxA5GridErr = 0.0;
  let h5PassCount = 0;
  const hB = new Fnv1a64();

  for (let ci = 0; ci < s12Classes.length; ci++) {
    const logDz: number[] = [];
    const logErr: number[] = [];
    for (let di = 0; di < LCP_DZS.length; di++) {
      const r = grid[ci][di];
      rows.push(r);
      logDz.push(Math.log(r.dz));
      logErr.push(Math.log(Math.max(r.absErr, 1e-16)));
      if (di === LCP_DZS.length - 1 && r.gridCellErr > maxA5GridErr) {
        maxA5GridErr = r.gridCellErr;
      }
      hB.updateAscii(
        `${r.classId},${r.dz},${doubleToHexBE(r.zNum)},${doubleToHexBE(r.zRaw)},${doubleToHexBE(r.absErr)}\n`
      );
    }
    const slope = olsSlope(logDz, logErr);
    h5Slopes.push(slope);
    if (slope >= 0.8 && slope <= 2.2) h5PassCount++;
  }

  return {
    layerB: { rows, maxA5GridErr, h5PassCount, h5Slopes },
    layerBDigestHi: hB.hi,
    layerBDigestLo: hB.lo,
    layerBDigestHex: hB.digestHex(),
    elapsedSec: (performance.now() - t0) / 1000.0,
  };
}

export interface McStageResult {
  results: McJobResult[];
  maxA6AbsZ: number;
  h10PassCount: number;
  h10Slopes: number[];
  minSe: number;
  totalTruncCount: number;
  maxTruncBiasBound: number;
  maxDiscreteMonitoringBias: number;
  layerCDigestHi: number;
  layerCDigestLo: number;
  layerCDigestHex: string;
  elapsedSec: number;
}

export async function runLayerCMcStage(
  s12Classes: ClassRecord[],
  fullMode: boolean,
  seed: number,
  workers: number,
  logProgress: boolean
): Promise<McStageResult> {
  const t0 = performance.now();
  const jobs = buildLayerCMcJobs(s12Classes, fullMode);
  const batches = await runWorkerPool<{ results: McJobResult[] }>(
    workers,
    jobs.length,
    (counterBuf) => ({
      taskKind: 'mc_jobs',
      counterBuf,
      totalItems: jobs.length,
      mcJobs: jobs,
      s12Classes,
      seed,
    }),
    logProgress ? 'stage_c_mc' : undefined
  );

  const results: McJobResult[] = new Array(jobs.length);
  for (const b of batches) {
    for (const item of b.results) results[item.job.jobIdx] = item;
  }

  let maxA6AbsZ = 0.0;
  let minSe = Number.POSITIVE_INFINITY;
  let totalTruncCount = 0;
  let maxTruncBiasBound = 0.0;
  let maxDiscreteMonitoringBias = 0.0;
  const hC = new Fnv1a64();

  // Group convergence means per (s12Idx, sizeIdx) for H10 slope
  const convMeans: number[][][] = Array.from({ length: s12Classes.length }, () => [[], [], []]);
  const convSizes: number[][] = Array.from({ length: s12Classes.length }, () => [0, 0, 0]);

  for (const r of results) {
    const st = r.stats;
    if (st.mcSe < minSe) minSe = st.mcSe;
    totalTruncCount += st.truncCount;
    if (st.truncBiasBound > maxTruncBiasBound) maxTruncBiasBound = st.truncBiasBound;
    if (Math.abs(st.discreteMonitoringBias) > maxDiscreteMonitoringBias) {
      maxDiscreteMonitoringBias = Math.abs(st.discreteMonitoringBias);
    }
    if (r.job.kind === 'anchor') {
      const az = Math.abs(st.zScore);
      if (az > maxA6AbsZ) maxA6AbsZ = az;
    } else {
      convMeans[r.job.s12Idx][r.job.sizeIdx].push(st.mcMean);
      convSizes[r.job.s12Idx][r.job.sizeIdx] = r.job.nPaths;
    }
    hC.updateAscii(
      `${r.job.jobIdx},${r.job.classId},${r.job.nPaths},${doubleToHexBE(st.mcMean)},${doubleToHexBE(st.mcSe)},${st.truncCount}\n`
    );
  }

  const h10Slopes: number[] = [];
  let h10PassCount = 0;
  for (let ci = 0; ci < s12Classes.length; ci++) {
    const logN: number[] = [];
    const logSd: number[] = [];
    for (let si = 0; si < 3; si++) {
      const arr = convMeans[ci][si];
      let mu = 0.0;
      for (const v of arr) mu += v;
      mu /= arr.length;
      let ss = 0.0;
      for (const v of arr) ss += (v - mu) * (v - mu);
      const sd = Math.sqrt(ss / Math.max(1, arr.length - 1));
      logN.push(Math.log(convSizes[ci][si]));
      logSd.push(Math.log(Math.max(sd, 1e-16)));
    }
    const sl = olsSlope(logN, logSd);
    h10Slopes.push(sl);
    if (sl >= -0.7 && sl <= -0.3) h10PassCount++;
  }

  return {
    results,
    maxA6AbsZ,
    h10PassCount,
    h10Slopes,
    minSe,
    totalTruncCount,
    maxTruncBiasBound,
    maxDiscreteMonitoringBias,
    layerCDigestHi: hC.hi,
    layerCDigestLo: hC.lo,
    layerCDigestHex: hC.digestHex(),
    elapsedSec: (performance.now() - t0) / 1000.0,
  };
}

export async function runA10LocationScaleCheck(
  rowIds: number[],
  zStarBuf: SharedArrayBuffer,
  workers: number
): Promise<number> {
  const arr = Float64Array.from(rowIds);
  const outs = await runWorkerPool<{ maxRel: number }>(
    workers,
    rowIds.length,
    (counterBuf) => ({
      taskKind: 'a10_direct',
      counterBuf,
      totalItems: rowIds.length,
      a10RowIds: arr,
      zStarBuf,
    })
  );
  let maxRel = 0.0;
  for (const o of outs) if (o.maxRel > maxRel) maxRel = o.maxRel;
  return maxRel;
}

export async function runA9OrderPlaceboCheck(
  blockIds: number[],
  blockSlots: number[],
  zStarTable: Float64Array,
  origBlockDigests: Uint32Array,
  sIndices: Int32Array,
  nX: number,
  seed: number,
  workers: number
): Promise<number> {
  // Shuffle order deterministically using Xoshiro256PP
  const order = blockIds.map((_, i) => i);
  const [sh, sl] = deriveStreamSeed(seed, 0xa900, blockIds.length, 0);
  const rng = new Xoshiro256PP(sh, sl);
  for (let i = order.length - 1; i > 0; i--) {
    const j = Math.floor(rng.nextUniform53() * (i + 1));
    const tmp = order[i]; order[i] = order[j]; order[j] = tmp;
  }

  const shufBlocks = new Float64Array(order.length);
  const shufZStars = new Float64Array(order.length);
  const shufThetas = new Int32Array(order.length);
  const shufSlots = new Int32Array(order.length);

  for (let k = 0; k < order.length; k++) {
    const origIdx = order[k];
    const bid = blockIds[origIdx];
    const { ik, ic, it } = decodeBlockId(bid);
    shufBlocks[k] = bid;
    shufZStars[k] = zStarTable[ik * FULL_NC + ic];
    shufThetas[k] = it;
    shufSlots[k] = blockSlots[origIdx];
  }

  // Use different worker count (workers === 1 ? 2 : Math.max(1, workers - 1))
  const altWorkers = workers === 1 ? 2 : Math.max(1, workers - 1);
  const batches = await runWorkerPool<{ results: { idx: number; blockId: number; hi: number; lo: number }[] }>(
    altWorkers,
    order.length,
    (counterBuf) => ({
      taskKind: 'a9_plb_order',
      counterBuf,
      totalItems: order.length,
      a9BlockIds: shufBlocks,
      a9ClassZStars: shufZStars,
      a9Thetas: shufThetas,
      sIndices,
      nX,
    })
  );

  let mismatches = 0;
  for (const b of batches) {
    for (const item of b.results) {
      const slot = shufSlots[item.idx];
      const expHi = origBlockDigests[slot * 2];
      const expLo = origBlockDigests[slot * 2 + 1];
      if (item.hi !== expHi || item.lo !== expLo) mismatches++;
    }
  }
  return mismatches;
}

void FULL_NS;
