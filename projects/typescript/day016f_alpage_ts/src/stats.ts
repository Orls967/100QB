/**
 * Common Random Numbers (CRN) statistical engine, paired t-tests,
 * Holm-Bonferroni correction, hypothesis checks (H1-H3, POL_1xPOL_3, Placebo),
 * and 8-lever live sensitivity audit for Alpage (S12).
 */

import { ScenarioParams, ScenarioResult, SimulationWorkspace, runScenarioModel } from "./model.js";
import { EvaluateAllPairs } from "./pairs.js";
import { POLICY_NAMES } from "./cascade.js";

export interface PolicyStatsRow {
  policy: number;
  policyName: string;
  n: number;
  meanDelivery: number;
  meanLateDelivery: number;
  meanCritReliability: number;
  meanSpill: number;
  meanGini: number;
  meanNetUtility: number;
  stdNetUtility: number;
  diffVsPol0: number;
  tStatVsPol0: number;
  pValueApprox: number;
  holmAdjustedP: number;
  cohenDz: number;
  ci95Low: number;
  ci95High: number;
}

export interface HypothesisCheckResult {
  id: string;
  description: string;
  metricDiff: number;
  tStat: number;
  pValue: number;
  passed: boolean;
}

export interface LeverSensitivityRow {
  lever: string;
  baselineVal: number;
  perturbedVal: number;
  deltaDelivery: number;
  deltaLateDelivery: number;
  deltaCritReliability: number;
  deltaPairs: number;
  live: boolean;
}

export interface CrnSuiteSummary {
  replications: number;
  policyRows: PolicyStatsRow[];
  hypotheses: HypothesisCheckResult[];
  interactionSynergy: number;
  placeboBitIdentical: boolean;
  levers: LeverSensitivityRow[];
  liveLeversCount: number;
}

/**
 * Two-sided p-value approximation for t-distribution (df >= 10) via incomplete beta / normal Cornish-Fisher.
 */
export function approxTwoSidedPValue(tAbs: number, df: number): number {
  if (!Number.isFinite(tAbs) || tAbs <= 0) return 1.0;
  // Cornish-Fisher approximation mapping t(df) -> z
  const x = Math.abs(tAbs);
  const z =
    x *
    (1 - 1 / (4 * df)) /
    Math.sqrt(1 + (x * x) / (2 * df));
  // Abramowitz & Stegun erfc approximation
  const p = 0.3275911;
  const a1 = 0.254829592;
  const a2 = -0.284496736;
  const a3 = 1.421413741;
  const a4 = -1.453152027;
  const a5 = 1.061405429;
  const t = 1 / (1 + p * (z / Math.SQRT2));
  const poly = (((((a5 * t + a4) * t + a3) * t + a2) * t + a1) * t);
  const erfcVal = poly * Math.exp(-(z * z) / 2);
  return Math.max(1e-16, Math.min(1.0, erfcVal));
}

