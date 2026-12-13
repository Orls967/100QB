// Worker thread pool orchestrator for day024f (Onggi) using node:worker_threads + SharedArrayBuffer.
// Guarantees deterministic ID-ordered reduction identical across 1, 2, 4, and 8 workers.

import * as path from 'node:path';
import { performance } from 'node:perf_hooks';
import { fileURLToPath } from 'node:url';
import { Worker } from 'node:worker_threads';
import { BruteforceRowResult } from './bruteforce.js';
import { ComplexWorkspace } from './complex_step.js';
import {
  FiniteMaturityPoint,
  LCP_DYS,
  LayerBResult,
  PerpetualLcpResult,
  runLayerBLcp,
} from './lcp.js';
import { Fnv1a64, combineDigestsBE } from './treehash.js';
import {
  BETA_BP_COUNT,
  BETA_BP_MIN,
  BETA_BP_STEP,
  ClassifyBlockSummary,
  MU_BP_COUNT,
  MU_BP_MIN,
  MU_BP_STEP,
  McJobDescriptor,
  McJobResult,
  SampleRowRecord,
  SigmaLambdaLocalAcc,
  createSigmaLambdaAcc,
  executeMcJob,
  processBruteforceRow,
  processClassifyBlock,
} from './worker_tasks.js';

const WORKER_SCRIPT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), 'worker.js');

export interface AtlasSigmaLambdaRow {
  sigmaBp: number;
  lambdaBp: number;
  nStop: bigint;
  nCont: bigint;
  meanBStar: number;
  geomMeanBStar: number;
  minBStar: number;
  maxBStar: number;
  outsideCount: number;
  rowCount: number;
}

export interface AtlasMuBetaRow {
  muBp: number;
  betaBp: number;
  nStop: bigint;
  nCont: bigint;
  meanBStar: number;
  minBStar: number;
  maxBStar: number;
  outsideCount: number;
  rowCount: number;
}

export interface ClassifyStageResult {
  blockDigests: Uint32Array; // 2 * nBlocks in ascending blockId order
  digestHi: number;
  digestLo: number;
  totalStop: bigint;
  totalCont: bigint;
  cellsClassified: bigint;
  rowsProcessed: number;
  outsideRows: number;
  nBoundaryFixedTotal: number;
  maxA1: number;
  maxA2: number;
  maxA3: number;
  maxA4: number;
  maxA10: number;
  h3Pass: number;
  h3Total: number;
  h4Pass: number;
  h4Total: number;
  h8Viol: number;
  h9EquivClassesChecked: number;
  h9MismatchedClasses: number;
  nonFiniteCount: number;
  badPhysCount: number;
  samples: SampleRowRecord[];
  atlasSigmaLambda: AtlasSigmaLambdaRow[];
  atlasMuBeta: AtlasMuBetaRow[];
  elapsedSec: number;
}

export interface BruteforceStageResult {
  rows: BruteforceRowResult[];
  cellsEvaluated: bigint;
  h1MismatchedWindows: number;
  h2DomViolations: number;
  h7WindowsWithBStar: number;
  h7PassWindows: number;
  h7FuzzyCountPassWindows: number;
  totalFuzzyCount: bigint;
  totalFuzzyMisclass: bigint;
  totalFuzzyMisclassLeft: bigint;
  nonFiniteCount: number;
  digestHi: number;
  digestLo: number;
  elapsedSec: number;
}

export interface McStageResult {
  convRuns: McJobResult[];
  anchorRuns: McJobResult[];
  h10PassCount: number;
  h10Slopes: number[];
  maxA6AbsZ: number;
  minMcSe: number;
  totalTruncCount: number;
  maxTruncBiasBound: number;
  negPayoffsTotal: number;
  nonFiniteCount: number;
  digestHi: number;
  digestLo: number;
  elapsedSec: number;
}

