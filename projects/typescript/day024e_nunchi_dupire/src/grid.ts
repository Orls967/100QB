// Grid builder (full vs mini), end-to-end bundle execution, worker parity check, and row cell dumper.

import * as fs from 'node:fs';
import { performance } from 'node:perf_hooks';
import { PDESurfaceSummary } from './dupire_pde.js';
import {
  LAYER_C_EPSS,
  LAYER_C_HS,
  LAYER_C_K_PTS,
  LAYER_C_T_PTS,
  NoiseCellRecord,
  NoiseCurveSummary,
  NoisePointHStarSlope,
  hashNoiseRecords,
} from './noise_fd.js';
import {
  BruteforceStageResult,
  ClassifyStageResult,
  runBruteforceStage,
  runClassifyStage,
  runNoiseStage,
  runPDEStage,
} from './pool.js';
import {
  FULL_A1_STRIDE,
  FULL_BF_STRIDE,
  FULL_N_K,
  FULL_N_T,
  FULL_SAMPLE_STRIDE,
  FULL_SURFACES,
  decodeRowId,
  decodeSurfId,
  encodeSurfId,
  evalSSVIPoint,
  phiOf,
  selectSFreeAndS12,
  thetaOf,
} from './ssvi_ts.js';
import { Fnv1a64, combineFourBE, digestPairToHex } from './treehash.js';

export interface LayerBResult {
  surfaces: PDESurfaceSummary[];
  digestHi: number;
  digestLo: number;
  maxFineErr: number;
  h6PassCount: number;
  nonFinite: number;
  boundsViol: number;
  elapsedSec: number;
}

export interface LayerCResult {
  records: NoiseCellRecord[];
  curves: NoiseCurveSummary[];
  hStarPoints: NoisePointHStarSlope[];
  digestHi: number;
  digestLo: number;
  minAmp: number;
  totalReps: number;
  totalFdInvalid: number;
  h7Pass: number;
  h8Pass: number;
  h10Pass: number;
  fdInvalidByGrid: number[][]; // [epsIdx][hIdx]
  nonFinite: number;
  elapsedSec: number;
}

export interface FullRunBundle {
  fullMode: boolean;
  nk: number;
  sFreeCount: number;
  s12Ids: number[];
  classify: ClassifyStageResult;
  bruteforce: BruteforceStageResult;
  h1MismatchedRows: number;
  h1MaxGminDiff: number;
  layerB: LayerBResult;
  layerC: LayerCResult;
  gridChecksumHi: number;
  gridChecksumLo: number;
  gridChecksumHex: string;
}