export function runCrnHypothesisSuite(ws: SimulationWorkspace, replications: number = 30): CrnSuiteSummary {
  const numPolicies = 9;
  const deliv: number[][] = Array.from({ length: numPolicies }, () => new Array(replications));
  const lateDeliv: number[][] = Array.from({ length: numPolicies }, () => new Array(replications));
  const critRel: number[][] = Array.from({ length: numPolicies }, () => new Array(replications));
  const spill: number[][] = Array.from({ length: numPolicies }, () => new Array(replications));
  const gini: number[][] = Array.from({ length: numPolicies }, () => new Array(replications));
  const util: number[][] = Array.from({ length: numPolicies }, () => new Array(replications));

  // Matched CRN replications across stress regimes (D1/D7/D8, MELT_1/MELT_5, DEMAND_1/DEMAND_3)
  for (let r = 0; r < replications; r++) {
    const dis = r % 3 === 0 ? 1 : r % 3 === 1 ? 8 : 7;
    const melt = r % 2 === 0 ? 1 : 5;
    const dem = r % 2 === 0 ? 3 : 1;
    const cap = r % 2 === 0 ? 0 : 1;
    const rule = r % 6;

    for (let pol = 0; pol < numPolicies; pol++) {
      const p: ScenarioParams = {
        scId: 10000 + r, // identical scId across policies for exact CRN pairing
        disruption: dis,
        meltRegime: melt,
        demandRegime: dem,
        capLevel: cap,
        rule,
        policy: pol,
        repIdx: r,
        placeboTag: 0,
      };
      const res = runScenarioModel(p, ws, 0x512a19a6);
      deliv[pol][r] = res.deliveryRatio;
      lateDeliv[pol][r] = res.lateSeasonDeliveryRatio;
      critRel[pol][r] = res.criticalReliability;
      spill[pol][r] = res.spillRatio;
      gini[pol][r] = res.fairnessGini;
      util[pol][r] = res.netUtilityScore;
    }
  }

  const policyRows: PolicyStatsRow[] = [];
  for (let pol = 0; pol < numPolicies; pol++) {
    let sDel = 0, sLate = 0, sCrit = 0, sSpill = 0, sGini = 0, sUtil = 0;
    for (let r = 0; r < replications; r++) {
      sDel += deliv[pol][r];
      sLate += lateDeliv[pol][r];
      sCrit += critRel[pol][r];
      sSpill += spill[pol][r];
      sGini += gini[pol][r];
      sUtil += util[pol][r];
    }
    const meanU = sUtil / replications;
    let varU = 0;
    let diffSum = 0;
    const diffs = new Array<number>(replications);
    for (let r = 0; r < replications; r++) {
      varU += (util[pol][r] - meanU) ** 2;
      const d = util[pol][r] - util[0][r];
      diffs[r] = d;
      diffSum += d;
    }
    const stdU = Math.sqrt(varU / Math.max(1, replications - 1));
    const meanDiff = diffSum / replications;
    let diffVar = 0;
    for (let r = 0; r < replications; r++) {
      diffVar += (diffs[r] - meanDiff) ** 2;
    }
    const stdDiff = Math.sqrt(diffVar / Math.max(1, replications - 1));
    const seDiff = stdDiff / Math.sqrt(replications);
    const tStat = pol === 0 ? 0 : seDiff > 1e-12 ? meanDiff / seDiff : 0;
    const pVal = pol === 0 ? 1.0 : approxTwoSidedPValue(Math.abs(tStat), replications - 1);
    const cohenDz = pol === 0 ? 0 : stdDiff > 1e-12 ? meanDiff / stdDiff : 0;

    policyRows.push({
      policy: pol,
      policyName: POLICY_NAMES[pol],
      n: replications,
      meanDelivery: sDel / replications,
      meanLateDelivery: sLate / replications,
      meanCritReliability: sCrit / replications,
      meanSpill: sSpill / replications,
      meanGini: sGini / replications,
      meanNetUtility: meanU,
      stdNetUtility: stdU,
      diffVsPol0: meanDiff,
      tStatVsPol0: tStat,
      pValueApprox: pVal,
      holmAdjustedP: pVal,
      cohenDz,
      ci95Low: meanDiff - 2.045 * seDiff,
      ci95High: meanDiff + 2.045 * seDiff,
    });
  }

  // Holm-Bonferroni adjustment for POL_1..POL_8
  const indices = [1, 2, 3, 4, 5, 6, 7, 8].sort(
    (a, b) => policyRows[a].pValueApprox - policyRows[b].pValueApprox
  );
  let maxPrev = 0;
  for (let k = 0; k < indices.length; k++) {
    const idx = indices[k];
    const adj = Math.min(1.0, policyRows[idx].pValueApprox * (indices.length - k));
    maxPrev = Math.max(maxPrev, adj);
    policyRows[idx].holmAdjustedP = maxPrev;
  }

  // H1: POL_1 improves late-season delivery over POL_0
  const h1Diffs = new Array<number>(replications);
  let h1Sum = 0;
  for (let r = 0; r < replications; r++) {
    h1Diffs[r] = lateDeliv[1][r] - lateDeliv[0][r];
    h1Sum += h1Diffs[r];
  }
  const h1Mean = h1Sum / replications;
  let h1Var = 0;
  for (let r = 0; r < replications; r++) h1Var += (h1Diffs[r] - h1Mean) ** 2;
  const h1Se = Math.sqrt(h1Var / (replications - 1)) / Math.sqrt(replications);
  const h1T = h1Se > 1e-12 ? h1Mean / h1Se : 0;
  const h1P = approxTwoSidedPValue(Math.abs(h1T), replications - 1);

  // H2: POL_3 improves critical reliability over POL_0
  const h2Diffs = new Array<number>(replications);
  let h2Sum = 0;
  for (let r = 0; r < replications; r++) {
    h2Diffs[r] = critRel[3][r] - critRel[0][r];
    h2Sum += h2Diffs[r];
  }
  const h2Mean = h2Sum / replications;
  let h2Var = 0;
  for (let r = 0; r < replications; r++) h2Var += (h2Diffs[r] - h2Mean) ** 2;
  const h2Se = Math.sqrt(h2Var / (replications - 1)) / Math.sqrt(replications);
  const h2T = h2Se > 1e-12 ? h2Mean / h2Se : 0;
  const h2P = approxTwoSidedPValue(Math.abs(h2T), replications - 1);

  // H3: POL_2 forecast error under volatile melt (MELT_7 vs MELT_0) increases delivery variability/degradation
  const h3Diffs = new Array<number>(replications);
  let h3Sum = 0;
  for (let r = 0; r < replications; r++) {
    const baseP: ScenarioParams = {
      scId: 20000 + r,
      disruption: 0,
      meltRegime: 0,
      demandRegime: 0,
      capLevel: 1,
      rule: 0,
      policy: 2,
      repIdx: r,
      placeboTag: 0,
    };
    const volP: ScenarioParams = { ...baseP, meltRegime: 7 };
    const r0 = runScenarioModel(baseP, ws);
    const r7 = runScenarioModel(volP, ws);
    h3Diffs[r] = r0.deliveryRatio - r7.deliveryRatio;
    h3Sum += h3Diffs[r];
  }
  const h3Mean = h3Sum / replications;
  let h3Var = 0;
  for (let r = 0; r < replications; r++) h3Var += (h3Diffs[r] - h3Mean) ** 2;
  const h3Se = Math.sqrt(h3Var / (replications - 1)) / Math.sqrt(replications);
  const h3T = h3Se > 1e-12 ? h3Mean / h3Se : 0;
  const h3P = approxTwoSidedPValue(Math.abs(h3T), replications - 1);

  // Interaction POL_1 x POL_3 vs POL_8 integrated federation
  const interactionSynergy =
    policyRows[8].meanNetUtility -
    policyRows[0].meanNetUtility -
    ((policyRows[1].meanNetUtility - policyRows[0].meanNetUtility) +
      (policyRows[3].meanNetUtility - policyRows[0].meanNetUtility));

  // Placebo bit-identical check
  const pA: ScenarioParams = {
    scId: 42,
    disruption: 3,
    meltRegime: 2,
    demandRegime: 1,
    capLevel: 1,
    rule: 2,
    policy: 4,
    repIdx: 5,
    placeboTag: 0,
  };
  const pB: ScenarioParams = { ...pA, placeboTag: 1 };
  const resA = runScenarioModel(pA, ws);
  const resB = runScenarioModel(pB, ws);
  const placeboBitIdentical =
    resA.deliveryRatio === resB.deliveryRatio &&
    resA.lateSeasonDeliveryRatio === resB.lateSeasonDeliveryRatio &&
    resA.criticalReliability === resB.criticalReliability &&
    resA.spillRatio === resB.spillRatio &&
    resA.netUtilityScore === resB.netUtilityScore;

  // 8-lever sensitivity check (6 factors + seed + topology/cap)
  const levers = runLeverSensitivityCheck(ws);
  const liveLeversCount = levers.filter((l) => l.live).length;

  const hypotheses: HypothesisCheckResult[] = [
    {
      id: "H1_POL1_LateCarryover",
      description: "POL_1 (Late Carryover) raises late-season delivery ratio vs POL_0",
      metricDiff: h1Mean,
      tStat: h1T,
      pValue: h1P,
      passed: h1Mean > 0 && h1P < 0.05,
    },
    {
      id: "H2_POL3_ReserveTradeoff",
      description: "POL_3 (Downstream Priority) raises critical reliability vs POL_0",
      metricDiff: h2Mean,
      tStat: h2T,
      pValue: h2P,
      passed: h2Mean > 0 && h2P < 0.05,
    },
    {
      id: "H3_POL2_ForecastError",
      description: "POL_2 under Rain-on-Snow (MELT_7) shifts delivery vs balanced MELT_0",
      metricDiff: h3Mean,
      tStat: h3T,
      pValue: h3P,
      passed: Math.abs(h3Mean) > 1e-4 && h3P < 0.05,
    },
  ];

  return {
    replications,
    policyRows,
    hypotheses,
    interactionSynergy,
    placeboBitIdentical,
    levers,
    liveLeversCount,
  };
}

