import { AssetKind, buildAssetProfile } from "./assets.js";
import { CurveParams, nsSpotRate } from "./curve.js";
import {
  computeQuadraticSurplusPred,
  computeRelativeSurplus,
  diffKrd,
  taylorSecondOrderBound,
} from "./immunization.js";
import { computeKrdProfile, KEY_RATES } from "./krd.js";
import { LiabilityKind, buildLiabilityProfile } from "./liabilities.js";
import { McDraws } from "./montecarlo.js";
import { Fnv1a64, fmtFixed } from "./rng.js";
import { DeterministicShocks } from "./shocks.js";

export interface CellSpec {
  cellId: number;
  liab: LiabilityKind;
  asset: AssetKind;
  beta0: number;
  beta1: number;
  beta2: number;
}

export interface CellResult {
  spec: CellSpec;
  pvGapRel: number;
  durationGap: number;
  convexityGap: number;
  varDiff: number;
  surplusParMin: number;
  surplusParMax: number;
  surplusSlopeMin: number;
  surplusSlopeMax: number;
  surplusCurvMin: number;
  surplusCurvMax: number;
  surplusMixMin: number;
  surplusMixMax: number;
  negFracPar: number;
  negFracSlope: number;
  negFracCurv: number;
  negFracMix: number;
  detectorAccLe100: number;
  detectorAccLe50: number;
  detectorAccLe200: number;
  detectorAccAll: number;
  krdMismatchL1: number;
  mcSurplusMean: number;
  mcSurplusSd: number;
  mcNegProb: number;
  zeroShockAbs: number;
  maxTaylorViol: number;
  maxPredErrLe25bp: number;
  parSignMatch100bp: number;
  par100NegOk: boolean;
  par100ZeroOk: boolean;
  negativeRateObserved: boolean;
  scS?: Float64Array;
  scSHat?: Float64Array;
  mcS?: Float64Array;
}

export const LIAB_GRID: readonly LiabilityKind[] = ["L1", "L2", "L3", "L4"];
export const ASSET_GRID: readonly AssetKind[] = ["A1", "A2", "A3", "A4", "A5"];
export const B0_GRID = [0.01, 0.03, 0.05, 0.08] as const;
export const B1_GRID = [-0.02, 0.0, 0.02] as const;
export const B2_GRID = [-0.02, 0.0, 0.02] as const;

export function buildFullGridSpecs(): CellSpec[] {
  const specs: CellSpec[] = [];
  let cid = 0;
  for (const liab of LIAB_GRID) {
    for (const asset of ASSET_GRID) {
      for (const beta0 of B0_GRID) {
        for (const beta1 of B1_GRID) {
          for (const beta2 of B2_GRID) {
            specs.push({ cellId: cid++, liab, asset, beta0, beta1, beta2 });
          }
        }
      }
    }
  }
  return specs;
}

export function buildSmallGridSpecs(): CellSpec[] {
  const specs: CellSpec[] = [];
  let cid = 0;
  for (const liab of ["L1", "L2"] as const) {
    for (const asset of ["A1", "A3", "A5"] as const) {
      for (const beta0 of [0.03, 0.05]) {
        specs.push({ cellId: cid++, liab, asset, beta0, beta1: 0.0, beta2: 0.0 });
      }
    }
  }
  return specs;
}

export function findCellByKey(
  results: CellResult[],
  liab: LiabilityKind,
  asset: AssetKind,
  b0: number,
  b1: number,
  b2: number,
): CellResult {
  const rb0 = Math.round(b0 * 10000);
  const rb1 = Math.round(b1 * 10000);
  const rb2 = Math.round(b2 * 10000);
  for (const r of results) {
    const s = r.spec;
    if (
      s.liab === liab &&
      s.asset === asset &&
      Math.round(s.beta0 * 10000) === rb0 &&
      Math.round(s.beta1 * 10000) === rb1 &&
      Math.round(s.beta2 * 10000) === rb2
    ) {
      return r;
    }
  }
  throw new Error(`Cell not found: ${liab} ${asset} ${b0} ${b1} ${b2}`);
}