function runWorkerPool<T>(
  workers: number,
  totalItems: number,
  makeData: (sab: SharedArrayBuffer) => unknown,
  progressLabel?: string,
): Promise<T[]> {
  const sab = new SharedArrayBuffer(4);
  const counter = new Int32Array(sab);
  const nW = Math.max(1, Math.min(workers, totalItems));

  return new Promise((resolve, reject) => {
    const out: T[] = [];
    let finished = 0;
    let failed = false;
    const t0 = performance.now();
    let timer: NodeJS.Timeout | null = null;
    if (progressLabel) {
      timer = setInterval(() => {
        const done = Math.min(Atomics.load(counter, 0), totalItems);
        const el = ((performance.now() - t0) / 1000.0).toFixed(1);
        console.log(`[${progressLabel}] ${done}/${totalItems} (${el}s)`);
      }, 15000);
    }

    for (let w = 0; w < nW; w++) {
      const worker = new Worker(WORKER_SCRIPT, { workerData: makeData(sab) });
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
        finished++;
        if (finished === nW && !failed) {
          if (timer) clearInterval(timer);
          if (progressLabel) {
            const el = ((performance.now() - t0) / 1000.0).toFixed(2);
            console.log(`[${progressLabel}] DONE ${totalItems}/${totalItems} (${el}s)`);
          }
          resolve(out);
        }
      });
    }
  });
}

interface ClassifyWorkerMsg {
  blocks: ClassifyBlockSummary[];
  slAcc: SigmaLambdaLocalAcc | null;
  mbPacked: {
    keys: Int32Array;
    nStopBig: BigInt64Array;
    nContBig: BigInt64Array;
    sumBStarScaled: BigInt64Array;
    minBStar: Float64Array;
    maxBStar: Float64Array;
    outsideCnt: Int32Array;
    rowCnt: Int32Array;
  } | null;
}

