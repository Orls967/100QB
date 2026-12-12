// Pure per-unit task runners shared by both single-threaded execution (workers=1)
// and node:worker_threads workers (workers=2/4/8), guaranteeing bit-identical outputs.

import { blackCallNorm, blackCallQuadSimpson, blackPutNorm } from './black.js';
import { BruteforceRowResult, nunchiRowBruteforce } from './bruteforce.js';
import { RowClassifyWorkspace, nunchiRowClassify } from './classify.js';
import { ComplexWorkspace } from './complex_step.js';
import { PDESurfaceSummary, solveDupirePDE } from './dupire_pde.js';
import { evalLocalVolPriceFormFromRow } from './localvol.js';
import {
  LAYER_C_K_PTS,
  LAYER_C_T_PTS,
  NoiseTaskOutput,
  runNoisePointTask,
} from './noise_fd.js';
import {
  FULL_N_T,
  decodeRowId,
  decodeSurfId,
  evalRawSVIW,
  phiOf,
  ssviSurvivalD,
  ssviToRaw,
  thetaOf,
  thetaPrimeOf,
} from './ssvi_ts.js';
import { Fnv1a64 } from './treehash.js';

export const ATLAS_ETA_GAM_COUNT = 45;     // 9 * 5
export const ATLAS_GAM_TBIN_COUNT = 300;   // 5 * 60 (j=1..1500 in 25-day bins)
export const ATLAS_RHO_GAM_COUNT = 75;     // 15 * 5
export const ATLAS_VVK_COUNT = 120;        // 6 * 5 * 4
export const ATLAS_TOTAL_BUCKETS =
  ATLAS_ETA_GAM_COUNT + ATLAS_GAM_TBIN_COUNT + ATLAS_RHO_GAM_COUNT + ATLAS_VVK_COUNT; // 540

export const OFF_ETA_GAM = 0;
export const OFF_GAM_TBIN = ATLAS_ETA_GAM_COUNT;
export const OFF_RHO_GAM = OFF_GAM_TBIN + ATLAS_GAM_TBIN_COUNT;
export const OFF_VVK = OFF_RHO_GAM + ATLAS_RHO_GAM_COUNT;

export interface SampleRowEntry {
  rowId: number;
  surfId: number;
  j: number;
  T: number;
  eta: number;
  gamma: number;
  rho: number;
  nOk: number;
  nButterfly: number;
  nCalendar: number;
  gMinDet: number;
  kGminDet: number;
  rootsG: number;
  rootsDtw: number;
  detNegR: number;
  detWing: number;
  c1: number;
  c2: number;
  nBoundaryFixed: number;
}

export interface BfClassifierRef {
  bfIdx: number;
  rowId: number;
  nOk: number;
  nButterfly: number;
  nCalendar: number;
  gMinDet: number;
  nBoundaryFixed: number;
}

export interface SurfaceClassifyOutput {
  surfId: number;
  digestHi: number;
  digestLo: number;
  mirrorHi: number;
  mirrorLo: number;
  nOk: number;          // <= 1.5e11, exact in IEEE-754 double
  nButterfly: number;
  nCalendar: number;
  h2CalCells: number;
  h3Viol: number;
  h4Viol: number;
  h5aApplicable: number;
  h5aPass: number;
  h5bApplicable: number;
  h5bPass: number;
  h9SelfMirrorMis: number;
  c2Gt4NoButRows: number;
  c2Gt4TotalRows: number;
  arbOutsideGridOnlyRows: number;
  nBoundaryFixedTotal: number;
  maxA2WingErr: number;
  nonFinite: number;
  boundsViol: number;
  // Per-T-bin sums for this surface (60 bins x 3 classes) -> accumulated into BigInt atlas.
  tBinOk: Float64Array;
  tBinBut: Float64Array;
  tBinCal: Float64Array;
  samples: SampleRowEntry[];
  bfRefs: BfClassifierRef[];
}

export interface ClassifyTaskConfig {
  fullMode: boolean;
  nk: number;
  jList: number[];
  sampleStride: number;
  bfRowMap: Map<number, number>; // rowId -> bfIdx
  collectDumpLines?: boolean;
}