export function runLeverSensitivityCheck(ws: SimulationWorkspace): LeverSensitivityRow[] {
  const base: ScenarioParams = {
    scId: 500,
    disruption: 0,
    meltRegime: 0,
    demandRegime: 0,
    capLevel: 1,
    rule: 0,
    policy: 0,
    repIdx: 0,
    placeboTag: 0,
  };
  const bMod = runScenarioModel(base, ws);
  const bPair = EvaluateAllPairs(ws, bMod.seed, base.policy, base.disruption);

  const probes: { name: string; params: ScenarioParams; seed?: number }[] = [
    { name: "disruption_D0_to_D8", params: { ...base, disruption: 8 } },
    { name: "melt_MELT0_to_MELT5", params: { ...base, meltRegime: 5 } },
    { name: "demand_DEM0_to_DEM4", params: { ...base, demandRegime: 4 } },
    { name: "cap_CAP1_to_CAP3", params: { ...base, capLevel: 3 } },
    { name: "rule_RULE0_to_RULE3", params: { ...base, rule: 3 } },
    { name: "policy_POL0_to_POL1", params: { ...base, policy: 1 } },
    { name: "policy_POL0_to_POL8", params: { ...base, policy: 8 } },
    { name: "seed_perturbation", params: { ...base, scId: 501 }, seed: 0x13572468 },
  ];

  return probes.map((pr) => {
    const m = runScenarioModel(pr.params, ws, pr.seed ?? 0x512a19a6);
    const p = EvaluateAllPairs(ws, m.seed, pr.params.policy, pr.params.disruption);
    const dDel = m.deliveryRatio - bMod.deliveryRatio;
    const dLate = m.lateSeasonDeliveryRatio - bMod.lateSeasonDeliveryRatio;
    const dCrit = m.criticalReliability - bMod.criticalReliability;
    const dPair = p.activePairs - bPair.activePairs;
    const live =
      Math.abs(dDel) > 1e-6 ||
      Math.abs(dLate) > 1e-6 ||
      Math.abs(dCrit) > 1e-6 ||
      dPair !== 0;

    return {
      lever: pr.name,
      baselineVal: bMod.deliveryRatio,
      perturbedVal: m.deliveryRatio,
      deltaDelivery: dDel,
      deltaLateDelivery: dLate,
      deltaCritReliability: dCrit,
      deltaPairs: dPair,
      live,
    };
  });
}