export async function runClassifyStage(
  blockIds: Int32Array,
  sIndices: Int32Array,
  lIndices: Int32Array,
  ny: number,
  invScale: number,
  sampleStride: number,
  anchorStride: number,
  workers: number,
  collectAtlas: boolean,
  logProgress: boolean,
): Promise<ClassifyStageResult> {
  const t0 = performance.now();
  const nBlocks = blockIds.length;
  const nS = sIndices.length;
  const nL = lIndices.length;
  const nSL = nS * nL;

  let msgs: ClassifyWorkerMsg[];
  if (workers <= 1) {
    const slAcc = collectAtlas ? createSigmaLambdaAcc(nSL) : null;
    const mbStopMap = collectAtlas ? new Map<number, bigint>() : null;
    const mbContMap = collectAtlas ? new Map<number, bigint>() : null;
    const mbSumBMap = collectAtlas ? new Map<number, bigint>() : null;
    const mbMinBMap = collectAtlas ? new Map<number, number>() : null;
    const mbMaxBMap = collectAtlas ? new Map<number, number>() : null;
    const mbOutMap = collectAtlas ? new Map<number, number>() : null;
    const mbCntMap = collectAtlas ? new Map<number, number>() : null;
    const cw = new ComplexWorkspace();
    const blocks: ClassifyBlockSummary[] = new Array(nBlocks);
    for (let i = 0; i < nBlocks; i++) {
      blocks[i] = processClassifyBlock(
        i,
        blockIds[i],
        sIndices,
        lIndices,
        ny,
        invScale,
        sampleStride,
        anchorStride,
        collectAtlas,
        slAcc,
        mbStopMap,
        mbContMap,
        mbSumBMap,
        mbMinBMap,
        mbMaxBMap,
        mbOutMap,
        mbCntMap,
        cw,
      );
    }
    let mbPacked: ClassifyWorkerMsg['mbPacked'] = null;
    if (mbStopMap && mbContMap && mbSumBMap && mbMinBMap && mbMaxBMap && mbOutMap && mbCntMap) {
      const sz = mbStopMap.size;
      const keys = new Int32Array(sz);
      const nStopBig = new BigInt64Array(sz);
      const nContBig = new BigInt64Array(sz);
      const sumBStarScaled = new BigInt64Array(sz);
      const minBStar = new Float64Array(sz);
      const maxBStar = new Float64Array(sz);
      const outsideCnt = new Int32Array(sz);
      const rowCnt = new Int32Array(sz);
      let k = 0;
      for (const [key, vStop] of mbStopMap.entries()) {
        keys[k] = key;
        nStopBig[k] = vStop;
        nContBig[k] = mbContMap.get(key) ?? 0n;
        sumBStarScaled[k] = mbSumBMap.get(key) ?? 0n;
        minBStar[k] = mbMinBMap.get(key) ?? Infinity;
        maxBStar[k] = mbMaxBMap.get(key) ?? -Infinity;
        outsideCnt[k] = mbOutMap.get(key) ?? 0;
        rowCnt[k] = mbCntMap.get(key) ?? 0;
        k++;
      }
      mbPacked = { keys, nStopBig, nContBig, sumBStarScaled, minBStar, maxBStar, outsideCnt, rowCnt };
    }
    msgs = [{ blocks, slAcc, mbPacked }];
  } else {
    msgs = await runWorkerPool<ClassifyWorkerMsg>(
      workers,
      nBlocks,
      (sab) => ({
        task: 'classify',
        counterSab: sab,
        blockIds,
        sIndices,
        lIndices,
        ny,
        invScale,
        sampleStride,
        anchorStride,
        collectAtlas,
      }),
      logProgress ? 'stage_a1_classify' : undefined,
    );
  }

  // Canonical sort of all block summaries by blockId ascending!
  const allBlocks: ClassifyBlockSummary[] = [];
  for (const m of msgs) {
    for (const b of m.blocks) allBlocks.push(b);
  }
  allBlocks.sort((a, b) => a.blockId - b.blockId);

  const blockDigests = new Uint32Array(nBlocks * 2);
  let totalStop = 0n;
  let totalCont = 0n;
  let rowsProcessed = 0;
  let outsideRows = 0;
  let nBoundaryFixedTotal = 0;
  let maxA1 = 0.0;
  let maxA2 = 0.0;
  let maxA3 = 0.0;
  let maxA4 = 0.0;
  let maxA10 = 0.0;
  let h3Pass = 0;
  let h3Total = 0;
  let h4Pass = 0;
  let h4Total = 0;
  let h8Viol = 0;
  let nonFiniteCount = 0;
  let badPhysCount = 0;
  const samples: SampleRowRecord[] = [];

  // Compact PLB_REPARAM (H9) verification table over all (muIdx, betaIdx) pairs.
  const totalMbSlots = MU_BP_COUNT * BETA_BP_COUNT;
  const repSeen = new Uint8Array(totalMbSlots);
  const repMulti = new Uint8Array(totalMbSlots);
  const repBad = new Uint8Array(totalMbSlots);
  const repHi = new Uint32Array(totalMbSlots);
  const repLo = new Uint32Array(totalMbSlots);

  for (let i = 0; i < allBlocks.length; i++) {
    const b = allBlocks[i];
    blockDigests[i * 2] = b.digestHi;
    blockDigests[i * 2 + 1] = b.digestLo;
    totalStop += BigInt(b.nStopStr);
    totalCont += BigInt(b.nContStr);
    rowsProcessed += b.rowsProcessed;
    outsideRows += b.outsideCount;
    nBoundaryFixedTotal += b.nBoundaryFixedTotal;
    if (b.maxA1 > maxA1) maxA1 = b.maxA1;
    if (b.maxA2 > maxA2) maxA2 = b.maxA2;
    if (b.maxA3 > maxA3) maxA3 = b.maxA3;
    if (b.maxA4 > maxA4) maxA4 = b.maxA4;
    if (b.maxA10 > maxA10) maxA10 = b.maxA10;
    h3Pass += b.h3Pass;
    h3Total += b.h3Total;
    h4Pass += b.h4Pass;
    h4Total += b.h4Total;
    h8Viol += b.h8Viol;
    nonFiniteCount += b.nonFiniteCount;
    badPhysCount += b.badPhysCount;
    for (const s of b.samples) samples.push(s);

    for (const rs of b.reparamSigs) {
      const slot = rs.muIdx * BETA_BP_COUNT + rs.betaIdx;
      if (repSeen[slot] === 0) {
        repSeen[slot] = 1;
        repHi[slot] = rs.sigDigestHi;
        repLo[slot] = rs.sigDigestLo;
      } else {
        repMulti[slot] = 1;
        if (repHi[slot] !== rs.sigDigestHi || repLo[slot] !== rs.sigDigestLo) {
          repBad[slot] = 1;
        }
      }
    }
  }

  let h9EquivClassesChecked = 0;
  let h9MismatchedClasses = 0;
  for (let slot = 0; slot < totalMbSlots; slot++) {
    if (repMulti[slot] === 1) {
      h9EquivClassesChecked += nS;
      if (repBad[slot] === 1) h9MismatchedClasses += nS;
    }
  }

  samples.sort((a, b) => a.rowId - b.rowId);
  const [digestHi, digestLo] = combineDigestsBE(blockDigests, allBlocks.length);

  // Merge order-independent atlas accumulators if requested.
  const atlasSigmaLambda: AtlasSigmaLambdaRow[] = [];
  const atlasMuBeta: AtlasMuBetaRow[] = [];
  if (collectAtlas) {
    const totSLStop = new Array<bigint>(nSL).fill(0n);
    const totSLCont = new Array<bigint>(nSL).fill(0n);
    const totSLSumB = new Array<bigint>(nSL).fill(0n);
    const totSLSumY = new Array<bigint>(nSL).fill(0n);
    const totSLMinB = new Float64Array(nSL).fill(Infinity);
    const totSLMaxB = new Float64Array(nSL).fill(-Infinity);
    const totSLOut = new Int32Array(nSL);
    const totSLCnt = new Int32Array(nSL);

    const mbStop = new Map<number, bigint>();
    const mbCont = new Map<number, bigint>();
    const mbSumB = new Map<number, bigint>();
    const mbMinB = new Map<number, number>();
    const mbMaxB = new Map<number, number>();
    const mbOut = new Map<number, number>();
    const mbCnt = new Map<number, number>();

    for (const m of msgs) {
      if (m.slAcc) {
        for (let i = 0; i < nSL; i++) {
          totSLStop[i] += m.slAcc.nStopBig[i];
          totSLCont[i] += m.slAcc.nContBig[i];
          totSLSumB[i] += m.slAcc.sumBStarScaled[i];
          totSLSumY[i] += m.slAcc.sumYStarScaled[i];
          if (m.slAcc.minBStar[i] < totSLMinB[i]) totSLMinB[i] = m.slAcc.minBStar[i];
          if (m.slAcc.maxBStar[i] > totSLMaxB[i]) totSLMaxB[i] = m.slAcc.maxBStar[i];
          totSLOut[i] += m.slAcc.outsideCnt[i];
          totSLCnt[i] += m.slAcc.rowCnt[i];
        }
      }
      if (m.mbPacked) {
        const mp = m.mbPacked;
        for (let k = 0; k < mp.keys.length; k++) {
          const key = mp.keys[k];
          mbStop.set(key, (mbStop.get(key) ?? 0n) + mp.nStopBig[k]);
          mbCont.set(key, (mbCont.get(key) ?? 0n) + mp.nContBig[k]);
          mbSumB.set(key, (mbSumB.get(key) ?? 0n) + mp.sumBStarScaled[k]);
          const cm = mbMinB.get(key);
          if (cm === undefined || mp.minBStar[k] < cm) mbMinB.set(key, mp.minBStar[k]);
          const cx = mbMaxB.get(key);
          if (cx === undefined || mp.maxBStar[k] > cx) mbMaxB.set(key, mp.maxBStar[k]);
          mbOut.set(key, (mbOut.get(key) ?? 0) + mp.outsideCnt[k]);
          mbCnt.set(key, (mbCnt.get(key) ?? 0) + mp.rowCnt[k]);
        }
      }
    }

    for (let si = 0; si < nS; si++) {
      const sBp = 40 * (sIndices[si] + 1);
      for (let li = 0; li < nL; li++) {
        const lBp = 5 * (lIndices[li] + 1);
        const idx = si * nL + li;
        const cnt = totSLCnt[idx];
        const meanB = cnt > 0 ? Number(totSLSumB[idx]) / (cnt * 10000.0) : 0.0;
        const meanY = cnt > 0 ? Number(totSLSumY[idx]) / (cnt * 1_000_000_000.0) : 0.0;
        atlasSigmaLambda.push({
          sigmaBp: sBp,
          lambdaBp: lBp,
          nStop: totSLStop[idx],
          nCont: totSLCont[idx],
          meanBStar: meanB,
          geomMeanBStar: Math.exp(meanY),
          minBStar: totSLMinB[idx],
          maxBStar: totSLMaxB[idx],
          outsideCount: totSLOut[idx],
          rowCount: cnt,
        });
      }
    }

    const sortedMbKeys = Array.from(mbCnt.keys()).sort((a, b) => a - b);
    for (const key of sortedMbKeys) {
      const muIdx = Math.floor(key / BETA_BP_COUNT);
      const betaIdx = key - muIdx * BETA_BP_COUNT;
      const cnt = mbCnt.get(key) ?? 0;
      const meanB = cnt > 0 ? Number(mbSumB.get(key) ?? 0n) / (cnt * 10000.0) : 0.0;
      atlasMuBeta.push({
        muBp: MU_BP_MIN + muIdx * MU_BP_STEP,
        betaBp: BETA_BP_MIN + betaIdx * BETA_BP_STEP,
        nStop: mbStop.get(key) ?? 0n,
        nCont: mbCont.get(key) ?? 0n,
        meanBStar: meanB,
        minBStar: mbMinB.get(key) ?? 0.0,
        maxBStar: mbMaxB.get(key) ?? 0.0,
        outsideCount: mbOut.get(key) ?? 0,
        rowCount: cnt,
      });
    }
  }

  return {
    blockDigests,
    digestHi,
    digestLo,
    totalStop,
    totalCont,
    cellsClassified: totalStop + totalCont,
    rowsProcessed,
    outsideRows,
    nBoundaryFixedTotal,
    maxA1,
    maxA2,
    maxA3,
    maxA4,
    maxA10,
    h3Pass,
    h3Total,
    h4Pass,
    h4Total,
    h8Viol,
    h9EquivClassesChecked,
    h9MismatchedClasses,
    nonFiniteCount,
    badPhysCount,
    samples,
    atlasSigmaLambda,
    atlasMuBeta,
    elapsedSec: (performance.now() - t0) / 1000.0,
  };
}

