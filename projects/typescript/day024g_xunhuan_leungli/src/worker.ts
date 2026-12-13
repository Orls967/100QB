// Worker thread entry point for dynamic SharedArrayBuffer + Atomics task claiming (TS-06).
import { parentPort, workerData } from 'node:worker_threads';
import {
  solveKappaStrip,
  processSingleClassBlocks,
  computeSingleBlockDigest,
  xunhuanRowBruteforce,
  executeMcJob,
  executeA10RowCheck,
  executeLcpJob,
  McJobDescriptor,
  ClassChunkSummary,
  BruteforceRowResult,
  McJobResult,
  LcpJobResult,
} from './worker_tasks.js';
import { ClassRecord, decodeRowId } from './threshold.js';

interface WorkerInit {
  taskKind:
    | 'solve_classes'
    | 'classify_classes'
    | 'bruteforce'
    | 'mc_jobs'
    | 'lcp_jobs'
    | 'a10_direct'
    | 'a9_plb_order';
  counterBuf: SharedArrayBuffer;
  totalItems: number;
  // Stage-specific payloads
  kIndices?: Int32Array;
  cIndices?: Int32Array;
  tIndices?: Int32Array;
  sIndices?: Int32Array;
  fullMode?: boolean;
  nX?: number;
  winLen?: number;
  seed?: number;
  zStarBuf?: SharedArrayBuffer;
  blockDigestsBuf?: SharedArrayBuffer;
  classIds?: Int32Array;
  classIks?: Int32Array;
  classIcs?: Int32Array;
  bfRowIds?: Float64Array;
  classRecordsById?: Record<number, ClassRecord>;
  mcJobs?: McJobDescriptor[];
  s12Classes?: ClassRecord[];
  a10RowIds?: Float64Array;
  a9BlockIds?: Float64Array;
  a9ClassZStars?: Float64Array;
  a9Thetas?: Int32Array;
}

const data = workerData as WorkerInit;
const counter = new Int32Array(data.counterBuf);
const total = data.totalItems;

if (data.taskKind === 'solve_classes') {
  const kIndices = data.kIndices!;
  const cIndices = data.cIndices!;
  const fullMode = data.fullMode!;
  const results: { idx: number; records: ClassRecord[] }[] = [];
  while (true) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= total) break;
    const records = solveKappaStrip(kIndices[idx], cIndices, fullMode);
    results.push({ idx, records });
  }
  parentPort!.postMessage({ results });
} else if (data.taskKind === 'classify_classes') {
  const classIds = data.classIds!;
  const classIks = data.classIks!;
  const classIcs = data.classIcs!;
  const tIndices = data.tIndices!;
  const sIndices = data.sIndices!;
  const nX = data.nX!;
  const fullMode = data.fullMode!;
  const zStarTable = new Float64Array(data.zStarBuf!);
  const blockDigests = new Uint32Array(data.blockDigestsBuf!);
  const nK = data.kIndices!.length;
  const nS = sIndices.length;

  // Per-(denseIk, denseIs) exact Float64 accumulators (max sum = 225,000 * 2^32 < 2^50 << 2^53)
  const ksSellHi = new Float64Array(nK * nS);
  const ksSellLo = new Float64Array(nK * nS);
  const ksOutCnt = new Float64Array(nK * nS);
  const ikToDense = new Int32Array(150).fill(-1);
  for (let i = 0; i < nK; i++) ikToDense[data.kIndices![i]] = i;

  const blockOffsetMap = fullMode ? null : new Int32Array(tIndices.length);
  const summaries: ClassChunkSummary[] = [];

  while (true) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= total) break;
    const cid = classIds[idx];
    const ik = classIks[idx];
    const ic = classIcs[idx];
    const dIk = ikToDense[ik];
    const sSellHiView = ksSellHi.subarray(dIk * nS, (dIk + 1) * nS);
    const sSellLoView = ksSellLo.subarray(dIk * nS, (dIk + 1) * nS);
    const sOutCntView = ksOutCnt.subarray(dIk * nS, (dIk + 1) * nS);
    if (blockOffsetMap !== null) {
      for (let ti = 0; ti < tIndices.length; ti++) {
        blockOffsetMap[ti] = idx * tIndices.length + ti;
      }
    }
    const sum = processSingleClassBlocks(
      cid,
      ik,
      ic,
      zStarTable[cid],
      tIndices,
      sIndices,
      nX,
      fullMode,
      blockDigests,
      blockOffsetMap,
      sSellHiView,
      sSellLoView,
      sOutCntView
    );
    summaries.push(sum);
  }
  parentPort!.postMessage({ summaries, ksSellHi, ksSellLo, ksOutCnt });
} else if (data.taskKind === 'bruteforce') {
  const bfRowIds = data.bfRowIds!;
  const recMap = data.classRecordsById!;
  const nX = data.nX!;
  const winLen = data.winLen!;
  const seed = data.seed!;
  const results: { idx: number; res: BruteforceRowResult }[] = [];
  while (true) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= total) break;
    const rowId = bfRowIds[idx];
    const { ik, ic, it, is } = decodeRowId(rowId);
    const cid = ik * 150 + ic;
    const cls = recMap[cid];
    const res = xunhuanRowBruteforce(rowId, it, is, cls, nX, winLen, seed);
    results.push({ idx, res });
  }
  parentPort!.postMessage({ results });
} else if (data.taskKind === 'mc_jobs') {
  const jobs = data.mcJobs!;
  const s12 = data.s12Classes!;
  const seed = data.seed!;
  const results: McJobResult[] = [];
  while (true) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= total) break;
    const job = jobs[idx];
    results.push(executeMcJob(job, s12[job.s12Idx], seed));
  }
  parentPort!.postMessage({ results });
} else if (data.taskKind === 'lcp_jobs') {
  const s12 = data.s12Classes!;
  const results: LcpJobResult[] = [];
  while (true) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= total) break;
    const s12Idx = Math.floor(idx / 4);
    const dzIdx = idx - s12Idx * 4;
    results.push(executeLcpJob(s12Idx, dzIdx, s12[s12Idx]));
  }
  parentPort!.postMessage({ results });
} else if (data.taskKind === 'a10_direct') {
  const rowIds = data.a10RowIds!;
  const zStarTable = new Float64Array(data.zStarBuf!);
  let maxRel = 0.0;
  while (true) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= total) break;
    const rel = executeA10RowCheck(rowIds[idx], zStarTable);
    if (rel > maxRel) maxRel = rel;
  }
  parentPort!.postMessage({ maxRel });
} else if (data.taskKind === 'a9_plb_order') {
  const blockIds = data.a9BlockIds!;
  const zStars = data.a9ClassZStars!;
  const thetas = data.a9Thetas!;
  const sIndices = data.sIndices!;
  const nX = data.nX!;
  const results: { idx: number; blockId: number; hi: number; lo: number }[] = [];
  while (true) {
    const idx = Atomics.add(counter, 0, 1);
    if (idx >= total) break;
    const [hi, lo] = computeSingleBlockDigest(zStars[idx], thetas[idx], sIndices, nX);
    results.push({ idx, blockId: blockIds[idx], hi, lo });
  }
  parentPort!.postMessage({ results });
}
