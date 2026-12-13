// Worker task implementations for day024f (Onggi):
// - Stage A1: Layer A block classification (45,000 rows/block in full mode), A1/A2/A3/A4/A10, H3/H4/H8/H9, atlas BigInt
// - Stage A2: Brute-force windows (2,430 x 10^8 = 243B cells in full mode)
// - Stage C: Parallel Monte Carlo jobs (576 convergence + 24 A6 anchor runs)

import { BruteforceRowResult, onggiRowBruteforce } from './bruteforce.js';
import {
  checkH8GlobalOptimality,
  hashLayerARow,
  hashReparamRecord,
  onggiRowClassify,
} from './classify.js';
import { ComplexWorkspace } from './complex_step.js';
import {
  MC_ANCHOR_PATHS_FULL,
  MC_ANCHOR_PATHS_SMALL,
  MC_CONV_SIZES_FULL,
  MC_CONV_SIZES_SMALL,
  MC_CONV_STREAMS,
  McRunStats,
  deriveMcAnchorSeed,
  deriveMcConvSeed,
  simulateThresholdMC,
} from './mc_policy.js';
import {
  FULL_NL,
  FULL_NS,
  deltaBpAt,
  decodeBlockId,
  encodeRowId,
  evalA1Error,
  evalA2Error,
  evalA3PdeResidual,
  lambdaBpAt,
  rBpAt,
  sigmaBpAt,
  solveRussianFromBp,
  solveRussianFromRowId,
  solveYStarBrent,
} from './russian.js';
import { Fnv1a64 } from './treehash.js';

export const MU_BP_MIN = -875;
export const MU_BP_STEP = 5;
export const MU_BP_COUNT = 472; // (-875..1480)/5 + 1
export const BETA_BP_MIN = 5;
export const BETA_BP_STEP = 5;
export const BETA_BP_COUNT = 475; // (5..2375)/5

export interface SampleRowRecord {
  rowId: number;
  rBp: number;
  dBp: number;
  sBp: number;
  lBp: number;
  muBp: number;
  betaBp: number;
  gamma1: number;
  gamma2: number;
  bStar: number;
  nStop: number;
  nCont: number;
  nBoundaryFixed: number;
  boundaryOutsideGrid: number;
  fuzzyPred: number;
}

export interface ReparamBlockSig {
  muIdx: number;
  betaIdx: number;
  sigDigestHi: number;
  sigDigestLo: number;
}

export interface ClassifyBlockSummary {
  blockOrderIdx: number; // position in input blockIds array
  blockId: number;
  digestHi: number;
  digestLo: number;
  nStopStr: string;
  nContStr: string;
  rowsProcessed: number;
  outsideCount: number;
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
  nonFiniteCount: number;
  badPhysCount: number;
  reparamSigs: ReparamBlockSig[];
  samples: SampleRowRecord[];
}

export interface SigmaLambdaLocalAcc {
  nStopBig: BigInt64Array; // wait: nStop up to 2700 * 5e12 = 1.35e16 < 2^63-1 = 9.22e18 -> fits signed BigInt64Array!
  nContBig: BigInt64Array;
  sumBStarScaled: BigInt64Array; // scaled by 1e4 (max 2700 * 1.23e5 * 1e4 = 3.3e12 << 2^63)
  sumYStarScaled: BigInt64Array; // scaled by 1e9 (max 2700 * 12 * 1e9 = 3.24e13 << 2^63)
  minBStar: Float64Array;
  maxBStar: Float64Array;
  outsideCnt: Int32Array;
  rowCnt: Int32Array;
}

export interface MuBetaLocalAcc {
  // Sparse map keyed by muIdx * BETA_BP_COUNT + betaIdx -> packed stats (150 sigma rows per block)
  keys: Int32Array;
  nStopBig: BigInt64Array;
  nContBig: BigInt64Array;
  sumBStarScaled: BigInt64Array;
  minBStar: Float64Array;
  maxBStar: Float64Array;
  outsideCnt: Int32Array;
  rowCnt: Int32Array;
}

export function createSigmaLambdaAcc(len: number): SigmaLambdaLocalAcc {
  const minB = new Float64Array(len);
  minB.fill(Infinity);
  const maxB = new Float64Array(len);
  maxB.fill(-Infinity);
  return {
    nStopBig: new BigInt64Array(len),
    nContBig: new BigInt64Array(len),
    sumBStarScaled: new BigInt64Array(len),
    sumYStarScaled: new BigInt64Array(len),
    minBStar: minB,
    maxBStar: maxB,
    outsideCnt: new Int32Array(len),
    rowCnt: new Int32Array(len),
  };
}