export async function runBruteforceStage(
  rowIds: Int32Array,
  seed: number,
  ny: number,
  invScale: number,
  winLen: number,
  workers: number,
  logProgress: boolean,
): Promise<BruteforceStageResult> {
  const t0 = performance.now();
  const nRows = rowIds.length;
  const ordered: BruteforceRowResult[] = new Array(nRows);

  if (workers <= 1) {
    for (let i = 0; i < nRows; i++) {
      ordered[i] = processBruteforceRow(rowIds[i], seed, ny, invScale, winLen);
    }
  } else {
    const msgs = await runWorkerPool<{ results: { bfIdx: number; res: BruteforceRowResult }[] }>(
      workers,
      nRows,
      (sab) => ({
        task: 'bruteforce',
        counterSab: sab,
        rowIds,
        seed,
        ny,
        invScale,
        winLen,
      }),
      logProgress ? 'stage_a2_bruteforce' : undefined,
    );
    for (const m of msgs) {
      for (const item of m.results) ordered[item.bfIdx] = item.res;
    }
  }

  ordered.sort((a, b) => a.rowId - b.rowId);

  let cellsEvaluated = 0n;
  let h1MismatchedWindows = 0;
  let h2DomViolations = 0;
  let h7WindowsWithBStar = 0;
  let h7PassWindows = 0;
  let h7FuzzyCountPassWindows = 0;
  let totalFuzzyCount = 0n;
  let totalFuzzyMisclass = 0n;
  let totalFuzzyMisclassLeft = 0n;
  let nonFiniteCount = 0;

  const h = new Fnv1a64();
  for (const r of ordered) {
    cellsEvaluated += BigInt(r.winLen);
    if (r.diffStop !== 0) h1MismatchedWindows++;
    h2DomViolations += r.domViolations;
    totalFuzzyCount += BigInt(r.fuzzyCount);
    totalFuzzyMisclass += BigInt(r.fuzzyMisclass);
    totalFuzzyMisclassLeft += BigInt(r.fuzzyMisclassLeft);
    nonFiniteCount += r.nonFiniteCount;

    if (r.windowContainsBStar === 1) {
      h7WindowsWithBStar++;
      const ratioMis = r.fuzzyPred > 0.0 ? r.fuzzyMisclass / r.fuzzyPred : NaN;
      if (ratioMis >= 1.0 / 3.0 && ratioMis <= 3.0) h7PassWindows++;
      const ratioCnt = r.fuzzyPred > 0.0 ? r.fuzzyCount / r.fuzzyPred : NaN;
      if (ratioCnt >= 1.0 / 3.0 && ratioCnt <= 3.0) h7FuzzyCountPassWindows++;
    }

    h.updateIntDecimal(r.rowId); h.updateByte(124);
    h.updateIntDecimal(r.i0); h.updateByte(124);
    h.updateIntDecimal(r.nStopBf); h.updateByte(124);
    h.updateIntDecimal(r.nStopClsWin); h.updateByte(124);
    h.updateIntDecimal(r.domViolations); h.updateByte(124);
    h.updateIntDecimal(r.fuzzyCount); h.updateByte(124);
    h.updateIntDecimal(r.fuzzyMisclass); h.updateByte(10);
  }

  return {
    rows: ordered,
    cellsEvaluated,
    h1MismatchedWindows,
    h2DomViolations,
    h7WindowsWithBStar,
    h7PassWindows,
    h7FuzzyCountPassWindows,
    totalFuzzyCount,
    totalFuzzyMisclass,
    totalFuzzyMisclassLeft,
    nonFiniteCount,
    digestHi: h.hi,
    digestLo: h.lo,
    elapsedSec: (performance.now() - t0) / 1000.0,
  };
}

