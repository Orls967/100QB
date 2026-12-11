import { buildAssetProfile } from "./assets.js";
import { CurveParams, nsForwardAnalytic, nsSpotFromForwardQuad, nsSpotRate } from "./curve.js";
import { CellResult, evaluateSingleCell, findCellByKey } from "./grid.js";
import { computeRelativeSurplus } from "./immunization.js";
import { computeKrdProfile, hatLoading } from "./krd.js";
import { buildLiabilityProfile } from "./liabilities.js";
import { McDraws } from "./montecarlo.js";
import { fmtFixed, invNormalCdf } from "./rng.js";
import { DeterministicShocks } from "./shocks.js";

export const SE_FLOOR = 1e-12;
export const TOL_A10 = 5e-3;

export interface AnchorEntry {
  id: string;
  kind: "anchor";
  description: string;
  anchor_value: number;
  estimate: number;
  abs_error: number;
  tolerance: number;
  method: "exact" | "analytic" | "independent_method";
  passed: boolean;
  status: string;
}

export interface HypothesisEntry {
  id: string;
  description: string;
  passed: boolean;
  status: string;
  se?: number;
  t_stat?: number;
  cohen_d?: number;
  detail: string;
}

export interface CriterionEntry {
  id: string;
  description: string;
  status: string;
  measured: string;
  threshold: string;
  kind?: "anchor";
  anchor_value?: number;
  estimate?: number;
  abs_error?: number;
  tolerance?: number;
  method?: string;
}

export interface VacuousFlag {
  criterion: string;
  trigger: string;
}

export function isVacuousStat(se: number, tStat: number, cohenD: number): boolean {
  if (!Number.isFinite(se) || !Number.isFinite(tStat) || !Number.isFinite(cohenD)) return true;
  if (se < SE_FLOOR) return true;
  if (Math.abs(tStat) > 1000.0) return true;
  if (Math.abs(cohenD) > 50.0) return true;
  return false;
}

export function runVacuousDetectorProbes(): number {
  let p = 0;
  if (isVacuousStat(1e-15, 2.0, 0.5)) p++;
  if (isVacuousStat(0.01, 1500.0, 2.0)) p++;
  if (isVacuousStat(0.01, 10.0, 60.0)) p++;
  return p;
}

export function evaluateCriterion(
  id: string,
  description: string,
  measured: string,
  threshold: string,
  tierState: number,
  isVacuous: boolean = false,
  anchorData?: AnchorEntry,
): CriterionEntry {
  let status = "belum tercapai";
  if (isVacuous) status = "hampa";
  else if (tierState === 2) status = "tercapai";
  else if (tierState === 1) status = "sebagian";

  const entry: CriterionEntry = { id, description, status, measured, threshold };
  if (anchorData) {
    entry.kind = "anchor";
    entry.anchor_value = anchorData.anchor_value;
    entry.estimate = anchorData.estimate;
    entry.abs_error = anchorData.abs_error;
    entry.tolerance = anchorData.tolerance;
    entry.method = anchorData.method;
  }
  return entry;
}

function makeAnchor(
  id: string,
  description: string,
  anchorVal: number,
  estimate: number,
  tolerance: number,
  method: "exact" | "analytic" | "independent_method",
): AnchorEntry {
  const absErr = Math.abs(estimate - anchorVal);
  const passed = Number.isFinite(absErr) && absErr <= tolerance;
  return {
    id,
    kind: "anchor",
    description,
    anchor_value: anchorVal,
    estimate,
    abs_error: absErr,
    tolerance,
    method,
    passed,
    status: passed ? "tercapai" : "belum tercapai",
  };
}

export function checkPhysicalBounds(results: CellResult[]): { ok: boolean; msg: string } {
  for (const r of results) {
    const vals = [
      r.pvGapRel, r.durationGap, r.convexityGap, r.surplusParMin, r.surplusParMax,
      r.surplusSlopeMin, r.surplusCurvMin, r.surplusMixMin, r.detectorAccLe100,
      r.krdMismatchL1, r.mcSurplusMean, r.mcSurplusSd, r.mcNegProb,
    ];
    for (const v of vals) {
      if (!Number.isFinite(v)) return { ok: false, msg: `non_finite cell=${r.spec.cellId}` };
    }
  }
  return { ok: true, msg: "ok" };
}