export function evaluateSingleCell(
  spec: CellSpec,
  shocks: DeterministicShocks,
  mc: McDraws,
  keepArrays: boolean,
): CellResult {
  const curve: CurveParams = { beta0: spec.beta0, beta1: spec.beta1, beta2: spec.beta2 };
  const liab = buildLiabilityProfile(spec.liab, curve);
  const asset = buildAssetProfile(spec.asset, liab);
  const lKrd = computeKrdProfile(liab);
  const aKrd = computeKrdProfile(asset);
  const { dKrd, dKrc, l1: krdL1 } = diffKrd(aKrd, lKrd);

  const dzSlice = new Float64Array(KEY_RATES.length);
  const scS = keepArrays ? new Float64Array(shocks.count) : undefined;
  const scSHat = keepArrays ? new Float64Array(shocks.count) : undefined;

  let parMin = Infinity, parMax = -Infinity, parNeg = 0, parCnt = 0;
  let slpMin = Infinity, slpMax = -Infinity, slpNeg = 0, slpCnt = 0;
  let crvMin = Infinity, crvMax = -Infinity, crvNeg = 0, crvCnt = 0;
  let mixMin = Infinity, mixMax = -Infinity, mixNeg = 0, mixCnt = 0;

  let detOkAll = 0, detTotAll = 0;
  let detOk50 = 0, detTot50 = 0;
  let detOk100 = 0, detTot100 = 0;
  let detOk200 = 0, detTot200 = 0;

  let zeroShockAbs = 0.0;
  let maxTaylorViol = -1e9;
  let maxPredErrLe25bp = 0.0;
  let parSignMatch100bp = 1;
  let par100NegOk = true;
  let par100ZeroOk = true;
  let negRateObs = false;

  const convGap = asset.convexity - liab.convexity;

  for (let i = 0; i < shocks.count; i++) {
    const kind = shocks.kind[i];
    const db0 = shocks.db0[i];
    const db1 = shocks.db1[i];
    const db2 = shocks.db2[i];
    for (let k = 0; k < KEY_RATES.length; k++) {
      dzSlice[k] = shocks.dzKeys[i * KEY_RATES.length + k];
    }

    const s = computeRelativeSurplus(asset, liab, db0, db1, db2);
    const sHat = computeQuadraticSurplusPred(dKrd, dKrc, dzSlice);
    if (scS) scS[i] = s;
    if (scSHat) scSHat[i] = sHat;

    if (nsSpotRate(1.0, curve) + dzSlice[0] < 0.0) negRateObs = true;
    if (db0 === 0 && db1 === 0 && db2 === 0) {
      zeroShockAbs = Math.max(zeroShockAbs, Math.abs(s));
    }

    const maxNorm = Math.max(Math.abs(db0), Math.abs(db1), Math.abs(db2));
    if (maxNorm <= 0.0025 + 1e-12) {
      maxPredErrLe25bp = Math.max(maxPredErrLe25bp, Math.abs(s - sHat));
    }

    if (kind === 0) {
      parCnt++;
      if (s < parMin) parMin = s;
      if (s > parMax) parMax = s;
      if (s < -1e-12) parNeg++;
      if (Math.abs(db0) <= 0.01 + 1e-12) {
        const rem = Math.abs(s - 0.5 * convGap * db0 * db0);
        const bnd = taylorSecondOrderBound(asset, liab, db0);
        maxTaylorViol = Math.max(maxTaylorViol, rem - bnd);
      }
      if (Math.abs(Math.abs(db0) - 0.01) < 1e-9) {
        if (Math.abs(convGap) > 1e-9) {
          if (Math.sign(s) !== Math.sign(convGap)) parSignMatch100bp = 0;
        }
        if (s >= -1e-12) par100NegOk = false;
        if (Math.abs(s) > 1e-12) par100ZeroOk = false;
      }
    } else if (kind === 1) {
      slpCnt++;
      if (s < slpMin) slpMin = s;
      if (s > slpMax) slpMax = s;
      if (s < -1e-12) slpNeg++;
    } else if (kind === 2) {
      crvCnt++;
      if (s < crvMin) crvMin = s;
      if (s > crvMax) crvMax = s;
      if (s < -1e-12) crvNeg++;
    } else {
      mixCnt++;
      if (s < mixMin) mixMin = s;
      if (s > mixMax) mixMax = s;
      if (s < -1e-12) mixNeg++;
    }

    if (Math.abs(s) > 1e-6) {
      const match = (sHat < 0 && s < 0) || (sHat >= 0 && s >= 0);
      detTotAll++;
      if (match) detOkAll++;
      if (maxNorm <= 0.005 + 1e-12) {
        detTot50++;
        if (match) detOk50++;
      }
      if (maxNorm <= 0.01 + 1e-12) {
        detTot100++;
        if (match) detOk100++;
      }
      if (maxNorm <= 0.02 + 1e-12) {
        detTot200++;
        if (match) detOk200++;
      }
    }
  }

  // Monte Carlo draws
  const mcS = keepArrays ? new Float64Array(mc.count) : undefined;
  let mcSum = 0.0;
  let mcSqSum = 0.0;
  let mcNeg = 0;
  for (let r = 0; r < mc.count; r++) {
    const s = computeRelativeSurplus(asset, liab, mc.db0[r], mc.db1[r], mc.db2[r]);
    if (mcS) mcS[r] = s;
    mcSum += s;
    mcSqSum += s * s;
    if (s < 0.0) mcNeg++;
  }
  const mcMean = mcSum / mc.count;
  const mcVar = Math.max(0.0, (mcSqSum - mc.count * mcMean * mcMean) / Math.max(1, mc.count - 1));

  return {
    spec,
    pvGapRel: Math.abs(asset.pv - liab.pv) / liab.pv,
    durationGap: asset.duration - liab.duration,
    convexityGap: convGap,
    varDiff: asset.timeVariance - liab.timeVariance,
    surplusParMin: parMin,
    surplusParMax: parMax,
    surplusSlopeMin: slpMin,
    surplusSlopeMax: slpMax,
    surplusCurvMin: crvMin,
    surplusCurvMax: crvMax,
    surplusMixMin: mixMin,
    surplusMixMax: mixMax,
    negFracPar: parNeg / parCnt,
    negFracSlope: slpNeg / slpCnt,
    negFracCurv: crvNeg / crvCnt,
    negFracMix: mixNeg / mixCnt,
    detectorAccLe100: detTot100 > 0 ? detOk100 / detTot100 : 1.0,
    detectorAccLe50: detTot50 > 0 ? detOk50 / detTot50 : 1.0,
    detectorAccLe200: detTot200 > 0 ? detOk200 / detTot200 : 1.0,
    detectorAccAll: detTotAll > 0 ? detOkAll / detTotAll : 1.0,
    krdMismatchL1: krdL1,
    mcSurplusMean: mcMean,
    mcSurplusSd: Math.sqrt(mcVar),
    mcNegProb: mcNeg / mc.count,
    zeroShockAbs,
    maxTaylorViol,
    maxPredErrLe25bp,
    parSignMatch100bp,
    par100NegOk,
    par100ZeroOk,
    negativeRateObserved: negRateObs,
    scS,
    scSHat,
    mcS,
  };
}

export function computeGridChecksum(results: CellResult[]): string {
  const h = new Fnv1a64();
  for (const r of results) {
    const s = r.spec;
    const row =
      `${s.cellId},${s.liab},${s.asset},${fmtFixed(s.beta0, 4)},${fmtFixed(s.beta1, 4)},${fmtFixed(s.beta2, 4)},` +
      `${fmtFixed(r.convexityGap, 6)},${fmtFixed(r.surplusParMin, 6)},${fmtFixed(r.surplusParMax, 6)},` +
      `${fmtFixed(r.surplusSlopeMin, 6)},${fmtFixed(r.surplusCurvMin, 6)},${fmtFixed(r.surplusMixMin, 6)},` +
      `${fmtFixed(r.negFracSlope, 6)},${fmtFixed(r.detectorAccLe100, 6)},${fmtFixed(r.krdMismatchL1, 6)},` +
      `${fmtFixed(r.mcSurplusMean, 6)},${fmtFixed(r.mcSurplusSd, 6)},${fmtFixed(r.mcNegProb, 6)}\n`;
    h.updateStr(row);
  }
  return h.hex();
}