export async function runLayerCMcStage(
  jobs: McJobDescriptor[],
  seed: number,
  invScale: number,
  workers: number,
  logProgress: boolean,
): Promise<McStageResult> {
  const t0 = performance.now();
  const nJobs = jobs.length;
  const ordered: McJobResult[] = new Array(nJobs);

  if (workers <= 1) {
    for (let i = 0; i < nJobs; i++) {
      ordered[i] = executeMcJob(jobs[i], seed, invScale);
    }
  } else {
    const msgs = await runWorkerPool<{ results: McJobResult[] }>(
      workers,
      nJobs,
      (sab) => ({
        task: 'mc',
        counterSab: sab,
        jobs,
        seed,
        invScale,
      }),
      logProgress ? 'stage_c_mc' : undefined,
    );
    for (const m of msgs) {
      for (const r of m.results) ordered[r.jobIdx] = r;
    }
  }

  const convRuns: McJobResult[] = [];
  const anchorRuns: McJobResult[] = [];
  let maxA6AbsZ = 0.0;
  let minMcSe = Infinity;
  let totalTruncCount = 0;
  let maxTruncBiasBound = 0.0;
  let negPayoffsTotal = 0;
  let nonFiniteCount = 0;

  const h = new Fnv1a64();
  for (const r of ordered) {
    if (r.kind === 'conv') convRuns.push(r);
    else {
      anchorRuns.push(r);
      const az = Math.abs(r.stats.zScore);
      if (az > maxA6AbsZ) maxA6AbsZ = az;
    }
    if (r.stats.se < minMcSe) minMcSe = r.stats.se;
    totalTruncCount += r.stats.truncCount;
    if (r.stats.truncBiasBound > maxTruncBiasBound) maxTruncBiasBound = r.stats.truncBiasBound;
    negPayoffsTotal += r.stats.negPayoffs;
    nonFiniteCount += r.stats.nonFiniteCount;

    h.updateIntDecimal(r.jobIdx); h.updateByte(124);
    h.updateIntDecimal(r.rowId); h.updateByte(124);
    h.updateDoubleHex(r.stats.mean); h.updateByte(124);
    h.updateDoubleHex(r.stats.se); h.updateByte(124);
    h.updateIntDecimal(r.stats.truncCount); h.updateByte(10);
  }

  // Compute H10 convergence slopes per S12 row (sd_n across 16 seeds vs n).
  const byRow = new Map<number, Map<number, number[]>>();
  for (const r of convRuns) {
    let mp = byRow.get(r.s12Idx);
    if (!mp) { mp = new Map<number, number[]>(); byRow.set(r.s12Idx, mp); }
    let arr = mp.get(r.nPaths);
    if (!arr) { arr = []; mp.set(r.nPaths, arr); }
    arr.push(r.stats.mean);
  }

  const h10Slopes: number[] = [];
  let h10PassCount = 0;
  const sortedS12 = Array.from(byRow.keys()).sort((a, b) => a - b);
  for (const sIdx of sortedS12) {
    const mp = byRow.get(sIdx)!;
    const ns = Array.from(mp.keys()).sort((a, b) => a - b);
    const xs: number[] = [];
    const ys: number[] = [];
    for (const n of ns) {
      const vals = mp.get(n)!;
      const m = vals.reduce((a, b) => a + b, 0.0) / vals.length;
      let ss = 0.0;
      for (const v of vals) ss += (v - m) * (v - m);
      const sdAcrossSeeds = Math.sqrt(ss / (vals.length - 1));
      if (sdAcrossSeeds < minMcSe) minMcSe = sdAcrossSeeds;
      xs.push(Math.log(n));
      ys.push(Math.log(Math.max(sdAcrossSeeds, 1e-18)));
    }
    const mx = xs.reduce((a, b) => a + b, 0.0) / xs.length;
    const my = ys.reduce((a, b) => a + b, 0.0) / ys.length;
    let num = 0.0;
    let den = 0.0;
    for (let i = 0; i < xs.length; i++) {
      num += (xs[i] - mx) * (ys[i] - my);
      den += (xs[i] - mx) * (xs[i] - mx);
    }
    const slope = den > 0.0 ? num / den : NaN;
    h10Slopes.push(slope);
    if (slope >= -0.7 && slope <= -0.3) h10PassCount++;
  }

  return {
    convRuns,
    anchorRuns,
    h10PassCount,
    h10Slopes,
    maxA6AbsZ,
    minMcSe,
    totalTruncCount,
    maxTruncBiasBound,
    negPayoffsTotal,
    nonFiniteCount,
    digestHi: h.hi,
    digestLo: h.lo,
    elapsedSec: (performance.now() - t0) / 1000.0,
  };
}