export function buildSurfaceGrid(fullMode: boolean): {
  surfIds: Int32Array;
  jList: number[];
  nk: number;
  sampleStride: number;
  bfRowIds: Int32Array;
  a1Flags: Uint8Array;
  a3RowIds: Int32Array;
} {
  if (fullMode) {
    const surfIds = new Int32Array(FULL_SURFACES);
    for (let i = 0; i < FULL_SURFACES; i++) surfIds[i] = i;
    const jList: number[] = [];
    for (let j = 1; j <= FULL_N_T; j++) jList.push(j);

    const nBf = 2430; // 121,500,000 / 50,000
    const bfRowIds = new Int32Array(nBf);
    const a1Flags = new Uint8Array(nBf);
    const a3RowIds = new Int32Array(243);
    let a3Pos = 0;
    for (let b = 0; b < nBf; b++) {
      const rid = b * FULL_BF_STRIDE;
      bfRowIds[b] = rid;
      if (rid % FULL_A1_STRIDE === 0) {
        a1Flags[b] = 1;
        a3RowIds[a3Pos++] = rid;
      }
    }
    return {
      surfIds,
      jList,
      nk: FULL_N_K,
      sampleStride: FULL_SAMPLE_STRIDE,
      bfRowIds,
      a1Flags,
      a3RowIds,
    };
  }

  // Mini-grid (SPEC Section 2.3): 270 surfaces x 5 T x 200,000 k = 270M cells; BF on all 1,350 rows.
  const etas = [0, 4, 8];
  const gams = [0, 2, 4];
  const v0s = [0, 5];
  const vinfs = [2];
  const kaps = [1];
  const sList: number[] = [];
  for (const ie of etas) {
    for (const ig of gams) {
      for (const iv0 of v0s) {
        for (const ivi of vinfs) {
          for (const ik of kaps) {
            for (let ir = 0; ir < 15; ir++) {
              sList.push(encodeSurfId(ie, ig, iv0, ivi, ik, ir));
            }
          }
        }
      }
    }
  }
  const surfIds = Int32Array.from(sList);
  const jList = [1, 10, 50, 250, 1500];
  const bfList: number[] = [];
  for (const sid of sList) {
    for (const j of jList) {
      bfList.push(sid * FULL_N_T + (j - 1));
    }
  }
  const bfRowIds = Int32Array.from(bfList);
  const a1Flags = new Uint8Array(bfRowIds.length);
  const a3List: number[] = [];
  for (let i = 0; i < bfRowIds.length; i++) {
    if (i % 10 === 0) {
      a1Flags[i] = 1;
      a3List.push(bfRowIds[i]);
    }
  }
  return {
    surfIds,
    jList,
    nk: 200_000,
    sampleStride: 1, // sample all 1,350 rows in small mode
    bfRowIds,
    a1Flags,
    a3RowIds: Int32Array.from(a3List),
  };
}

function hashLayerB(surfaces: readonly PDESurfaceSummary[]): [number, number] {
  const h = new Fnv1a64();
  for (const s of surfaces) {
    h.updateInt(s.surfId); h.updateByte(124);
    h.updateHexDouble(s.coarse.maxAbsErr); h.updateByte(124);
    h.updateHexDouble(s.fine.maxAbsErr); h.updateByte(124);
    h.updateHexDouble(s.orderLog2); h.updateByte(124);
    for (const sn of s.fine.snapshots) {
      h.updateHexDouble(sn.T); h.updateByte(124);
      h.updateHexDouble(sn.maxAbsErr); h.updateByte(124);
    }
    h.updateByte(10);
  }
  return [h.hi, h.lo];
}

