// Worker thread script for day024f (Onggi) using SharedArrayBuffer + Atomics.add work stealing.

import { parentPort, workerData } from 'node:worker_threads';
import { ComplexWorkspace } from './complex_step.js';
import {
  FINITE_DY,
  LCP_DYS,
  FiniteMaturityPoint,
  PerpetualLcpResult,
  solveFiniteMaturityRow,
  solvePerpetualLCP,
} from './lcp.js';
import { solveRussianFromRowId } from './russian.js';
import {
  ClassifyBlockSummary,
  McJobDescriptor,
  McJobResult,
  createSigmaLambdaAcc,
  executeMcJob,
  processBruteforceRow,
  processClassifyBlock,
} from './worker_tasks.js';

interface ClassifyWorkerData {
  task: 'classify';
  counterSab: SharedArrayBuffer;
  blockIds: Int32Array;
  sIndices: Int32Array;
  lIndices: Int32Array;
  ny: number;
  invScale: number;
  sampleStride: number;
  anchorStride: number;
  collectAtlas: boolean;
}

interface BruteforceWorkerData {
  task: 'bruteforce';
  counterSab: SharedArrayBuffer;
  rowIds: Int32Array;
  seed: number;
  ny: number;
  invScale: number;
  winLen: number;
}

interface McWorkerData {
  task: 'mc';
  counterSab: SharedArrayBuffer;
  jobs: McJobDescriptor[];
  seed: number;
  invScale: number;
}

interface LcpWorkerData {
  task: 'lcp';
  counterSab: SharedArrayBuffer;
  rowIds: Int32Array;
  invScale: number;
}

type WorkerInput = ClassifyWorkerData | BruteforceWorkerData | McWorkerData | LcpWorkerData;

const data = workerData as WorkerInput;
const counter = new Int32Array(data.counterSab);

if (data.task === 'classify') {
  const nBlocks = data.blockIds.length;
  const nSL = data.sIndices.length * data.lIndices.length;
  const slAcc = data.collectAtlas ? createSigmaLambdaAcc(nSL) : null;
  const mbStopMap = data.collectAtlas ? new Map<number, bigint>() : null;
  const mbContMap = data.collectAtlas ? new Map<number, bigint>() : null;
  const mbSumBMap = data.collectAtlas ? new Map<number, bigint>() : null;
  const mbMinBMap = data.collectAtlas ? new Map<number, number>() : null;
  const mbMaxBMap = data.collectAtlas ? new Map<number, number>() : null;
  const mbOutMap = data.collectAtlas ? new Map<number, number>() : null;
  const mbCntMap = data.collectAtlas ? new Map<number, number>() : null;
  const cw = new ComplexWorkspace();
  const blocks: ClassifyBlockSummary[] = [];

  for (;;) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= nBlocks) break;
    blocks.push(
      processClassifyBlock(
        idx,
        data.blockIds[idx],
        data.sIndices,
        data.lIndices,
        data.ny,
        data.invScale,
        data.sampleStride,
        data.anchorStride,
        data.collectAtlas,
        slAcc,
        mbStopMap,
        mbContMap,
        mbSumBMap,
        mbMinBMap,
        mbMaxBMap,
        mbOutMap,
        mbCntMap,
        cw,
      ),
    );
  }

  // Pack sparse mu_beta map into flat typed arrays for fast postMessage transfer.
  let mbPacked: {
    keys: Int32Array;
    nStopBig: BigInt64Array;
    nContBig: BigInt64Array;
    sumBStarScaled: BigInt64Array;
    minBStar: Float64Array;
    maxBStar: Float64Array;
    outsideCnt: Int32Array;
    rowCnt: Int32Array;
  } | null = null;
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

  parentPort?.postMessage({ blocks, slAcc, mbPacked });
} else if (data.task === 'bruteforce') {
  const nRows = data.rowIds.length;
  const results = [];
  for (;;) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= nRows) break;
    results.push({
      bfIdx: idx,
      res: processBruteforceRow(data.rowIds[idx], data.seed, data.ny, data.invScale, data.winLen),
    });
  }
  parentPort?.postMessage({ results });
} else if (data.task === 'mc') {
  const nJobs = data.jobs.length;
  const results: McJobResult[] = [];
  for (;;) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= nJobs) break;
    results.push(executeMcJob(data.jobs[idx], data.seed, data.invScale));
  }
  parentPort?.postMessage({ results });
} else if (data.task === 'lcp') {
  const nRows = data.rowIds.length;
  const results: { idx: number; perp: PerpetualLcpResult[]; finite: FiniteMaturityPoint[]; bStar: number; upperTol: number }[] = [];
  for (;;) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= nRows) break;
    const rowId = data.rowIds[idx];
    const sol = solveRussianFromRowId(rowId, data.invScale);
    const perp: PerpetualLcpResult[] = [];
    for (let k = 0; k < LCP_DYS.length; k++) {
      perp.push(solvePerpetualLCP(rowId, sol, LCP_DYS[k]));
    }
    const finite = solveFiniteMaturityRow(rowId, sol);
    results.push({ idx, perp, finite, bStar: sol.bStar, upperTol: sol.bStar + 2.0 * sol.bStar * FINITE_DY });
  }
  parentPort?.postMessage({ results });
}