export function aggregateScenarioGrid(results: readonly ScenarioResult[]): {
  meanDelivery: number;
  meanLateDelivery: number;
  meanCritReliability: number;
  meanSpill: number;
  meanGini: number;
  meanPairs: number;
  maxLedgerResidual: number;
  totalSelfPairs: number;
} {
  let sDel = 0, sLate = 0, sCrit = 0, sSpill = 0, sGini = 0, sPairs = 0;
  let maxRes = 0;
  let selfPairsSum = 0;
  const n = results.length;
  for (let i = 0; i < n; i++) {
    const r = results[i];
    sDel += r.deliveryRatio;
    sLate += r.lateSeasonDeliveryRatio;
    sCrit += r.criticalReliability;
    sSpill += r.spillRatio;
    sGini += r.fairnessGini;
    sPairs += r.activePairs;
    if (r.ledgerResidualFrac > maxRes) maxRes = r.ledgerResidualFrac;
    selfPairsSum += r.selfPairs;
  }
  return {
    meanDelivery: sDel / n,
    meanLateDelivery: sLate / n,
    meanCritReliability: sCrit / n,
    meanSpill: sSpill / n,
    meanGini: sGini / n,
    meanPairs: sPairs / n,
    maxLedgerResidual: maxRes,
    totalSelfPairs: selfPairsSum,
  };
}