export function processClassifyBlock(
  blockOrderIdx: number,
  blockId: number,
  sIndices: Int32Array,
  lIndices: Int32Array,
  ny: number,
  invScale: number,
  sampleStride: number,
  anchorStride: number,
  collectAtlas: boolean,
  slAcc: SigmaLambdaLocalAcc | null,
  mbStopMap: Map<number, bigint> | null,
  mbContMap: Map<number, bigint> | null,
  mbSumBMap: Map<number, bigint> | null,
  mbMinBMap: Map<number, number> | null,
  mbMaxBMap: Map<number, number> | null,
  mbOutMap: Map<number, number> | null,
  mbCntMap: Map<number, number> | null,
  cw: ComplexWorkspace,
): ClassifyBlockSummary {
  const { ir, id } = decodeBlockId(blockId);
  const rBp = rBpAt(ir);
  const dBp = deltaBpAt(id);
  const muBp = rBp - dBp;
  const muIdx = (muBp - MU_BP_MIN) / MU_BP_STEP;

  const nS = sIndices.length;
  const nL = lIndices.length;

  const rowHasher = new Fnv1a64();
  const blockHasher = new Fnv1a64();
  const repRowHasher = new Fnv1a64();
  // One sigma-column hasher per lambda index for compact PLB_REPARAM (H9) verification.
  const repColHi = new Uint32Array(nL);
  const repColLo = new Uint32Array(nL);
  const repColHashers: Fnv1a64[] = new Array(nL);
  for (let li = 0; li < nL; li++) repColHashers[li] = new Fnv1a64();

  const prevBStarByL = new Float64Array(nL);
  prevBStarByL.fill(-1.0);
  const h4OkByL = new Uint8Array(nL);
  h4OkByL.fill(1);

  let blockStop = 0n;
  let blockCont = 0n;
  let rowsProcessed = 0;
  let outsideCount = 0;
  let nBoundaryFixedTotal = 0;
  let maxA1 = 0.0;
  let maxA2 = 0.0;
  let maxA3 = 0.0;
  let maxA4 = 0.0;
  let maxA10 = 0.0;
  let h3Pass = 0;
  let h3Total = 0;
  let h8Viol = 0;
  let nonFiniteCount = 0;
  let badPhysCount = 0;
  const samples: SampleRowRecord[] = [];

  for (let si = 0; si < nS; si++) {
    const is = sIndices[si];
    const sBp = sigmaBpAt(is);
    let prevBStarLam = Infinity;
    let h3StrictDec = true;

    for (let li = 0; li < nL; li++) {
      const il = lIndices[li];
      const lBp = lambdaBpAt(il);
      const betaBp = lBp + dBp;
      const rowId = encodeRowId(ir, id, is, il);

      const sol = solveRussianFromBp(muBp, betaBp, sBp, invScale);
      const cls = onggiRowClassify(sol, ny, invScale);

      // Physical & NaN/Infinity guards (QNT-17 / 22d lesson)
      if (
        !Number.isFinite(sol.gamma1) ||
        !Number.isFinite(sol.gamma2) ||
        !Number.isFinite(sol.bStar) ||
        !Number.isFinite(sol.vAt1)
      ) {
        nonFiniteCount++;
      }
      if (
        sol.beta <= 0.0 ||
        sol.gamma1 >= 0.0 ||
        sol.gamma2 <= 1.0 ||
        sol.bStar < 1.0 ||
        cls.nStop + cls.nCont !== ny
      ) {
        badPhysCount++;
      }

      // Canonical row digest -> block digest (big-endian 8 bytes)
      hashLayerARow(rowHasher, rowId, sol, cls);
      blockHasher.updateU64BE(rowHasher.hi, rowHasher.lo);

      // PLB_REPARAM canonical digest (without row_id) aggregated across sigma per (mu, beta)
      hashReparamRecord(repRowHasher, sol, cls);
      repColHashers[li].updateU64BE(repRowHasher.hi, repRowHasher.lo);

      // BigInt block totals
      const nsB = BigInt(cls.nStop);
      const ncB = BigInt(cls.nCont);
      blockStop += nsB;
      blockCont += ncB;
      rowsProcessed++;
      outsideCount += cls.boundaryOutsideGrid;
      nBoundaryFixedTotal += cls.nBoundaryFixed;

      // Anchors A1, A2 across ALL rows
      const e1 = evalA1Error(sol);
      if (e1 > maxA1) maxA1 = e1;
      const e2 = evalA2Error(sol);
      if (e2 > maxA2) maxA2 = e2;

      // Anchors A3, A4, A10 on every anchorStride-th row (every 50th in full = 2,430,000 rows)
      if (rowId % anchorStride === 0) {
        const e3 = evalA3PdeResidual(sol);
        if (e3 > maxA3) maxA3 = e3;
        const yBr = solveYStarBrent(sol);
        const e4 = Math.abs(Math.exp(yBr - sol.yStar) - 1.0);
        if (e4 > maxA4) maxA4 = e4;
        const e10 = Math.abs(cw.evalPolicyDerivAtB(sol.gamma1, sol.gamma2, sol.u2, sol.bStar, 1e-30));
        if (e10 > maxA10) maxA10 = e10;
      }

      // H3: b* strictly decreasing in lambda along (r, delta, sigma)
      if (li > 0 && !(sol.bStar < prevBStarLam)) {
        h3StrictDec = false;
      }
      prevBStarLam = sol.bStar;

      // H4: b* increasing in sigma along (r, delta, lambda)
      if (si > 0 && !(sol.bStar > prevBStarByL[li])) {
        h4OkByL[li] = 0;
      }
      prevBStarByL[li] = sol.bStar;

      // H8: global optimality across 31 thresholds
      h8Viol += checkH8GlobalOptimality(sol);

      // Atlas accumulation (order-independent BigInt + min/max)
      if (collectAtlas && slAcc !== null) {
        const slIdx = si * nL + li;
        slAcc.nStopBig[slIdx] += nsB;
        slAcc.nContBig[slIdx] += ncB;
        const bScaled = BigInt(Math.round(sol.bStar * 10000.0));
        const yScaled = BigInt(Math.round(sol.yStar * 1_000_000_000.0));
        slAcc.sumBStarScaled[slIdx] += bScaled;
        slAcc.sumYStarScaled[slIdx] += yScaled;
        if (sol.bStar < slAcc.minBStar[slIdx]) slAcc.minBStar[slIdx] = sol.bStar;
        if (sol.bStar > slAcc.maxBStar[slIdx]) slAcc.maxBStar[slIdx] = sol.bStar;
        slAcc.outsideCnt[slIdx] += cls.boundaryOutsideGrid;
        slAcc.rowCnt[slIdx] += 1;

        if (mbStopMap && mbContMap && mbSumBMap && mbMinBMap && mbMaxBMap && mbOutMap && mbCntMap) {
          const betaIdx = (betaBp - BETA_BP_MIN) / BETA_BP_STEP;
          const mbKey = muIdx * BETA_BP_COUNT + betaIdx;
          mbStopMap.set(mbKey, (mbStopMap.get(mbKey) ?? 0n) + nsB);
          mbContMap.set(mbKey, (mbContMap.get(mbKey) ?? 0n) + ncB);
          mbSumBMap.set(mbKey, (mbSumBMap.get(mbKey) ?? 0n) + bScaled);
          const curMin = mbMinBMap.get(mbKey);
          if (curMin === undefined || sol.bStar < curMin) mbMinBMap.set(mbKey, sol.bStar);
          const curMax = mbMaxBMap.get(mbKey);
          if (curMax === undefined || sol.bStar > curMax) mbMaxBMap.set(mbKey, sol.bStar);
          mbOutMap.set(mbKey, (mbOutMap.get(mbKey) ?? 0) + cls.boundaryOutsideGrid);
          mbCntMap.set(mbKey, (mbCntMap.get(mbKey) ?? 0) + 1);
        }
      }

      // Deterministic sample rows
      if (sampleStride > 0 && rowId % sampleStride === 0) {
        samples.push({
          rowId,
          rBp,
          dBp,
          sBp,
          lBp,
          muBp,
          betaBp,
          gamma1: sol.gamma1,
          gamma2: sol.gamma2,
          bStar: sol.bStar,
          nStop: cls.nStop,
          nCont: cls.nCont,
          nBoundaryFixed: cls.nBoundaryFixed,
          boundaryOutsideGrid: cls.boundaryOutsideGrid,
          fuzzyPred: sol.fuzzyPred,
        });
      }
    }

    h3Total++;
    if (h3StrictDec) h3Pass++;
  }

  let h4Pass = 0;
  for (let li = 0; li < nL; li++) {
    if (h4OkByL[li] === 1) h4Pass++;
    repColHi[li] = repColHashers[li].hi;
    repColLo[li] = repColHashers[li].lo;
  }

  const reparamSigs: ReparamBlockSig[] = new Array(nL);
  for (let li = 0; li < nL; li++) {
    const betaBp = lambdaBpAt(lIndices[li]) + dBp;
    reparamSigs[li] = {
      muIdx,
      betaIdx: (betaBp - BETA_BP_MIN) / BETA_BP_STEP,
      sigDigestHi: repColHi[li],
      sigDigestLo: repColLo[li],
    };
  }

  return {
    blockOrderIdx,
    blockId,
    digestHi: blockHasher.hi,
    digestLo: blockHasher.lo,
    nStopStr: blockStop.toString(10),
    nContStr: blockCont.toString(10),
    rowsProcessed,
    outsideCount,
    nBoundaryFixedTotal,
    maxA1,
    maxA2,
    maxA3,
    maxA4,
    maxA10,
    h3Pass,
    h3Total,
    h4Pass,
    h4Total: nL,
    h8Viol,
    nonFiniteCount,
    badPhysCount,
    reparamSigs,
    samples,
  };
}