export async function runNunchiBundle(
  fullMode: boolean,
  seed: number,
  workers: number,
  logProgress: boolean,
  shuffledSurfIds?: Int32Array,
  dumpRowsPath?: string,
): Promise<FullRunBundle> {
  const grid = buildSurfaceGrid(fullMode);
  const surfIds = shuffledSurfIds ?? grid.surfIds;

  let dumpFd: number | undefined;
  if (dumpRowsPath) {
    dumpFd = fs.openSync(dumpRowsPath, 'w');
    fs.writeSync(
      dumpFd,
      'row_id,surf_id,j,n_ok,n_butterfly,n_calendar,g_min_det,k_gmin_det,roots_g,roots_dtw,det_neg_R,det_wing,c1,c2,n_boundary_fixed\n',
    );
  }

  const classify = await runClassifyStage(
    surfIds,
    grid.jList,
    grid.nk,
    fullMode,
    grid.sampleStride,
    Array.from(grid.bfRowIds),
    workers,
    logProgress,
    dumpFd !== undefined
      ? (lines: string[]) => {
          fs.writeSync(dumpFd as number, lines.join(''));
        }
      : undefined,
  );
  if (dumpFd !== undefined) fs.closeSync(dumpFd);

  const bruteforce = await runBruteforceStage(
    grid.bfRowIds,
    grid.a1Flags,
    grid.nk,
    workers,
    logProgress,
  );

  // H1: exact cell-by-cell comparison between classifier and brute force across all BF rows.
  let h1Mis = 0;
  let h1MaxGminDiff = 0.0;
  const refByRow = new Map<number, (typeof classify.bfRefs)[number]>();
  for (const r of classify.bfRefs) refByRow.set(r.rowId, r);
  for (const bf of bruteforce.rows) {
    const cr = refByRow.get(bf.rowId);
    if (
      !cr ||
      cr.nOk !== bf.nOk ||
      cr.nButterfly !== bf.nButterfly ||
      cr.nCalendar !== bf.nCalendar
    ) {
      h1Mis++;
    }
    if (cr) {
      const dg = Math.abs(cr.gMinDet - bf.gMinBf);
      if (dg > h1MaxGminDiff) h1MaxGminDiff = dg;
    }
  }

  // Layer B: Forward Dupire PDE on S12 (or 2 surfaces in small mode).
  const { sFree, s12 } = selectSFreeAndS12();
  const bSurfs = fullMode ? s12 : [s12[0], s12[s12.length - 1]];
  const tb0 = performance.now();
  const pdeSummaries = await runPDEStage(Int32Array.from(bSurfs), workers);
  const tbSec = (performance.now() - tb0) / 1000.0;
  let maxFineErr = 0.0;
  let h6Pass = 0;
  let bNf = 0;
  let bBv = 0;
  for (const p of pdeSummaries) {
    if (p.fine.maxAbsErr > maxFineErr) maxFineErr = p.fine.maxAbsErr;
    if (p.orderLog2 >= 1.5 && p.orderLog2 <= 2.5) h6Pass++;
    bNf += p.coarse.nonFinite + p.fine.nonFinite;
    bBv += p.coarse.boundsViol + p.fine.boundsViol;
  }
  const [bDigHi, bDigLo] = hashLayerB(pdeSummaries);
  const layerB: LayerBResult = {
    surfaces: pdeSummaries,
    digestHi: bDigHi,
    digestLo: bDigLo,
    maxFineErr,
    h6PassCount: h6Pass,
    nonFinite: bNf,
    boundsViol: bBv,
    elapsedSec: tbSec,
  };
  if (logProgress) {
    console.log(`[stage_b_pde] DONE ${pdeSummaries.length} surfaces (${tbSec.toFixed(2)}s)`);
  }

  // Layer C: Noise amplification curve on S12 x 8 (k, T) points (or 2 surfaces x 8 pts x 16 streams in small).
  const tc0 = performance.now();
  const cSurfs = fullMode ? s12 : [s12[0], s12[s12.length - 1]];
  const cStreams = fullMode ? 64 : 16;
  const nPts = LAYER_C_K_PTS.length * LAYER_C_T_PTS.length;
  const cSurfArr = new Int32Array(cSurfs.length * nPts);
  const cPtArr = new Int32Array(cSurfs.length * nPts);
  let pos = 0;
  for (const sid of cSurfs) {
    for (let pt = 0; pt < nPts; pt++) {
      cSurfArr[pos] = sid;
      cPtArr[pos] = pt;
      pos++;
    }
  }
  const cOutputs = await runNoiseStage(cSurfArr, cPtArr, seed, cStreams, workers);
  const tcSec = (performance.now() - tc0) / 1000.0;

  const allRecords: NoiseCellRecord[] = [];
  const allCurves: NoiseCurveSummary[] = [];
  const allHStarPts: NoisePointHStarSlope[] = [];
  const fdInvalidByGrid: number[][] = LAYER_C_EPSS.map(() => LAYER_C_HS.map(() => 0));
  let minAmp = 1e300;
  let totalReps = 0;
  let totalFdInv = 0;
  let h7Pass = 0;
  let h8Pass = 0;
  let h10Pass = 0;
  let cNf = 0;

  for (const out of cOutputs) {
    if (out.minAmp < minAmp) minAmp = out.minAmp;
    totalReps += out.totalReps;
    totalFdInv += out.totalFdInvalid;
    cNf += out.nonFinite;
    for (const r of out.records) {
      allRecords.push(r);
      fdInvalidByGrid[r.epsIdx][r.hIdx] += r.fdInvalid;
    }
    for (const cv of out.curves) {
      allCurves.push(cv);
      if (cv.monotoneDown) h7Pass++;
      if (cv.ampSlope >= -2.5 && cv.ampSlope <= -1.5) h8Pass++;
    }
    allHStarPts.push(out.hStarPoint);
    if (out.hStarPoint.hStarSlope >= 0.15 && out.hStarPoint.hStarSlope <= 0.35) h10Pass++;
  }
  const [cDigHi, cDigLo] = hashNoiseRecords(allRecords);
  const layerC: LayerCResult = {
    records: allRecords,
    curves: allCurves,
    hStarPoints: allHStarPts,
    digestHi: cDigHi,
    digestLo: cDigLo,
    minAmp,
    totalReps,
    totalFdInvalid: totalFdInv,
    h7Pass,
    h8Pass,
    h10Pass,
    fdInvalidByGrid,
    nonFinite: cNf,
    elapsedSec: tcSec,
  };
  if (logProgress) {
    console.log(`[stage_c_noise] DONE ${totalReps} reps (${tcSec.toFixed(2)}s)`);
  }

  const [gHi, gLo] = combineFourBE(
    classify.digestHi, classify.digestLo,
    bruteforce.digestHi, bruteforce.digestLo,
    layerB.digestHi, layerB.digestLo,
    layerC.digestHi, layerC.digestLo,
  );

  return {
    fullMode,
    nk: grid.nk,
    sFreeCount: sFree.length,
    s12Ids: s12,
    classify,
    bruteforce,
    h1MismatchedRows: h1Mis,
    h1MaxGminDiff,
    layerB,
    layerC,
    gridChecksumHi: gHi,
    gridChecksumLo: gLo,
    gridChecksumHex: digestPairToHex(gHi, gLo),
  };
}

