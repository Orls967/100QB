import {
  compoCallPrice,
  compoParityError,
  forwardCompo,
} from "./analytic_compo.js";
import {
  bsVanillaCallDom,
  forwardQuanto,
  quantoCallPrice,
  quantoDriftAdjustment,
  quantoParityError,
} from "./analytic_quanto.js";
import { verifyGreeksFiniteDiff } from "./greeks.js";
import { makeParams } from "./grid.js";
import { pairedTTest, twoSampleTTest } from "./math_util.js";
import { solvePde2DAdi } from "./pde2d_adi.js";
import { verifyOppositeCorrelationSign } from "./sensitivity.js";
import {
  AnchorEntry,
  CellResult,
  CriterionEntry,
  CriterionStatus,
  HypothesisEntry,
  QuantoParams,
  VacuousFlag,
} from "./types.js";

export const SE_FLOOR = 1e-12;
export const Z_CRIT_BONF = 2.807033768343804;

export function evaluateCriterion(
  conditionMet: boolean,
  partialMet: boolean,
  isStochastic: boolean,
  se: number,
  seFloor: number,
  tStat: number,
  cohenD: number,
  id: string,
  vacuousFlags: VacuousFlag[]
): CriterionStatus {
  if (isStochastic) {
    if (!Number.isFinite(se) || !Number.isFinite(tStat) || !Number.isFinite(cohenD)) {
      vacuousFlags.push({ criterion: id, trigger: "non_finite_metric" });
      return "hampa";
    }
    if (se < seFloor) {
      vacuousFlags.push({ criterion: id, trigger: "se < se_floor" });
      return "hampa";
    }
    if (Math.abs(tStat) > 1000.0) {
      vacuousFlags.push({ criterion: id, trigger: "|t_stat| > 1e3" });
      return "hampa";
    }
    if (Math.abs(cohenD) > 50.0) {
      vacuousFlags.push({ criterion: id, trigger: "|cohen_d| > 50" });
      return "hampa";
    }
  }
  if (conditionMet) return "tercapai";
  if (partialMet) return "sebagian";
  return "belum tercapai";
}

function findCell(
  cells: CellResult[],
  sigmaX: number,
  regime: string,
  moneyness: number,
  T: number
): CellResult {
  const c = cells.find(
    (x) =>
      Math.abs(x.sigmaX - sigmaX) < 1e-9 &&
      x.regime === regime &&
      Math.abs(x.moneyness - moneyness) < 1e-9 &&
      Math.abs(x.T - T) < 1e-9
  );
  if (!c) {
    throw new Error(`Missing cell: sigmaX=${sigmaX}, regime=${regime}, m=${moneyness}, T=${T}`);
  }
  return c;
}

export interface EvalBundle {
  anchors: AnchorEntry[];
  hypotheses: HypothesisEntry[];
  criteriaSummary: {
    total: number;
    tercapai: number;
    sebagian: number;
    belum_tercapai: number;
    hampa: number;
    belum_diketahui: number;
  };
  criteria: CriterionEntry[];
  vacuousFlags: VacuousFlag[];
}