export function classifyOneSurface(
  surfId: number,
  cfg: ClassifyTaskConfig,
  ws: RowClassifyWorkspace,
  surfHasher: Fnv1a64,
  mirrorHasher: Fnv1a64,
  dumpOut?: string[],
): SurfaceClassifyOutput {
  const s = decodeSurfId(surfId);
  const jList = cfg.jList;
  const nk = cfg.nk;
  const nJ = jList.length;

  surfHasher.reset();
  mirrorHasher.reset();

  let sumOk = 0;
  let sumBut = 0;
  let sumCal = 0;
  let h3Viol = 0;
  let h4Viol = 0;
  let h9Self = 0;
  let c2Gt4NoBut = 0;
  let c2Gt4Tot = 0;
  let outOnly = 0;
  let bndFixed = 0;
  let maxA2 = 0.0;
  let nf = 0;
  let bv = 0;

  let seenNeg = false;
  let h5aOk = true;
  let seenZero = false;
  let h5bOk = true;

  const tBinOk = new Float64Array(60);
  const tBinBut = new Float64Array(60);
  const tBinCal = new Float64Array(60);
  const samples: SampleRowEntry[] = [];
  const bfRefs: BfClassifierRef[] = [];

  for (let ji = 0; ji < nJ; ji++) {
    const j = jList[ji];
    const rowId = surfId * FULL_N_T + (j - 1);
    const T = j / 250.0;
    const th = thetaOf(s.v0, s.vinf, s.kappa, T);
    const thp = thetaPrimeOf(s.v0, s.vinf, s.kappa, T);
    const phi = phiOf(s.eta, s.gamma, th);

    nunchiRowClassify(rowId, th, thp, phi, s.rho, s.gamma, nk, ws);

    surfHasher.updateU64BE(ws.digestHi, ws.digestLo);

    // Mirror digest per surface over (j, n_ok, n_butterfly, n_calendar).
    mirrorHasher.updateInt(j); mirrorHasher.updateByte(124);
    mirrorHasher.updateInt(ws.nOk); mirrorHasher.updateByte(124);
    mirrorHasher.updateInt(ws.nButterfly); mirrorHasher.updateByte(124);
    mirrorHasher.updateInt(ws.nCalendar); mirrorHasher.updateByte(10);

    sumOk += ws.nOk;
    sumBut += ws.nButterfly;
    sumCal += ws.nCalendar;

    const tBin = Math.floor((j - 1) / 25);
    tBinOk[tBin] += ws.nOk;
    tBinBut[tBin] += ws.nButterfly;
    tBinCal[tBin] += ws.nCalendar;

    if (ws.a2WingErr > maxA2) maxA2 = ws.a2WingErr;
    nf += ws.nonFinite;
    bv += ws.boundsViol;
    h9Self += ws.selfMirrorMismatch;
    bndFixed += ws.nBoundaryFixed;

    // H3: c1 < 4 && c2 <= 4 => n_butterfly === 0 && det_neg_R === 0.
    if (ws.c1 < 4.0 && ws.c2 <= 4.0) {
      if (ws.nButterfly !== 0 || ws.detNegR !== 0) h3Viol++;
    }
    // H4: c1 > 4 => det_neg_R === 1.
    if (ws.c1 > 4.0) {
      if (ws.detNegR !== 1) h4Viol++;
    }
    // H5 time closure tracking (j is strictly ascending).
    if (ws.detNegR === 1) {
      seenNeg = true;
      if (seenZero) h5bOk = false;
    } else {
      seenZero = true;
      if (seenNeg) h5aOk = false;
    }

    // Measured-not-hypothesis quantities #2 and #3.
    if (ws.c2 > 4.0) {
      c2Gt4Tot++;
      if (ws.nButterfly === 0) c2Gt4NoBut++;
    }
    if (ws.detNegR === 1 && ws.nButterfly === 0) {
      outOnly++;
    }

    if (cfg.sampleStride > 0 && rowId % cfg.sampleStride === 0) {
      samples.push({
        rowId,
        surfId,
        j,
        T,
        eta: s.eta,
        gamma: s.gamma,
        rho: s.rho,
        nOk: ws.nOk,
        nButterfly: ws.nButterfly,
        nCalendar: ws.nCalendar,
        gMinDet: ws.gMinDet,
        kGminDet: ws.kGminDet,
        rootsG: ws.rootsG,
        rootsDtw: ws.rootsDtw,
        detNegR: ws.detNegR,
        detWing: ws.detWing,
        c1: ws.c1,
        c2: ws.c2,
        nBoundaryFixed: ws.nBoundaryFixed,
      });
    }

    const bfIdx = cfg.bfRowMap.get(rowId);
    if (bfIdx !== undefined) {
      bfRefs.push({
        bfIdx,
        rowId,
        nOk: ws.nOk,
        nButterfly: ws.nButterfly,
        nCalendar: ws.nCalendar,
        gMinDet: ws.gMinDet,
        nBoundaryFixed: ws.nBoundaryFixed,
      });
    }

    if (dumpOut !== undefined) {
      dumpOut.push(
        `${rowId},${surfId},${j},${ws.nOk},${ws.nButterfly},${ws.nCalendar},${ws.gMinDet},${ws.kGminDet},${ws.rootsG},${ws.rootsDtw},${ws.detNegR},${ws.detWing},${ws.c1},${ws.c2},${ws.nBoundaryFixed}\n`,
      );
    }
  }

  const h5aApp = s.iGam === 0 || s.iGam === 1 || s.iGam === 2 ? 1 : 0;
  const h5bApp = s.iGam === 4 ? 1 : 0;

  return {
    surfId,
    digestHi: surfHasher.hi,
    digestLo: surfHasher.lo,
    mirrorHi: mirrorHasher.hi,
    mirrorLo: mirrorHasher.lo,
    nOk: sumOk,
    nButterfly: sumBut,
    nCalendar: sumCal,
    h2CalCells: sumCal,
    h3Viol,
    h4Viol,
    h5aApplicable: h5aApp,
    h5aPass: h5aApp && h5aOk ? 1 : 0,
    h5bApplicable: h5bApp,
    h5bPass: h5bApp && h5bOk ? 1 : 0,
    h9SelfMirrorMis: h9Self,
    c2Gt4NoButRows: c2Gt4NoBut,
    c2Gt4TotalRows: c2Gt4Tot,
    arbOutsideGridOnlyRows: outOnly,
    nBoundaryFixedTotal: bndFixed,
    maxA2WingErr: maxA2,
    nonFinite: nf,
    boundsViol: bv,
    tBinOk,
    tBinBut,
    tBinCal,
    samples,
    bfRefs,
  };
}