export async function runMiniChecksum(
  seed: number,
  workers: number,
  shuffledSurfIds?: Int32Array,
): Promise<string> {
  const b = await runNunchiBundle(false, seed, workers, false, shuffledSurfIds);
  return b.gridChecksumHex;
}

export async function checkWorkerParity1248(seed: number): Promise<{ match: boolean; hash: string }> {
  const h1 = await runMiniChecksum(seed, 1);
  const h2 = await runMiniChecksum(seed, 2);
  const h4 = await runMiniChecksum(seed, 4);
  const h8 = await runMiniChecksum(seed, 8);
  return { match: h1 === h2 && h2 === h4 && h4 === h8, hash: h1 };
}

export function dumpRowCellsSlice(rowId: number, i0: number, count: number): void {
  const { surfId, j } = decodeRowId(rowId);
  const s = decodeSurfId(surfId);
  const T = j / 250.0;
  const th = thetaOf(s.v0, s.vinf, s.kappa, T);
  const phi = phiOf(s.eta, s.gamma, th);
  const halfNk = 0.5 * FULL_N_K;
  const M = FULL_N_K - 1;
  process.stdout.write('i,k,w,w1,w2,d_theta_w,g_durrleman,g_gatheral,class\n');
  const end = Math.min(FULL_N_K, i0 + count);
  for (let i = Math.max(0, i0); i < end; i++) {
    const k = (2 * i - M) / halfNk;
    const ev = evalSSVIPoint(th, phi, s.rho, s.gamma, k);
    const cls = ev.dThetaW <= 0.0 ? 'calendar' : ev.gDurrleman <= 0.0 ? 'butterfly' : 'ok';
    process.stdout.write(
      `${i},${k.toFixed(10)},${ev.w.toPrecision(12)},${ev.w1.toPrecision(12)},${ev.w2.toPrecision(12)},${ev.dThetaW.toPrecision(12)},${ev.gDurrleman.toPrecision(12)},${ev.gGatheral.toPrecision(12)},${cls}\n`,
    );
  }
}