export function evaluateAll(
  cells: CellResult[],
  parityOk: boolean,
  vacuousDetectorOk: boolean,
  schemaOk: boolean,
  logicLinesTotal: number,
  logicLinesNonCatalog: number
): EvalBundle {
  const vacuousFlags: VacuousFlag[] = [];
  const anchors: AnchorEntry[] = [];
  const hypotheses: HypothesisEntry[] = [];
  const criteria: CriterionEntry[] = [];

  const baseP: QuantoParams = {
    S0: 100.0,
    X0: 1.25,
    Xfix: 1.25,
    Kf: 100.0,
    rd: 0.05,
    rf: 0.02,
    q: 0.01,
    sigmaS: 0.22,
    sigmaX: 0.25,
    rho: 0.6,
    T: 2.0,
  };

  // A1: Forward Quanto exact & Forward Compo invariant to rho in [-0.8, 0.8]
  const fcRef = forwardCompo({ ...baseP, rho: 0.0 });
  let maxFcDiff = 0.0;
  for (const r of [-0.8, -0.4, 0.0, 0.4, 0.8]) {
    maxFcDiff = Math.max(maxFcDiff, Math.abs(forwardCompo({ ...baseP, rho: r }) - fcRef));
  }
  const fqExact = baseP.S0 * Math.exp((baseP.rf - baseP.q - baseP.rho * baseP.sigmaS * baseP.sigmaX) * baseP.T);
  const fqErr = Math.abs(forwardQuanto(baseP) - fqExact);
  const a1Err = Math.max(maxFcDiff, fqErr);
  const a1St = evaluateCriterion(a1Err <= 1e-12, a1Err <= 1e-9, false, 0, SE_FLOOR, 0, 0, "K01", vacuousFlags);
  anchors.push({
    id: "A1_Forwards_Invariance",
    kind: "anchor",
    title: "Forward Quanto eksak & Forward Compo invarian terhadap rho",
    method: "exact",
    anchor_value: fcRef,
    estimate: fcRef + maxFcDiff,
    abs_error: a1Err,
    tolerance: 1e-12,
    status: a1St,
  });

  // A2: Put-Call Parity Quanto & Compo
  const a2Err = Math.max(quantoParityError(baseP), compoParityError(baseP));
  const a2St = evaluateCriterion(a2Err <= 1e-11, a2Err <= 1e-8, false, 0, SE_FLOOR, 0, 0, "K01", vacuousFlags);
  anchors.push({
    id: "A2_PutCall_Parity",
    kind: "anchor",
    title: "Put-Call Parity Quanto & Compo tertutup",
    method: "exact",
    anchor_value: 0.0,
    estimate: a2Err,
    abs_error: a2Err,
    tolerance: 1e-11,
    status: a2St,
  });

  const k01Ok = a1St === "tercapai" && a2St === "tercapai";
  criteria.push({
    id: "K01",
    title: "Jangkar A1-A2: Forward Quanto/Compo & Put-Call Parity eksak",
    status: k01Ok ? "tercapai" : "belum tercapai",
    measured: `max_err=${Math.max(a1Err, a2Err).toExponential(3)}`,
    threshold: "<= 1e-11 (fwd <= 1e-12)",
    kind: "anchor",
    method: "exact",
    anchor_value: 0.0,
    estimate: Math.max(a1Err, a2Err),
    abs_error: Math.max(a1Err, a2Err),
    tolerance: 1e-11,
  });

  // A3 & A4: Greeks vs Finite Diff & Opposite Cega Sign
  const fdQ = verifyGreeksFiniteDiff(baseP, "quanto", true);
  const fdC = verifyGreeksFiniteDiff(baseP, "compo", true);
  const a3Err = Math.max(fdQ.maxRelErr, fdC.maxRelErr);
  const a3St = evaluateCriterion(a3Err <= 1e-5, a3Err <= 1e-4, false, 0, SE_FLOOR, 0, 0, "K02", vacuousFlags);
  anchors.push({
    id: "A3_Greeks_FiniteDiff",
    kind: "anchor",
    title: "Greeks analitik Quanto & Compo vs beda hingga sentral",
    method: "analytic",
    anchor_value: 0.0,
    estimate: a3Err,
    abs_error: a3Err,
    tolerance: 1e-5,
    status: a3St,
  });

  const oppSign = verifyOppositeCorrelationSign(baseP);
  const a4St = evaluateCriterion(oppSign.valid, false, false, 0, SE_FLOOR, 0, 0, "K02", vacuousFlags);
  anchors.push({
    id: "A4_Opposite_Cega_Sign",
    kind: "anchor",
    title: "Tanda berlawanan sensitivitas korelasi cega Quanto (<0) vs Compo (>0)",
    method: "analytic",
    anchor_value: 0.0,
    estimate: oppSign.cegaQuanto,
    abs_error: oppSign.valid ? 0.0 : 1.0,
    tolerance: 1e-12,
    status: a4St,
  });

  const k02Ok = a3St === "tercapai" && a4St === "tercapai";
  criteria.push({
    id: "K02",
    title: "Jangkar A3-A4: Greeks beda hingga & tanda berlawanan dV/drho",
    status: k02Ok ? "tercapai" : "belum tercapai",
    measured: `rel_err=${a3Err.toExponential(3)}, cegaQ=${oppSign.cegaQuanto.toFixed(2)}, cegaC=${oppSign.cegaCompo.toFixed(2)}`,
    threshold: "rel_err <= 1e-5 & cegaQ < 0 < cegaC",
    kind: "anchor",
    method: "analytic",
    anchor_value: 0.0,
    estimate: a3Err,
    abs_error: a3Err,
    tolerance: 1e-5,
  });

  // A5 & A6: PDE 2D ADI Craig-Sneyd vs Closed-form for Quanto & Compo across rho in {-0.6, 0, 0.6}
  let maxPdeQErr = 0.0;
  let maxPdeCErr = 0.0;
  for (const rho of [-0.6, 0.0, 0.6]) {
    const pp: QuantoParams = { ...baseP, rho, T: 1.0 };
    const pdeQ = solvePde2DAdi(pp, "quanto", true, 129, 81, 64);
    const pdeC = solvePde2DAdi(pp, "compo", true, 129, 81, 64);
    maxPdeQErr = Math.max(maxPdeQErr, Math.abs(pdeQ - quantoCallPrice(pp)));
    maxPdeCErr = Math.max(maxPdeCErr, Math.abs(pdeC - compoCallPrice(pp)));
  }
  const a5St = evaluateCriterion(maxPdeQErr <= 2e-2, maxPdeQErr <= 5e-2, false, 0, SE_FLOOR, 0, 0, "K03", vacuousFlags);
  const a6St = evaluateCriterion(maxPdeCErr <= 2e-2, maxPdeCErr <= 5e-2, false, 0, SE_FLOOR, 0, 0, "K03", vacuousFlags);
  anchors.push({
    id: "A5_PDE2D_ADI_Quanto",
    kind: "anchor",
    title: "PDE 2D ADI Craig-Sneyd Quanto Call vs rumus tertutup",
    method: "independent_method",
    anchor_value: quantoCallPrice({ ...baseP, T: 1.0 }),
    estimate: quantoCallPrice({ ...baseP, T: 1.0 }) + maxPdeQErr,
    abs_error: maxPdeQErr,
    tolerance: 2e-2,
    status: a5St,
  });
  anchors.push({
    id: "A6_PDE2D_ADI_Compo",
    kind: "anchor",
    title: "PDE 2D ADI Craig-Sneyd Compo Call vs rumus tertutup",
    method: "independent_method",
    anchor_value: compoCallPrice({ ...baseP, T: 1.0 }),
    estimate: compoCallPrice({ ...baseP, T: 1.0 }) + maxPdeCErr,
    abs_error: maxPdeCErr,
    tolerance: 2e-2,
    status: a6St,
  });

  const k03Err = Math.max(maxPdeQErr, maxPdeCErr);
  criteria.push({
    id: "K03",
    title: "Jangkar A5-A6: Solver PDE 2D ADI Craig-Sneyd vs analitik",
    status: a5St === "tercapai" && a6St === "tercapai" ? "tercapai" : "belum tercapai",
    measured: `max_err=${k03Err.toFixed(5)}`,
    threshold: "<= 2e-2",
    kind: "anchor",
    method: "independent_method",
    anchor_value: 0.0,
    estimate: k03Err,
    abs_error: k03Err,
    tolerance: 2e-2,
  });

  // A7 & A8: Girsanov measure change Q_f -> Q_d on cell (sigmaX=0.25, rho=0.4, m=1.0, T=2.0)
  const cGirs = findCell(cells, 0.25, "0.4", 1.0, 2.0);
  const lamErr = Math.abs(cGirs.girsanovLambdaMean - 1.0);
  const lamZ = lamErr / cGirs.girsanovLambdaSe;
  const a7St = evaluateCriterion(lamZ <= 3.0, lamZ <= 4.0, true, cGirs.girsanovLambdaSe, SE_FLOOR, lamZ, 0.0, "K04", vacuousFlags);
  const girsErr = Math.abs(cGirs.girsanovQuantoMean - cGirs.quantoCall);
  const girsZ = girsErr / cGirs.girsanovQuantoSe;
  const girsVsMcDiff = Math.abs(cGirs.girsanovQuantoMean - cGirs.mcQuantoMean);
  const girsVsMcSe = Math.sqrt(cGirs.girsanovQuantoSe ** 2 + cGirs.mcQuantoSe ** 2);
  const girsVsMcZ = girsVsMcDiff / girsVsMcSe;
  const a8St = evaluateCriterion(
    girsZ <= 3.0 && girsVsMcZ <= 3.0,
    girsZ <= 4.0,
    true,
    cGirs.girsanovQuantoSe,
    SE_FLOOR,
    girsZ,
    0.0,
    "K04",
    vacuousFlags
  );
  anchors.push({
    id: "A7_Girsanov_RadonNikodym",
    kind: "anchor",
    title: "Ekspektasi turunan Radon-Nikodym E^{Q_f}[Lambda_T] = 1",
    method: "independent_method",
    anchor_value: 1.0,
    estimate: cGirs.girsanovLambdaMean,
    abs_error: lamErr,
    tolerance: 3.0 * cGirs.girsanovLambdaSe,
    status: a7St,
  });
  anchors.push({
    id: "A8_Girsanov_Quanto_Price",
    kind: "anchor",
    title: "Harga Quanto MC Girsanov (Q_f) vs tertutup & MC (Q_d)",
    method: "independent_method",
    anchor_value: cGirs.quantoCall,
    estimate: cGirs.girsanovQuantoMean,
    abs_error: girsErr,
    tolerance: 3.0 * cGirs.girsanovQuantoSe,
    status: a8St,
  });

  criteria.push({
    id: "K04",
    title: "Jangkar A7-A8: Perubahan ukuran Girsanov Q_f -> Q_d independen",
    status: a7St === "tercapai" && a8St === "tercapai" ? "tercapai" : "belum tercapai",
    measured: `z_lam=${lamZ.toFixed(2)}, z_q=${girsZ.toFixed(2)}, z_qd_qf=${girsVsMcZ.toFixed(2)}`,
    threshold: "all |z| <= 3.0",
    kind: "anchor",
    method: "independent_method",
    anchor_value: cGirs.quantoCall,
    estimate: cGirs.girsanovQuantoMean,
    abs_error: girsErr,
    tolerance: 3.0 * cGirs.girsanovQuantoSe,
    se: cGirs.girsanovQuantoSe,
    se_floor: SE_FLOOR,
    t_stat: girsZ,
    cohen_d: 0.0,
  });

  // H1 & H2 -> K05: sigmaX=0.25, T=2.0, m=1.0: F_Q(-0.8) > F_Q(+0.8) & C_Q(-0.8) > C_Q(+0.8)
  const cNeg8 = findCell(cells, 0.25, "-0.8", 1.0, 2.0);
  const cPos8 = findCell(cells, 0.25, "0.8", 1.0, 2.0);
  const h1Stat = twoSampleTTest(cNeg8.repMcQuanto, cPos8.repMcQuanto);
  const h1Ok = cNeg8.fwdQuanto > cPos8.fwdQuanto && h1Stat.tStat >= Z_CRIT_BONF;
  const h1St = evaluateCriterion(h1Ok, h1Stat.meanDiff > 0, true, h1Stat.se, SE_FLOOR, h1Stat.tStat, h1Stat.cohenD, "K05", vacuousFlags);
  hypotheses.push({
    id: "H1_Quanto_CorrSign_Price",
    title: "F_Q(-0.8) > F_Q(+0.8) & C_Q(-0.8) > C_Q(+0.8) pada sigmaX=0.25, T=2",
    status: h1St,
    measured: h1Stat.meanDiff,
    threshold: 0.0,
    se: h1Stat.se,
    t_stat: h1Stat.tStat,
    cohen_d: h1Stat.cohenD,
  });

  const h2DriftFlipped = cNeg8.quantoDriftAdj > 0 && cPos8.quantoDriftAdj < 0;
  const h2Stat = twoSampleTTest(cNeg8.repGirsanovQuanto, cPos8.repGirsanovQuanto);
  const h2St = evaluateCriterion(
    h2DriftFlipped && h2Stat.tStat >= Z_CRIT_BONF,
    h2DriftFlipped,
    true,
    h2Stat.se,
    SE_FLOOR,
    h2Stat.tStat,
    h2Stat.cohenD,
    "K05",
    vacuousFlags
  );
  hypotheses.push({
    id: "H2_Quanto_DriftSignFlip",
    title: "Pembalikan tanda rho membalik drift kuanto & harga MC Girsanov",
    status: h2St,
    measured: h2Stat.meanDiff,
    threshold: 0.0,
    se: h2Stat.se,
    t_stat: h2Stat.tStat,
    cohen_d: h2Stat.cohenD,
  });
  criteria.push({
    id: "K05",
    title: "H1-H2: Kontribusi drift kuanto & deteksi tanda korelasi",
    status: h1St === "tercapai" && h2St === "tercapai" ? "tercapai" : "belum tercapai",
    measured: `diff_Qd=${h1Stat.meanDiff.toFixed(2)}, t1=${h1Stat.tStat.toFixed(2)}, t2=${h2Stat.tStat.toFixed(2)}`,
    threshold: "t >= 2.8070 & drift flipped",
    se: Math.min(h1Stat.se, h2Stat.se),
    se_floor: SE_FLOOR,
    t_stat: Math.min(h1Stat.tStat, h2Stat.tStat),
    cohen_d: Math.min(h1Stat.cohenD, h2Stat.cohenD),
  });

  // H3 & H4 -> K06: C_C(+0.8) > C_C(-0.8) & spread grows as sigmaX: 0.12 -> 0.25
  const h3Stat = twoSampleTTest(cPos8.repMcCompo, cNeg8.repMcCompo);
  const h3St = evaluateCriterion(h3Stat.tStat >= Z_CRIT_BONF, h3Stat.meanDiff > 0, true, h3Stat.se, SE_FLOOR, h3Stat.tStat, h3Stat.cohenD, "K06", vacuousFlags);
  hypotheses.push({
    id: "H3_Compo_OppositeCorr",
    title: "Compo Call meningkat terhadap rho (+0.8 > -0.8), berlawanan dengan Quanto",
    status: h3St,
    measured: h3Stat.meanDiff,
    threshold: 0.0,
    se: h3Stat.se,
    t_stat: h3Stat.tStat,
    cohen_d: h3Stat.cohenD,
  });

  const c12Neg = findCell(cells, 0.12, "-0.8", 1.0, 2.0);
  const c12Pos = findCell(cells, 0.12, "0.8", 1.0, 2.0);
  const spread25 = cNeg8.repMcQuanto.map((v, i) => v - cPos8.repMcQuanto[i]);
  const spread12 = c12Neg.repMcQuanto.map((v, i) => v - c12Pos.repMcQuanto[i]);
  const h4Stat = twoSampleTTest(spread25, spread12);
  const h4St = evaluateCriterion(h4Stat.tStat >= Z_CRIT_BONF, h4Stat.meanDiff > 0, true, h4Stat.se, SE_FLOOR, h4Stat.tStat, h4Stat.cohenD, "K06", vacuousFlags);
  hypotheses.push({
    id: "H4_FxVol_Amplification",
    title: "Selisih korelasi Quanto tumbuh signifikan saat sigmaX: 0.12 -> 0.25",
    status: h4St,
    measured: h4Stat.meanDiff,
    threshold: 0.0,
    se: h4Stat.se,
    t_stat: h4Stat.tStat,
    cohen_d: h4Stat.cohenD,
  });
  criteria.push({
    id: "K06",
    title: "H3-H4: Arah berlawanan Compo & amplifikasi sigmaX",
    status: h3St === "tercapai" && h4St === "tercapai" ? "tercapai" : "belum tercapai",
    measured: `t_compo=${h3Stat.tStat.toFixed(2)}, t_amp=${h4Stat.tStat.toFixed(2)}`,
    threshold: "min_t >= 2.8070",
    se: Math.min(h3Stat.se, h4Stat.se),
    se_floor: SE_FLOOR,
    t_stat: Math.min(h3Stat.tStat, h4Stat.tStat),
    cohen_d: Math.min(h3Stat.cohenD, h4Stat.cohenD),
  });

  // H5 & H6 -> K07: Digital Quanto follows corr sign & Tenor T: 0.5 -> 2.0 amplifies drift adj
  const h5Stat = twoSampleTTest(cNeg8.repMcDigital, cPos8.repMcDigital);
  const h5St = evaluateCriterion(h5Stat.tStat >= Z_CRIT_BONF, h5Stat.meanDiff > 0, true, h5Stat.se, SE_FLOOR, h5Stat.tStat, h5Stat.cohenD, "K07", vacuousFlags);
  hypotheses.push({
    id: "H5_Digital_Quanto_Direction",
    title: "Digital Quanto Call mengikuti arah korelasi yang sama (-0.8 > +0.8)",
    status: h5St,
    measured: h5Stat.meanDiff,
    threshold: 0.0,
    se: h5Stat.se,
    t_stat: h5Stat.tStat,
    cohen_d: h5Stat.cohenD,
  });

  const cT05Neg = findCell(cells, 0.25, "-0.8", 1.0, 0.5);
  const cT05Zero = findCell(cells, 0.25, "0.0", 1.0, 0.5);
  const cT20Zero = findCell(cells, 0.25, "0.0", 1.0, 2.0);
  const premT20 = cNeg8.repMcQuanto.map((v, i) => v - cT20Zero.repMcQuanto[i]);
  const premT05 = cT05Neg.repMcQuanto.map((v, i) => v - cT05Zero.repMcQuanto[i]);
  const h6Stat = twoSampleTTest(premT20, premT05);
  const fwdGap20 = Math.abs(cNeg8.fwdQuanto - cT20Zero.fwdQuanto);
  const fwdGap05 = Math.abs(cT05Neg.fwdQuanto - cT05Zero.fwdQuanto);
  const h6St = evaluateCriterion(
    fwdGap20 > fwdGap05 && h6Stat.tStat >= Z_CRIT_BONF,
    fwdGap20 > fwdGap05,
    true,
    h6Stat.se,
    SE_FLOOR,
    h6Stat.tStat,
    h6Stat.cohenD,
    "K07",
    vacuousFlags
  );
  hypotheses.push({
    id: "H6_Tenor_Amplification",
    title: "Penyesuaian drift kuanto tumbuh saat tenor T: 0.5 -> 2.0",
    status: h6St,
    measured: h6Stat.meanDiff,
    threshold: 0.0,
    se: h6Stat.se,
    t_stat: h6Stat.tStat,
    cohen_d: h6Stat.cohenD,
  });
  criteria.push({
    id: "K07",
    title: "H5-H6: Digital Quanto & efek tenor T pada penyesuaian drift",
    status: h5St === "tercapai" && h6St === "tercapai" ? "tercapai" : "belum tercapai",
    measured: `t_dig=${h5Stat.tStat.toFixed(2)}, t_tenor=${h6Stat.tStat.toFixed(2)}`,
    threshold: "min_t >= 2.8070",
    se: Math.min(h5Stat.se, h6Stat.se),
    se_floor: SE_FLOOR,
    t_stat: Math.min(h5Stat.tStat, h6Stat.tStat),
    cohen_d: Math.min(h5Stat.cohenD, h6Stat.cohenD),
  });

  // H7 & H8 -> K08: Dynamic hedging FLIP vs calibrated (rho=0.4/0.8) P&L deficit & CVaR 5%
  const cFlip = findCell(cells, 0.25, "FLIP", 1.0, 2.0);
  const cCal = findCell(cells, 0.25, "0.4", 1.0, 2.0);
  const h7Stat = twoSampleTTest(cCal.repHedgePnl, cFlip.repHedgePnl); // calibrated - FLIP > 0
  const h7St = evaluateCriterion(
    cFlip.hedgeMeanPnl < 0.0 && h7Stat.tStat >= Z_CRIT_BONF,
    cFlip.hedgeMeanPnl < 0.0,
    true,
    h7Stat.se,
    SE_FLOOR,
    h7Stat.tStat,
    h7Stat.cohenD,
    "K08",
    vacuousFlags
  );
  hypotheses.push({
    id: "H7_Hedging_FlipDeficit",
    title: "Dynamic hedging FLIP mengalami defisit P&L signifikan vs terkalibrasi",
    status: h7St,
    measured: h7Stat.meanDiff,
    threshold: 0.0,
    se: h7Stat.se,
    t_stat: h7Stat.tStat,
    cohen_d: h7Stat.cohenD,
  });

  const h8Stat = twoSampleTTest(cCal.repHedgeCvar5, cFlip.repHedgeCvar5); // calibrated CVaR - FLIP CVaR > 0
  const h8St = evaluateCriterion(h8Stat.tStat >= Z_CRIT_BONF, h8Stat.meanDiff > 0, true, h8Stat.se, SE_FLOOR, h8Stat.tStat, h8Stat.cohenD, "K08", vacuousFlags);
  hypotheses.push({
    id: "H8_Hedging_FlipCVaR",
    title: "CVaR 5% P&L memburuk tajam pada skenario salah tanda korelasi FLIP",
    status: h8St,
    measured: h8Stat.meanDiff,
    threshold: 0.0,
    se: h8Stat.se,
    t_stat: h8Stat.tStat,
    cohen_d: h8Stat.cohenD,
  });
  criteria.push({
    id: "K08",
    title: "H7-H8: Dynamic hedging FLIP defisit P&L & memburuknya CVaR 5%",
    status: h7St === "tercapai" && h8St === "tercapai" ? "tercapai" : "belum tercapai",
    measured: `pnl_flip=${cFlip.hedgeMeanPnl.toFixed(2)}, t_pnl=${h7Stat.tStat.toFixed(2)}, t_cvar=${h8Stat.tStat.toFixed(2)}`,
    threshold: "min_t >= 2.8070",
    se: Math.min(h7Stat.se, h8Stat.se),
    se_floor: SE_FLOOR,
    t_stat: Math.min(h7Stat.tStat, h8Stat.tStat),
    cohen_d: Math.min(h7Stat.cohenD, h8Stat.cohenD),
  });

  // H9 -> K09: Placebo PLB_ZERO_CORR (rho = 0)
  const unadjQ = baseP.Xfix * bsVanillaCallDom(baseP.S0, baseP.Kf, baseP.rf, baseP.q, baseP.sigmaS, baseP.T) * Math.exp(-(baseP.rd - baseP.rf) * baseP.T);
  const cZeroCorr = findCell(cells, 0.25, "0.0", 1.0, 2.0);
  const plb1Err = Math.abs(cZeroCorr.fwdQuanto - baseP.S0 * Math.exp((baseP.rf - baseP.q) * baseP.T));
  const plb1Z = Math.abs(cZeroCorr.mcQuantoMean - unadjQ) / cZeroCorr.mcQuantoSe;
  const h9St = evaluateCriterion(
    plb1Err <= 1e-12 && plb1Z < Z_CRIT_BONF,
    plb1Err <= 1e-9,
    true,
    cZeroCorr.mcQuantoSe,
    SE_FLOOR,
    plb1Z,
    0.0,
    "K09",
    vacuousFlags
  );
  hypotheses.push({
    id: "H9_Placebo_ZeroCorr",
    title: "Kontrol negatif plasebo PLB_ZERO_CORR (rho=0) tanpa drift kuanto",
    status: h9St,
    measured: plb1Z,
    threshold: Z_CRIT_BONF,
    se: cZeroCorr.mcQuantoSe,
    t_stat: plb1Z,
    cohen_d: 0.0,
  });
  criteria.push({
    id: "K09",
    title: "H9: Kontrol negatif plasebo PLB_ZERO_CORR (rho=0)",
    status: h9St,
    measured: `fwd_err=${plb1Err.toExponential(2)}, |t|=${plb1Z.toFixed(3)}`,
    threshold: "<= 1e-12 & |t| < 2.8070",
    se: cZeroCorr.mcQuantoSe,
    se_floor: SE_FLOOR,
    t_stat: plb1Z,
    cohen_d: 0.0,
  });

  // H10 -> K10: Placebo PLB_ZERO_FXVOL (sigmaX = 0)
  const cZeroFxNeg = findCell(cells, 0.0, "-0.8", 1.0, 2.0);
  const cZeroFxPos = findCell(cells, 0.0, "0.8", 1.0, 2.0);
  const fxDiffQ = Math.abs(cZeroFxNeg.quantoCall - cZeroFxPos.quantoCall);
  const fxDiffC = Math.abs(cZeroFxNeg.compoCall - cZeroFxPos.compoCall);
  const cegaZero = Math.max(Math.abs(cZeroFxNeg.cegaQuanto), Math.abs(cZeroFxNeg.cegaCompo));
  const plb2MaxDiff = Math.max(fxDiffQ, fxDiffC, cegaZero);
  const h10St = evaluateCriterion(
    plb2MaxDiff <= 1e-12,
    plb2MaxDiff <= 1e-9,
    false,
    0,
    SE_FLOOR,
    0,
    0,
    "K10",
    vacuousFlags
  );
  hypotheses.push({
    id: "H10_Placebo_ZeroFxVol",
    title: "Kontrol negatif plasebo PLB_ZERO_FXVOL (sigmaX=0) invarian terhadap rho",
    status: h10St,
    measured: plb2MaxDiff,
    threshold: 1e-12,
    se: 0.0,
    t_stat: 0.0,
    cohen_d: 0.0,
  });
  criteria.push({
    id: "K10",
    title: "H10: Kontrol negatif plasebo PLB_ZERO_FXVOL (sigmaX=0)",
    status: h10St,
    measured: `max_diff=${plb2MaxDiff.toExponential(3)}`,
    threshold: "<= 1e-12",
  });

  // K11: 108 cells x 96 reps finite + 3x code depth (logic_lines_total >= 3000, non_catalog >= 2800)
  const allFinite =
    cells.length === 108 &&
    cells.every(
      (c) =>
        Number.isFinite(c.quantoCall) &&
        Number.isFinite(c.compoCall) &&
        Number.isFinite(c.mcQuantoMean) &&
        Number.isFinite(c.girsanovQuantoMean) &&
        Number.isFinite(c.hedgeMeanPnl)
    );
  const depthOk = logicLinesTotal >= 3000 && logicLinesNonCatalog >= 2800;
  const k11St = evaluateCriterion(allFinite && depthOk, allFinite, false, 0, SE_FLOOR, 0, 0, "K11", vacuousFlags);
  criteria.push({
    id: "K11",
    title: "Peta 3x: 108 sel x 96 replikasi bebas NaN/Inf & >= 3000 baris logika",
    status: k11St,
    measured: `${cells.length}/108 finite, lines=${logicLinesTotal} (non_cat=${logicLinesNonCatalog})`,
    threshold: "108/108 finite & >= 3000 (>= 2800 non_cat)",
  });

  // K12: Vacuous detector
  const k12St = evaluateCriterion(vacuousDetectorOk, false, false, 0, SE_FLOOR, 0, 0, "K12", vacuousFlags);
  criteria.push({
    id: "K12",
    title: "Detektor hampa teruji (se < se_floor, |t| > 1e3, |d| > 50)",
    status: k12St,
    measured: vacuousDetectorOk ? "3/3 triggers detected" : "failed",
    threshold: "3/3 triggers detected",
  });

  // K13: Multi-worker deterministic parity
  const k13St = evaluateCriterion(parityOk, false, false, 0, SE_FLOOR, 0, 0, "K13", vacuousFlags);
  criteria.push({
    id: "K13",
    title: "Paritas deterministik multi-worker (1/2/4/8)",
    status: k13St,
    measured: parityOk ? "bit-identical" : "mismatch",
    threshold: "bit-identical checksum",
  });

  // K14: Schema & TS standards
  const k14St = evaluateCriterion(schemaOk, false, false, 0, SE_FLOOR, 0, 0, "K14", vacuousFlags);
  criteria.push({
    id: "K14",
    title: "Kelengkapan skema results.json & kepatuhan standar TypeScript",
    status: k14St,
    measured: schemaOk ? "complete" : "incomplete",
    threshold: "QNT-11..17 & TS-01..07",
  });

  const criteriaSummary = {
    total: criteria.length,
    tercapai: criteria.filter((c) => c.status === "tercapai").length,
    sebagian: criteria.filter((c) => c.status === "sebagian").length,
    belum_tercapai: criteria.filter((c) => c.status === "belum tercapai").length,
    hampa: criteria.filter((c) => c.status === "hampa").length,
    belum_diketahui: criteria.filter((c) => c.status === "belum diketahui").length,
  };

  return { anchors, hypotheses, criteriaSummary, criteria, vacuousFlags };
}