export function evaluateAll(
  results: CellResult[],
  shocks: DeterministicShocks,
  mc: McDraws,
  parity1v4Ok: boolean,
  runsEqual: boolean,
  specSha256: string,
  trackedFilesCount: number,
  tscClean: boolean,
): {
  anchors: AnchorEntry[];
  hypotheses: HypothesisEntry[];
  vacuousFlags: VacuousFlag[];
  criteria: CriterionEntry[];
  crnBitOk: boolean;
  failConditions: Record<string, boolean>;
  negRateObserved: boolean;
} {
  const zCrit = invNormalCdf(1.0 - 0.05 / 20.0);
  const zCritA = invNormalCdf(1.0 - 0.05 / 2.0);
  const anchors: AnchorEntry[] = [];
  const vacuousFlags: VacuousFlag[] = [];

  // A1: Closed-form D and C vs central finite difference on delta
  let maxDRelErr = 0.0;
  let maxCRelErr = 0.0;
  const hD = 1e-5;
  for (const r of results) {
    const curve: CurveParams = { beta0: r.spec.beta0, beta1: r.spec.beta1, beta2: r.spec.beta2 };
    const liab = buildLiabilityProfile(r.spec.liab, curve);
    const asset = buildAssetProfile(r.spec.asset, liab);
    for (const prof of [liab, asset]) {
      const pvAt = (d: number): number => {
        let s = 0.0;
        for (let i = 0; i < prof.times.length; i++) s += prof.weights[i] * Math.exp(-d * prof.times[i]);
        return s;
      };
      const dNum = -(pvAt(hD) - pvAt(-hD)) / (2.0 * hD);
      const cNum = (pvAt(hD) - 2.0 * pvAt(0.0) + pvAt(-hD)) / (hD * hD);
      maxDRelErr = Math.max(maxDRelErr, Math.abs(dNum - prof.duration) / Math.max(1.0, prof.duration));
      maxCRelErr = Math.max(maxCRelErr, Math.abs(cNum - prof.convexity) / Math.max(1.0, prof.convexity));
    }
  }
  const a1Val = maxDRelErr <= 1e-7 && maxCRelErr <= 1e-5 ? maxCRelErr : Math.max(maxDRelErr * 100, maxCRelErr);
  anchors.push(makeAnchor("A1_DurationConvexityFD", "Closed-form D & C vs central FD across 720 cells", 0.0, a1Val, 1e-5, "analytic"));

  // A2: Asset construction PV & D gaps
  let maxPvGap = 0.0;
  let maxDGap = 0.0;
  for (const r of results) {
    maxPvGap = Math.max(maxPvGap, r.pvGapRel);
    maxDGap = Math.max(maxDGap, Math.abs(r.durationGap));
  }
  const a2Val = maxPvGap <= 1e-13 && maxDGap <= 1e-10 ? maxDGap : Math.max(maxPvGap * 1e3, maxDGap);
  anchors.push(makeAnchor("A2_AssetConstruction", "Max |PV_A-PV_L|/PV_L and |D_A-D_L| across 720 cells", 0.0, a2Val, 1e-10, "exact"));

  // A3: Convexity identity C_A - C_L = Var_A - Var_L
  let maxA3 = 0.0;
  for (const r of results) maxA3 = Math.max(maxA3, Math.abs(r.convexityGap - r.varDiff));
  anchors.push(makeAnchor("A3_ConvexityVarIdentity", "C_A - C_L = Var_A(t) - Var_L(s) across 720 cells", 0.0, maxA3, 1e-10, "exact"));

  // A4: Zero shock S == 0
  let maxA4 = 0.0;
  for (const r of results) maxA4 = Math.max(maxA4, r.zeroShockAbs);
  anchors.push(makeAnchor("A4_ZeroShockPlacebo", "S == 0 at zero shock across 720 cells", 0.0, maxA4, 1e-14, "exact"));

  // A5: Taylor 2nd-order remainder bound (|Delta| <= 100bp)
  let maxTaylorViol = -1e9;
  for (const r of results) maxTaylorViol = Math.max(maxTaylorViol, r.maxTaylorViol);
  const a5Err = maxTaylorViol <= -1e-14 ? 0.0 : Math.max(0.0, maxTaylorViol);
  anchors.push(makeAnchor("A5_TaylorRemainderBound", "Taylor 2nd-order bound violation <= 0 (|Delta|<=100bp)", 0.0, a5Err, 1e-14, "exact"));

  // A6: Cashflow matching A5 |S| <= 1e-12 across all 144 A5 cells
  let maxA6 = 0.0;
  for (const r of results) {
    if (r.spec.asset === "A5") {
      maxA6 = Math.max(
        maxA6,
        Math.abs(r.surplusParMin), Math.abs(r.surplusParMax),
        Math.abs(r.surplusSlopeMin), Math.abs(r.surplusSlopeMax),
        Math.abs(r.surplusCurvMin), Math.abs(r.surplusCurvMax),
        Math.abs(r.surplusMixMin), Math.abs(r.surplusMixMax),
      );
    }
  }
  anchors.push(makeAnchor("A6_CashflowMatchingA5", "Max |S| for A5 across all 604 shocks and 144 cells", 0.0, maxA6, 1e-12, "exact"));

  // A7: KRD identity sum_k KRD_k = D and sum_k h_k(t) = 1
  const refCurve: CurveParams = { beta0: 0.03, beta1: 0.0, beta2: 0.0 };
  const refLiab = buildLiabilityProfile("L3", refCurve);
  const refKrd = computeKrdProfile(refLiab);
  let sumKrd = 0.0;
  for (let k = 0; k < refKrd.krd.length; k++) sumKrd += refKrd.krd[k];
  let maxHatErr = 0.0;
  for (let t = 1.0; t <= 30.0; t += 0.25) {
    let sh = 0.0;
    for (let k = 0; k < 9; k++) sh += hatLoading(k, t);
    maxHatErr = Math.max(maxHatErr, Math.abs(sh - 1.0));
  }
  const a7Err = Math.max(Math.abs(sumKrd - refLiab.duration), maxHatErr);
  anchors.push(makeAnchor("A7_KrdPartitionIdentity", "sum_k KRD_k = D and sum_k h_k(t) = 1", 0.0, a7Err, 1e-12, "exact"));

  // A8: Nelson-Siegel limit t->0 & forward vs quadrature
  const testCurve: CurveParams = { beta0: 0.04, beta1: -0.01, beta2: 0.01 };
  let maxNsErr = Math.abs(nsSpotRate(1e-9, testCurve) - (testCurve.beta0 + testCurve.beta1));
  for (const t of [1.0, 5.0, 10.0, 20.0, 30.0]) {
    maxNsErr = Math.max(maxNsErr, Math.abs(nsSpotRate(t, testCurve) - nsSpotFromForwardQuad(t, testCurve)));
  }
  anchors.push(makeAnchor("A8_NelsonSiegelForward", "NS t->0 limit & analytic forward vs Simpson quadrature", 0.0, maxNsErr, 1e-10, "independent_method"));

  // A9: Cholesky L L^T = Sigma & MC sample mean/cov within z_crit_A * SE
  let maxCholErr = 0.0;
  for (let i = 0; i < 3; i++) {
    for (let j = 0; j < 3; j++) {
      let llt = 0.0;
      for (let k = 0; k < 3; k++) llt += mc.chol[i * 3 + k] * mc.chol[j * 3 + k];
      maxCholErr = Math.max(maxCholErr, Math.abs(llt - mc.targetCov[i * 3 + j]));
    }
  }
  let sum0 = 0.0;
  for (let r = 0; r < mc.count; r++) sum0 += mc.db0[r];
  const mean0 = sum0 / mc.count;
  const se0 = 0.01 / Math.sqrt(mc.count);
  const a9Err = maxCholErr <= 1e-14 && Math.abs(mean0) <= zCritA * se0 ? maxCholErr : Math.abs(mean0);
  anchors.push(makeAnchor("A9_GeneratorCholeskyMC", "Cholesky ||LL^T - Sigma|| & MC mean within z_crit_A*SE", 0.0, a9Err, 1e-14, "exact"));

  // A10: Quadratic predictor |S - S_hat| for shocks <= 25bp
  let maxA10 = 0.0;
  for (const r of results) maxA10 = Math.max(maxA10, r.maxPredErrLe25bp);
  anchors.push(makeAnchor("A10_QuadraticPredictor", "Max |S - S_hat| for shocks <= 25bp across 720 cells", 0.0, maxA10, TOL_A10, "analytic"));

  // --- HYPOTHESES H1..H10 ---
  const hypotheses: HypothesisEntry[] = [];

  const addStatHyp = (id: string, desc: string, condOk: boolean, se: number, tStat: number, cohenD: number, detail: string) => {
    const vac = isVacuousStat(se, tStat, cohenD);
    if (vac) vacuousFlags.push({ criterion: id, trigger: "vacuous_stat" });
    const passed = !vac && condOk;
    hypotheses.push({
      id,
      description: desc,
      passed,
      status: vac ? "hampa" : passed ? "tercapai" : "belum tercapai",
      se,
      t_stat: tStat,
      cohen_d: cohenD,
      detail,
    });
  };

  const addDetHyp = (id: string, desc: string, passed: boolean, detail: string) => {
    hypotheses.push({ id, description: desc, passed, status: passed ? "tercapai" : "belum tercapai", detail });
  };

  // H1: Wide barbell A3 min surplus_rel_par >= -1e-12 across all 144 A3 cells
  let h1MinPar = Infinity;
  for (const r of results) if (r.spec.asset === "A3") h1MinPar = Math.min(h1MinPar, r.surplusParMin);
  addDetHyp("H1_BarbellConvexDominance", "A3 min surplus_rel_par >= -1e-12 across 144 cells", h1MinPar >= -1e-12, `min_par=${h1MinPar.toExponential(3)}`);

  // H2: Bullet A1 <= 1e-12 & negative at +-100bp for L2..L4; 0 for L1
  let h2Ok = true;
  let h2MaxSpread = -Infinity;
  for (const r of results) {
    if (r.spec.asset === "A1") {
      if (r.spec.liab === "L1") {
        if (!r.par100ZeroOk || Math.abs(r.surplusParMax) > 1e-12 || Math.abs(r.surplusParMin) > 1e-12) h2Ok = false;
      } else {
        h2MaxSpread = Math.max(h2MaxSpread, r.surplusParMax);
        if (r.surplusParMax > 1e-12 || !r.par100NegOk) h2Ok = false;
      }
    }
  }
  addDetHyp("H2_BulletMinimal", "A1 <= 1e-12 & negative at +-100bp for L2..L4; 0 for L1", h2Ok, `max_spread=${h2MaxSpread.toExponential(3)}`);

  // H3: Sign of surplus at +-100bp parallel matches sign(C_A - C_L) >= 98%
  let h3Tot = 0;
  let h3Match = 0;
  for (const r of results) {
    if (r.spec.asset !== "A5" && Math.abs(r.convexityGap) > 1e-9) {
      h3Tot++;
      h3Match += r.parSignMatch100bp;
    }
  }
  const h3Prop = h3Tot > 0 ? h3Match / h3Tot : 0.0;
  addDetHyp("H3_ConvexitySignMatch", "Sign at +-100bp matches sign(C_A-C_L) >= 98%", h3Prop >= 0.98, `prop=${fmtFixed(h3Prop, 4)} (${h3Match}/${h3Tot})`);

  // H4: Slope failure for A3 across all 144 cells: neg_frac_slope in (0, 1)
  let h4Ok = true;
  let h4MinFrac = 1.0;
  let h4MaxFrac = 0.0;
  for (const r of results) {
    if (r.spec.asset === "A3") {
      h4MinFrac = Math.min(h4MinFrac, r.negFracSlope);
      h4MaxFrac = Math.max(h4MaxFrac, r.negFracSlope);
      if (!(r.negFracSlope > 0.0 && r.negFracSlope < 1.0)) h4Ok = false;
    }
  }
  addDetHyp("H4_SlopeFailureA3", "A3 has both S<0 and S>0 on slope shocks across 144 cells", h4Ok, `neg_frac in [${fmtFixed(h4MinFrac, 3)}, ${fmtFixed(h4MaxFrac, 3)}]`);

  // H5: A5 immune: |S| <= 1e-12 across all 604 scenarios & 144 A5 cells
  addDetHyp("H5_CashflowMatchedImmune", "A5 |S| <= 1e-12 across all 144 cells & 604 shocks", maxA6 <= 1e-12, `max_s=${maxA6.toExponential(3)}`);

  // H6: Detector accuracy >= 0.95 at <= 100bp and acc_50 >= acc_200
  let sumAcc50 = 0.0, sumAcc100 = 0.0, sumAcc200 = 0.0, cntH6 = 0;
  for (const r of results) {
    if (r.spec.asset !== "A5") {
      sumAcc50 += r.detectorAccLe50;
      sumAcc100 += r.detectorAccLe100;
      sumAcc200 += r.detectorAccLe200;
      cntH6++;
    }
  }
  const acc50 = sumAcc50 / cntH6;
  const acc100 = sumAcc100 / cntH6;
  const acc200 = sumAcc200 / cntH6;
  addDetHyp("H6_KrdDetectorAccuracy", "Detector acc >= 0.95 at <=100bp & acc50 >= acc200", acc100 >= 0.95 && acc50 >= acc200,
            `acc50=${fmtFixed(acc50, 4)} acc100=${fmtFixed(acc100, 4)} acc200=${fmtFixed(acc200, 4)}`);

  // Reference cells L2, beta=(3%, 0, 0) for A3 and A1
  const refA3 = findCellByKey(results, "L2", "A3", 0.03, 0.0, 0.0);
  const refA1 = findCellByKey(results, "L2", "A1", 0.03, 0.0, 0.0);
  const nr = mc.count;

  // H7: E[S|A3] > 0 (t >= zCrit) and E[S|A1] < 0 (t <= -zCrit)
  const seA3 = refA3.mcSurplusSd / Math.sqrt(nr);
  const seA1 = refA1.mcSurplusSd / Math.sqrt(nr);
  const tA3 = seA3 > 0 ? refA3.mcSurplusMean / seA3 : 0.0;
  const tA1 = seA1 > 0 ? refA1.mcSurplusMean / seA1 : 0.0;
  const dA3 = refA3.mcSurplusSd > 0 ? refA3.mcSurplusMean / refA3.mcSurplusSd : 0.0;
  addStatHyp("H7_McMeanSigns", "MC E[S|A3] > 0 & E[S|A1] < 0 at reference cell", tA3 >= zCrit && tA1 <= -zCrit,
             Math.min(seA3, seA1), tA3, dA3, `tA3=${fmtFixed(tA3, 2)} tA1=${fmtFixed(tA1, 2)}`);

  // H8: P(S<0 | A1) > P(S<0 | A3) paired proportion
  const mcA3 = refA3.mcS!;
  const mcA1 = refA1.mcS!;
  let dSum = 0.0, dSq = 0.0;
  for (let i = 0; i < nr; i++) {
    const diff = (mcA1[i] < 0 ? 1.0 : 0.0) - (mcA3[i] < 0 ? 1.0 : 0.0);
    dSum += diff;
    dSq += diff * diff;
  }
  const dMean = dSum / nr;
  const dSd = Math.sqrt(Math.max(0.0, (dSq - nr * dMean * dMean) / (nr - 1)));
  const seH8 = dSd / Math.sqrt(nr);
  const zH8 = seH8 > 0 ? dMean / seH8 : 0.0;
  addStatHyp("H8_McNegProbOrder", "P(S<0|A1) > P(S<0|A3) on paired MC draws", zH8 >= zCrit,
             seH8, zH8, dSd > 0 ? dMean / dSd : 0.0, `pA1=${fmtFixed(refA1.mcNegProb, 3)} pA3=${fmtFixed(refA3.mcNegProb, 3)}`);

  // H9: sd(S|A3) > sd(S|A1) via paired squared deviations
  let vSum = 0.0, vSq = 0.0;
  for (let i = 0; i < nr; i++) {
    const da3 = mcA3[i] - refA3.mcSurplusMean;
    const da1 = mcA1[i] - refA1.mcSurplusMean;
    const diff = da3 * da3 - da1 * da1;
    vSum += diff;
    vSq += diff * diff;
  }
  const vMean = vSum / nr;
  const vSd = Math.sqrt(Math.max(0.0, (vSq - nr * vMean * vMean) / (nr - 1)));
  const seH9 = vSd / Math.sqrt(nr);
  const tH9 = seH9 > 0 ? vMean / seH9 : 0.0;
  addStatHyp("H9_McRiskReward", "sd(S|A3) > sd(S|A1) on paired MC draws", tH9 >= zCrit,
             seH9, tH9, vSd > 0 ? vMean / vSd : 0.0, `sdA3=${fmtFixed(refA3.mcSurplusSd, 5)} sdA1=${fmtFixed(refA1.mcSurplusSd, 5)}`);

  // H10: Placebo (L1, A1) S==0 & zero-shock S==0
  let maxL1A1 = 0.0;
  for (const r of results) {
    if (r.spec.liab === "L1" && r.spec.asset === "A1") {
      maxL1A1 = Math.max(
        maxL1A1,
        Math.abs(r.surplusParMin), Math.abs(r.surplusParMax),
        Math.abs(r.surplusSlopeMin), Math.abs(r.surplusSlopeMax),
        Math.abs(r.surplusCurvMin), Math.abs(r.surplusCurvMax),
        Math.abs(r.surplusMixMin), Math.abs(r.surplusMixMax),
      );
    }
  }
  addDetHyp("H10_PlaceboMatched", "(L1, A1) S==0 across 36 cells & zero shock S==0 across 720 cells",
            maxL1A1 <= 1e-12 && maxA4 <= 1e-14, `max_l1a1=${maxL1A1.toExponential(3)} max_zero=${maxA4.toExponential(3)}`);

  // CRN bit-identical check on reference cell
  const refCopy = evaluateSingleCell(refA3.spec, shocks, mc, false);
  const crnBitOk = refCopy.mcSurplusMean === refA3.mcSurplusMean && refCopy.surplusSlopeMin === refA3.surplusSlopeMin;

  const aMap = new Map(anchors.map((a) => [a.id, a]));
  const hMap = new Map(hypotheses.map((h) => [h.id, h]));

  const failA = !(hMap.get("H1_BarbellConvexDominance")!.passed && hMap.get("H2_BulletMinimal")!.passed);
  const failB = !(aMap.get("A3_ConvexityVarIdentity")!.passed && aMap.get("A5_TaylorRemainderBound")!.passed && aMap.get("A6_CashflowMatchingA5")!.passed);
  const failC = hMap.get("H4_SlopeFailureA3")!.passed && !hMap.get("H6_KrdDetectorAccuracy")!.passed;
  const failD = !(hMap.get("H5_CashflowMatchedImmune")!.passed && hMap.get("H10_PlaceboMatched")!.passed);

  const bounds = checkPhysicalBounds(results);
  const vacProbes = runVacuousDetectorProbes();
  const negRateObserved = results.some((r) => r.negativeRateObserved);

  const criteria: CriterionEntry[] = [
    evaluateCriterion("K01_GridVolume", "720 cells, 434880 scenarios, 720000 MC, bounds ok",
                      `cells=${results.length} sc=${results.length * shocks.count} bounds=${bounds.msg}`,
                      "cells=720 sc=434880 bounds=ok",
                      results.length === 720 && bounds.ok ? 2 : 0),
    evaluateCriterion("K02_Anchors_A1_A2_A3", "Duration/convexity FD, asset construction, convexity identity",
                      `a1=${aMap.get("A1_DurationConvexityFD")!.passed} a2=${aMap.get("A2_AssetConstruction")!.passed} a3=${aMap.get("A3_ConvexityVarIdentity")!.passed}`,
                      "A1,A2,A3 pass",
                      aMap.get("A1_DurationConvexityFD")!.passed && aMap.get("A2_AssetConstruction")!.passed && aMap.get("A3_ConvexityVarIdentity")!.passed ? 2 : 0,
                      false, aMap.get("A3_ConvexityVarIdentity")!),
    evaluateCriterion("K03_Anchors_A4_A5", "Zero shock & Taylor 2nd-order remainder bound",
                      `a4=${aMap.get("A4_ZeroShockPlacebo")!.passed} a5=${aMap.get("A5_TaylorRemainderBound")!.passed}`,
                      "A4,A5 pass",
                      aMap.get("A4_ZeroShockPlacebo")!.passed && aMap.get("A5_TaylorRemainderBound")!.passed ? 2 : 0,
                      false, aMap.get("A5_TaylorRemainderBound")!),
    evaluateCriterion("K04_Anchors_A6_A7", "Cashflow matching A5 & KRD partition identity",
                      `a6=${aMap.get("A6_CashflowMatchingA5")!.passed} a7=${aMap.get("A7_KrdPartitionIdentity")!.passed}`,
                      "A6,A7 pass",
                      aMap.get("A6_CashflowMatchingA5")!.passed && aMap.get("A7_KrdPartitionIdentity")!.passed ? 2 : 0,
                      false, aMap.get("A6_CashflowMatchingA5")!),
    evaluateCriterion("K05_Anchors_A8_A9_A10", "NS forward, Cholesky/MC generator, quadratic predictor",
                      `a8=${aMap.get("A8_NelsonSiegelForward")!.passed} a9=${aMap.get("A9_GeneratorCholeskyMC")!.passed} a10=${aMap.get("A10_QuadraticPredictor")!.passed}`,
                      "A8,A9,A10 pass",
                      aMap.get("A8_NelsonSiegelForward")!.passed && aMap.get("A9_GeneratorCholeskyMC")!.passed && aMap.get("A10_QuadraticPredictor")!.passed ? 2 : 0,
                      false, aMap.get("A10_QuadraticPredictor")!),
    evaluateCriterion("K06_H1ConvexDominance", "H1 wide barbell A3 parallel convex dominance",
                      hMap.get("H1_BarbellConvexDominance")!.detail, "min_par >= -1e-12",
                      hMap.get("H1_BarbellConvexDominance")!.passed ? 2 : 0),
    evaluateCriterion("K07_H2H10BulletPlacebo", "H2 bullet A1 minimal & H10 placebo (L1, A1)",
                      `h2=${hMap.get("H2_BulletMinimal")!.passed} h10=${hMap.get("H10_PlaceboMatched")!.passed}`,
                      "H2,H10 pass",
                      hMap.get("H2_BulletMinimal")!.passed && hMap.get("H10_PlaceboMatched")!.passed ? 2 : 0),
    evaluateCriterion("K08_H3ConvexitySign", "H3 parallel +-100bp sign matches convexity gap >= 98%",
                      hMap.get("H3_ConvexitySignMatch")!.detail, "prop >= 0.98",
                      hMap.get("H3_ConvexitySignMatch")!.passed ? 2 : 0),
    evaluateCriterion("K09_H4SlopeFailure", "H4 A3 fails on slope shifts across 144 cells",
                      hMap.get("H4_SlopeFailureA3")!.detail, "neg_frac in (0,1)",
                      hMap.get("H4_SlopeFailureA3")!.passed ? 2 : 0),
    evaluateCriterion("K10_H5H6MatchedDetector", "H5 A5 immune & H6 KRD detector accuracy >= 0.95",
                      `h5=${hMap.get("H5_CashflowMatchedImmune")!.passed} ${hMap.get("H6_KrdDetectorAccuracy")!.detail}`,
                      "H5 pass & acc>=0.95",
                      hMap.get("H5_CashflowMatchedImmune")!.passed && hMap.get("H6_KrdDetectorAccuracy")!.passed ? 2 : 0),
    evaluateCriterion("K11_H7H8H9MonteCarlo", "MC mean signs, negative prob, and risk-reward",
                      `h7=${hMap.get("H7_McMeanSigns")!.passed} h8=${hMap.get("H8_McNegProbOrder")!.passed} h9=${hMap.get("H9_McRiskReward")!.passed}`,
                      "H7,H8,H9 pass",
                      hMap.get("H7_McMeanSigns")!.passed && hMap.get("H8_McNegProbOrder")!.passed && hMap.get("H9_McRiskReward")!.passed ? 2 : 0,
                      vacuousFlags.some((v) => v.criterion === "H7_McMeanSigns" || v.criterion === "H8_McNegProbOrder" || v.criterion === "H9_McRiskReward")),
    evaluateCriterion("K12_UniqueSection", "720-cell map & fail conditions (a)-(d) false",
                      `fail_a=${failA} fail_b=${failB} fail_c=${failC} fail_d=${failD}`,
                      "all fail_cond=false",
                      !(failA || failB || failC || failD) ? 2 : 0),
    evaluateCriterion("K13_VacuousDetector", "Vacuous detector 3/3 probes & vacuous_flags check",
                      `probes=${vacProbes}/3 flags=${vacuousFlags.length}`, "probes=3/3 flags=0",
                      vacuousFlags.length > 0 ? 0 : vacProbes === 3 ? 2 : 0,
                      vacuousFlags.length > 0),
    evaluateCriterion("K14_DeterminismIntegrity", "2x run parity, 1v4 parity, SPEC sha256, tsc clean, <=60 files",
                      `run_eq=${runsEqual} p1v4=${parity1v4Ok} sha=${specSha256.length} tsc=${tscClean} files=${trackedFilesCount}`,
                      "all true & files<=60",
                      runsEqual && parity1v4Ok && specSha256.length === 64 && tscClean && trackedFilesCount <= 60 ? 2 : 0),
  ];

  return {
    anchors,
    hypotheses,
    vacuousFlags,
    criteria,
    crnBitOk,
    failConditions: { fail_a: failA, fail_b: failB, fail_c: failC, fail_d: failD },
    negRateObserved,
  };
}