export async function runLayerBStage(
  s12RowIds: number[],
  invScale: number,
  workers: number,
): Promise<LayerBResult> {
  if (workers <= 1) {
    return runLayerBLcp(s12RowIds, invScale);
  }
  const t0 = performance.now();
  const rowIds = Int32Array.from(s12RowIds);
  const msgs = await runWorkerPool<{
    results: { idx: number; perp: PerpetualLcpResult[]; finite: FiniteMaturityPoint[]; bStar: number; upperTol: number }[];
  }>(workers, rowIds.length, (sab) => ({
    task: 'lcp',
    counterSab: sab,
    rowIds,
    invScale,
  }));

  const ordered: { idx: number; perp: PerpetualLcpResult[]; finite: FiniteMaturityPoint[]; bStar: number; upperTol: number }[] =
    new Array(rowIds.length);
  for (const m of msgs) {
    for (const r of m.results) ordered[r.idx] = r;
  }

  const perpetualRows: PerpetualLcpResult[] = [];
  const finiteRows: FiniteMaturityPoint[] = [];
  const h5Slopes: number[] = [];
  const b64Gaps: { rowId: number; bStar: number; b64: number; gap: number }[] = [];
  const lnDys = LCP_DYS.map((d) => Math.log(d));
  let maxA5GridErr = 0.0;
  let h5PassCount = 0;
  let h6PassCount = 0;
  let nonFiniteCount = 0;

  for (let rIdx = 0; rIdx < ordered.length; rIdx++) {
    const item = ordered[rIdx];
    const rowId = rowIds[rIdx];
    const errs: number[] = [];
    for (let k = 0; k < item.perp.length; k++) {
      const p = item.perp[k];
      perpetualRows.push(p);
      if (!Number.isFinite(p.bNum) || !Number.isFinite(p.lcpResidual)) nonFiniteCount++;
      errs.push(Math.log(Math.max(p.absErr, 1e-15)));
      if (k === item.perp.length - 1 && p.gridCellErr > maxA5GridErr) maxA5GridErr = p.gridCellErr;
    }
    const mx = lnDys.reduce((a, b) => a + b, 0.0) / lnDys.length;
    const my = errs.reduce((a, b) => a + b, 0.0) / errs.length;
    let num = 0.0, den = 0.0;
    for (let k = 0; k < lnDys.length; k++) {
      num += (lnDys[k] - mx) * (errs[k] - my);
      den += (lnDys[k] - mx) * (lnDys[k] - mx);
    }
    const sl = den > 0.0 ? num / den : NaN;
    h5Slopes.push(sl);
    if (sl >= 0.8 && sl <= 2.2) h5PassCount++;

    let nonDec = true;
    let underBound = true;
    for (let i = 0; i < item.finite.length; i++) {
      const f = item.finite[i];
      finiteRows.push(f);
      if (!Number.isFinite(f.bT)) nonFiniteCount++;
      if (i > 0 && f.bT + 1e-12 < item.finite[i - 1].bT) nonDec = false;
      if (f.bT > item.upperTol) underBound = false;
    }
    if (nonDec && underBound) h6PassCount++;
    const lastPt = item.finite[item.finite.length - 1];
    b64Gaps.push({ rowId, bStar: item.bStar, b64: lastPt.bT, gap: item.bStar - lastPt.bT });
  }

  const h = new Fnv1a64();
  for (const p of perpetualRows) {
    h.updateIntDecimal(p.rowId); h.updateByte(124);
    h.updateDoubleHex(p.dy); h.updateByte(124);
    h.updateDoubleHex(p.bNum); h.updateByte(124);
    h.updateDoubleHex(p.bRaw); h.updateByte(10);
  }
  for (const f of finiteRows) {
    h.updateIntDecimal(f.rowId); h.updateByte(124);
    h.updateDoubleHex(f.T); h.updateByte(124);
    h.updateDoubleHex(f.bT); h.updateByte(10);
  }

  return {
    perpetualRows,
    finiteRows,
    maxA5GridErr,
    h5PassCount,
    h5Slopes,
    h6PassCount,
    b64Gaps,
    nonFiniteCount,
    digestHi: h.hi,
    digestLo: h.lo,
    elapsedSec: (performance.now() - t0) / 1000.0,
  };
}