export function runBruteforceOneRow(
  rowId: number,
  nk: number,
  checkA1: boolean,
  hasher: Fnv1a64,
): BruteforceRowResult {
  const { surfId, j } = decodeRowId(rowId);
  const s = decodeSurfId(surfId);
  const T = j / 250.0;
  const th = thetaOf(s.v0, s.vinf, s.kappa, T);
  const phi = phiOf(s.eta, s.gamma, th);
  return nunchiRowBruteforce(rowId, th, phi, s.rho, s.gamma, nk, checkA1, hasher);
}

export interface A3RowEvalResult {
  maxA3: number;
  maxA4: number;
  maxA6: number;
  maxA10: number;
  pointsCount: number;
  a6Count: number;
  nonFinite: number;
}

// Evaluate A3 (complex-step d_T w), A4 (SSVI vs raw SVI), A6 (v_price vs v_var on g >= 1e-3),
// and A10 (closed survival D vs complex-step -e^{-k} d_k c) on every kStep-th strike of rowId.
export function evalAnchorsA3Row(
  rowId: number,
  nk: number,
  kStep: number,
  cws: ComplexWorkspace,
): A3RowEvalResult {
  const { surfId, j } = decodeRowId(rowId);
  const s = decodeSurfId(surfId);
  const T = j / 250.0;
  const th = thetaOf(s.v0, s.vinf, s.kappa, T);
  const thp = thetaPrimeOf(s.v0, s.vinf, s.kappa, T);
  const phi = phiOf(s.eta, s.gamma, th);
  const raw = ssviToRaw(th, phi, s.rho);
  const oneMinusR2 = 1.0 - s.rho * s.rho;
  const halfNk = 0.5 * nk;
  const nkMinus1 = nk - 1;

  cws.prepareTimeStep(s, T);

  let maxA3 = 0.0;
  let maxA4 = 0.0;
  let maxA6 = 0.0;
  let maxA10 = 0.0;
  let pts = 0;
  let a6Pts = 0;
  let nf = 0;

  for (let i = 0; i < nk; i += kStep) {
    const k = (2 * i - nkMinus1) / halfNk;
    const z = phi * k;
    const zp = z + s.rho;
    const R = Math.sqrt(zp * zp + oneMinusR2);
    const w = 0.5 * th * (1.0 + s.rho * z + R);
    const ratio = s.rho + zp / R;
    const dTwAn = thp * (w / th - 0.5 * s.gamma * phi * k * ratio);
    const dTwCs = cws.evalDTwComplexStep(s.rho, k);
    const e3 = Math.abs(dTwAn - dTwCs) / Math.max(1.0, Math.abs(dTwAn));
    if (!Number.isFinite(e3)) nf++;
    else if (e3 > maxA3) maxA3 = e3;

    const wRaw = evalRawSVIW(raw, k);
    const e4 = Math.abs(w - wRaw) / Math.max(1.0, w);
    if (!Number.isFinite(e4)) nf++;
    else if (e4 > maxA4) maxA4 = e4;

    const lv = evalLocalVolPriceFormFromRow(th, thp, phi, s.rho, s.gamma, k);
    if (lv.g >= 1e-3) {
      a6Pts++;
      const e6 = Math.abs(lv.vPrice - lv.vVar) / Math.max(1e-30, Math.abs(lv.vVar));
      if (!Number.isFinite(e6)) nf++;
      else if (e6 > maxA6) maxA6 = e6;
    }

    const dClosed = ssviSurvivalD(th, phi, s.rho, k);
    const dCs = cws.evalSurvivalComplexStep(th, phi, s.rho, k);
    const e10 = Math.abs(dClosed - dCs);
    if (!Number.isFinite(e10)) nf++;
    else if (e10 > maxA10) maxA10 = e10;

    pts++;
  }

  return { maxA3, maxA4, maxA6, maxA10, pointsCount: pts, a6Count: a6Pts, nonFinite: nf };
}