export function processBruteforceRow(
  rowId: number,
  seed: number,
  ny: number,
  invScale: number,
  winLen: number,
): BruteforceRowResult {
  const sol = solveRussianFromRowId(rowId, invScale);
  const cls = onggiRowClassify(sol, ny, invScale);
  return onggiRowBruteforce(rowId, seed, sol, cls, ny, invScale, winLen);
}

export interface McJobDescriptor {
  jobIdx: number;
  kind: 'conv' | 'anchor';
  s12Idx: number;
  rowId: number;
  sizeIdx: number; // 0..2 for conv, -1 for anchor
  streamIdx: number; // 0..15 for conv, 0..1 (startIdx) for anchor
  nPaths: number;
  psi0: number;
}

export interface McJobResult {
  jobIdx: number;
  kind: 'conv' | 'anchor';
  s12Idx: number;
  rowId: number;
  sizeIdx: number;
  streamIdx: number;
  nPaths: number;
  psi0: number;
  stats: McRunStats;
}

export function buildLayerCMcJobs(s12RowIds: number[], fullMode: boolean, invScale: number): McJobDescriptor[] {
  const sizes = fullMode ? MC_CONV_SIZES_FULL : MC_CONV_SIZES_SMALL;
  const anchPaths = fullMode ? MC_ANCHOR_PATHS_FULL : MC_ANCHOR_PATHS_SMALL;
  const jobs: McJobDescriptor[] = [];
  let jobIdx = 0;

  // 12 x 3 x 16 = 576 convergence jobs (psi0 = 1)
  for (let si = 0; si < s12RowIds.length; si++) {
    const rowId = s12RowIds[si];
    for (let sz = 0; sz < sizes.length; sz++) {
      for (let st = 0; st < MC_CONV_STREAMS; st++) {
        jobs.push({
          jobIdx: jobIdx++,
          kind: 'conv',
          s12Idx: si,
          rowId,
          sizeIdx: sz,
          streamIdx: st,
          nPaths: sizes[sz],
          psi0: 1.0,
        });
      }
    }
  }

  // 12 x 2 = 24 anchor A6 jobs (psi0 in {1, (1 + b*)/2})
  for (let si = 0; si < s12RowIds.length; si++) {
    const rowId = s12RowIds[si];
    const sol = solveRussianFromRowId(rowId, invScale);
    const starts = [1.0, 0.5 * (1.0 + sol.bStar)];
    for (let k = 0; k < 2; k++) {
      jobs.push({
        jobIdx: jobIdx++,
        kind: 'anchor',
        s12Idx: si,
        rowId,
        sizeIdx: -1,
        streamIdx: k,
        nPaths: anchPaths,
        psi0: starts[k],
      });
    }
  }
  return jobs;
}

export function executeMcJob(job: McJobDescriptor, seed: number, invScale: number): McJobResult {
  const sol = solveRussianFromRowId(job.rowId, invScale);
  const [sHi, sLo] =
    job.kind === 'conv'
      ? deriveMcConvSeed(seed, job.s12Idx, job.sizeIdx, job.streamIdx)
      : deriveMcAnchorSeed(seed, job.s12Idx, job.streamIdx);
  const stats = simulateThresholdMC(sol, job.psi0, job.nPaths, sHi, sLo);
  return {
    jobIdx: job.jobIdx,
    kind: job.kind,
    s12Idx: job.s12Idx,
    rowId: job.rowId,
    sizeIdx: job.sizeIdx,
    streamIdx: job.streamIdx,
    nPaths: job.nPaths,
    psi0: job.psi0,
    stats,
  };
}

export { FULL_NL, FULL_NS };