export function evalA7PairRange(
  idxStart: number,
  idxEnd: number,
  nkA7: number,
  nwA7: number,
  nSimp: number,
): number {
  let maxErr = 0.0;
  for (let idx = idxStart; idx < idxEnd; idx++) {
    const ik = Math.floor(idx / nwA7);
    const iw = idx % nwA7;
    const kv = -2.0 + (4.0 * ik) / (nkA7 - 1);
    const wv = 0.005 + (0.795 * iw) / (nwA7 - 1);
    const cAn = blackCallNorm(kv, wv);
    const pAn = blackPutNorm(kv, wv);
    const cQd = blackCallQuadSimpson(kv, wv, nSimp);
    const eQd = Math.abs(cAn - cQd);
    const ePcp = Math.abs(cAn - pAn - (1.0 - Math.exp(kv)));
    if (eQd > maxErr) maxErr = eQd;
    if (ePcp > maxErr) maxErr = ePcp;
  }
  return maxErr;
}

export function runPDEOneSurface(surfId: number): PDESurfaceSummary {
  const s = decodeSurfId(surfId);
  const coarse = solveDupirePDE(s, 'coarse', 0.004, 1.0 / 500.0);
  const fine = solveDupirePDE(s, 'fine', 0.002, 1.0 / 1000.0);
  const orderLog2 = fine.maxAbsErr > 0.0 ? Math.log2(coarse.maxAbsErr / fine.maxAbsErr) : Number.NaN;
  return { surfId, coarse, fine, orderLog2 };
}

export function runNoiseOneTask(
  surfId: number,
  ptIdx: number,
  seed: number,
  nStreams: number,
): NoiseTaskOutput {
  const s = decodeSurfId(surfId);
  const tIdx = Math.floor(ptIdx / LAYER_C_K_PTS.length);
  const kIdx = ptIdx % LAYER_C_K_PTS.length;
  return runNoisePointTask(s, ptIdx, LAYER_C_K_PTS[kIdx], LAYER_C_T_PTS[tIdx], seed, nStreams);
}
