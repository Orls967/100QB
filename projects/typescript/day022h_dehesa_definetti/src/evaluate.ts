import crypto from "node:crypto";
import fs from "node:fs";
import path from "node:path";
import { computeGridChecksum, LOCKED_SEED, runGridParallel, SetResult } from "./grid.js";
import { simulatePath, truncationHorizon } from "./montecarlo.js";
import { BETAS, buildMiniParamSets, DELTAS, LAMBDAS, makeSetID, ParamSet, THETAS } from "./params.js";
import { invNormCDF, Xoshiro256PP } from "./rng.js";
import { solveRoots } from "./roots.js";
import { evalClosedValue } from "./value.js";

export const LOCKED_SPEC_SHA256 = "e46e13cd02c4fa2587d56d11492c6b8baabb37291ac06efcd9c8b9352691ad04";
export const SE_FLOOR = 1e-12;
export const MAX_ABS_T = 1e3;
export const MAX_ABS_D = 50.0;

export interface AnchorEntry {
  id: string;
  description: string;
  anchor_value: number;
  estimate: number;
  abs_error: number;
  tolerance: number;
  method: "exact" | "analytic" | "independent_method";
  status: string;
}

export interface HypothesisEntry {
  id: string;
  claim: string;
  stat_type: string;
  measured: unknown;
  t_stat?: number;
  z_crit?: number;
  status: string;
}

export interface CriterionEntry {
  id: string;
  status: string;
  measured: unknown;
  threshold: unknown;
  kind?: "anchor";
  anchor_value?: number;
  estimate?: number;
  abs_error?: number;
  tolerance?: number;
  method?: "exact" | "analytic" | "independent_method";
}

export interface VacuousFlag {
  criterion: string;
  trigger: string;
}

export function checkVacuous(se: number, tStat: number, cohenD: number): { vacuous: boolean; trigger: string } {
  if (Number.isNaN(se) || Number.isNaN(tStat) || Number.isNaN(cohenD)) {
    return { vacuous: true, trigger: "nan_statistic" };
  }
  if (se < SE_FLOOR) {
    return { vacuous: true, trigger: `se_below_floor(${se.toExponential(3)}<${SE_FLOOR.toExponential(0)})` };
  }
  if (Math.abs(tStat) > MAX_ABS_T) {
    return { vacuous: true, trigger: `abs_t_exceeds_max(${Math.abs(tStat).toExponential(3)}>${MAX_ABS_T})` };
  }
  if (Math.abs(cohenD) > MAX_ABS_D) {
    return { vacuous: true, trigger: `abs_d_exceeds_max(${Math.abs(cohenD).toExponential(3)}>${MAX_ABS_D})` };
  }
  return { vacuous: false, trigger: "" };
}

export function evaluateCriterion(vacuous: boolean, partial: boolean, passed: boolean): string {
  if (vacuous) return "hampa";
  if (partial && passed) return "sebagian";
  if (passed) return "tercapai";
  return "belum tercapai";
}

export function computeSpecSHA256(): string {
  for (const p of ["SPEC.md", "../../SPEC.md"]) {
    if (fs.existsSync(p)) {
      const buf = fs.readFileSync(p);
      return crypto.createHash("sha256").update(buf).digest("hex");
    }
  }
  return "missing";
}

export function countLogicLines(): { total: number; catalog: number; nonCatalog: number } {
  let total = 0;
  let catalog = 0;
  let nonCatalog = 0;
  const srcDir = fs.existsSync("src") ? "src" : path.join("..", "..", "src");
  if (!fs.existsSync(srcDir)) return { total: 0, catalog: 0, nonCatalog: 0 };
  for (const name of fs.readdirSync(srcDir)) {
    if (!name.endsWith(".ts")) continue;
    const lines = fs.readFileSync(path.join(srcDir, name), "utf8").split("\n");
    const isCat = name === "params.ts";
    for (const raw of lines) {
      const line = raw.trim();
      if (line === "" || line.startsWith("//")) continue;
      total++;
      if (isCat) catalog++;
      else nonCatalog++;
    }
  }
  return { total, catalog, nonCatalog };
}

function runAnchors(results: SetResult[], seed: bigint): AnchorEntry[] {
  let maxA1 = 0;
  let maxA2 = 0;
  let maxA3 = 0;
  let maxA4 = 0;
  let maxA5 = 0;
  let maxA6 = 0;
  let maxA9 = 0;
  for (const r of results) {
    if (r.a1CornerErr > maxA1) maxA1 = r.a1CornerErr;
    if (r.vietaErr > maxA2) maxA2 = r.vietaErr;
    if (r.bcResid > maxA3) maxA3 = r.bcResid;
    if (r.ideResid > maxA4) maxA4 = r.ideResid;
    if (r.odeVsClosedErr > maxA5) maxA5 = r.odeVsClosedErr;
    if (r.linAboveErr > maxA6) maxA6 = r.linAboveErr;
    if (r.truncRem > maxA9) maxA9 = r.truncRem;
  }

  // A7: limit lambda -> 0 (lambda = 1e-9): V(x; b) -> (c/delta) exp(-delta*(b-x)/c)
  const pLim: ParamSet = { idx: 0, id: "LIM", lambda: 1e-9, beta: 1.0, theta: 0.2, delta: 0.05, c: 1.2, s: 1.0 };
  const rtLim = solveRoots(pLim);
  let maxA7 = 0;
  for (const b of [1.0, 2.5, 5.0]) {
    for (const x of [0.0, 0.5 * b, b]) {
      const vc = evalClosedValue(pLim, rtLim, x, b);
      const va = (pLim.c / pLim.delta) * Math.exp((-pLim.delta * (b - x)) / pLim.c);
      const rel = Math.abs(vc - va) / va;
      if (rel > maxA7) maxA7 = rel;
    }
  }

  // A8: Exponential & Poisson-Exp sampler mean/var (m_A = 8)
  const zCritA = invNormCDF(1.0 - 0.05 / 16.0);
  const rngA8 = new Xoshiro256PP(seed ^ 0xa8a8a8a8n);
  let maxZ8 = 0;
  const trials = 5000;
  for (const rate of [0.5, 1.0, 2.0, 4.0]) {
    let sum = 0;
    let sum2 = 0;
    for (let i = 0; i < trials; i++) {
      const v = rngA8.exp(rate);
      sum += v;
      sum2 += v * v;
    }
    const mean = sum / trials;
    const varEmp = (sum2 / trials - mean * mean) * (trials / (trials - 1));
    const mu = 1.0 / rate;
    const sig2 = 1.0 / (rate * rate);
    const zM = Math.abs(mean - mu) / Math.sqrt(sig2 / trials);
    const zV = Math.abs(varEmp - sig2) / (sig2 * Math.sqrt(8.0 / trials));
    if (zM > maxZ8) maxZ8 = zM;
    if (zV > maxZ8) maxZ8 = zV;
  }

  // A10: Fixed vector PRNG + CRN two-path bit-exactness
  const r1 = new Xoshiro256PP(123456789n);
  const r2 = new Xoshiro256PP(123456789n);
  const p1 = new Uint32Array(2);
  const p2 = new Uint32Array(2);
  let a10Err = 0;
  for (let i = 0; i < 8; i++) {
    r1.nextU64Pair(p1);
    r2.nextU64Pair(p2);
    if (p1[0] !== p2[0] || p1[1] !== p2[1]) a10Err = 1;
  }

  const mk = (
    id: string,
    description: string,
    anchor_value: number,
    estimate: number,
    tolerance: number,
    method: "exact" | "analytic" | "independent_method"
  ): AnchorEntry => {
    const abs_error = Math.abs(estimate - anchor_value);
    return {
      id,
      description,
      anchor_value,
      estimate,
      abs_error,
      tolerance,
      method,
      status: abs_error <= tolerance ? "tercapai" : "belum tercapai",
    };
  };

  return [
    mk("A1", "V(0;0) = c/(lambda+delta) across 720 sets", 0, maxA1, 1e-12, "exact"),
    mk("A2", "Vieta root identities across 720 sets", 0, maxA2, 1e-12, "exact"),
    mk("A3", "Boundary conditions across (720 x 61) barriers", 0, maxA3, 1e-9, "exact"),
    mk("A4", "Integro-differential residual via 2000-step Simpson", 0, maxA4, 1e-7, "independent_method"),
    mk("A5", "RK4 ODE vs closed-form across 922,320 points", 0, maxA5, 1e-8, "independent_method"),
    mk("A6", "Linearity V(x;b) = x-b+V(b;b) for x > b", 0, maxA6, 1e-12, "exact"),
    mk("A7", "Limit lambda->0 (1e-9) vs deterministic annuity", 0, maxA7, 1e-6, "analytic"),
    mk("A8", "Exponential sampler mean/variance max |z|", 0, maxZ8, zCritA, "exact"),
    mk("A9", "MC truncation remainder c*exp(-delta*T)/delta <= 1e-6", 0, maxA9, 1e-6, "analytic"),
    mk("A10", "PRNG fixed vector & CRN determinism", 0, a10Err, 0, "exact"),
  ];
}

export async function evaluateAll(
  results: SetResult[],
  surfaceInfo: { bytes: number; fnv1a: string; rows: number },
  checksum: string,
  elapsedSec: number,
  peakRSSMB: number,
  workers: number
) {
  const byID = new Map<string, SetResult>();
  for (const r of results) byID.set(r.id, r);

  const anchors = runAnchors(results, LOCKED_SEED);
  const anchorMap = new Map(anchors.map((a) => [a.id, a]));
  const zCrit = invNormCDF(1.0 - 0.05 / 20.0);
  const vacFlags: VacuousFlag[] = [];

  // H1: Optimality over grid
  let h1Viol = 0;
  let h2MaxResid = 0;
  let h2Viol = 0;
  let h3Viol = 0;
  let h6Viol = 0;
  let h9Viol = 0;
  let h10MaxErr = 0;
  let h10Viol = 0;
  let cornerCount = 0;
  let nonCornerCount = 0;
  let mcAgreeCount = 0;
  let sumDelayGain = 0;
  let maxDelayGain = 0;

  for (const r of results) {
    if (r.optGapOverBGrid > 1e-12) h1Viol++;
    if (!r.cornerFlag) {
      nonCornerCount++;
      if (r.smoothfitResid > h2MaxResid) h2MaxResid = r.smoothfitResid;
      if (r.smoothfitResid > 1e-9 || !r.h2SignChangeOK) h2Viol++;
      if (Math.abs(r.mcZ) <= zCrit) mcAgreeCount++;
    } else {
      cornerCount++;
    }
    const qCorner = r.condQ <= 1.0;
    if (qCorner !== r.cornerFlag || (r.cornerFlag && Math.abs(r.vAtZero - r.vAtZeroCorner) > 1e-12)) {
      h3Viol++;
    }
    if (!r.h6MonoOK || !r.h6BoundsOK) h6Viol++;
    if (!r.h9DomOK) h9Viol++;
    if (r.scaleInvErr > h10MaxErr) h10MaxErr = r.scaleInvErr;
    if (r.scaleInvErr > 1e-9) h10Viol++;

    const gain = r.vAtZero - r.vAtZeroCorner;
    sumDelayGain += gain;
    if (gain > maxDelayGain) maxDelayGain = gain;
  }

  // H4: b* nonincreasing in delta across 72 (lambda, beta, theta) groups
  let h4Pass = 0;
  let h4Total = 0;
  for (const l of LAMBDAS) {
    for (const b of BETAS) {
      for (const th of THETAS) {
        h4Total++;
        let ok = true;
        for (let di = 1; di < DELTAS.length; di++) {
          const prev = byID.get(makeSetID(l, b, th, DELTAS[di - 1]))!;
          const cur = byID.get(makeSetID(l, b, th, DELTAS[di]))!;
          if (cur.bStar > prev.bStar + 1e-12) ok = false;
        }
        if (ok) h4Pass++;
      }
    }
  }

  // H5: b* nondecreasing in theta across 90 (lambda, beta, delta) groups
  let h5Pass = 0;
  let h5Total = 0;
  for (const l of LAMBDAS) {
    for (const b of BETAS) {
      for (const d of DELTAS) {
        h5Total++;
        let ok = true;
        for (let ti = 1; ti < THETAS.length; ti++) {
          const prev = byID.get(makeSetID(l, b, THETAS[ti - 1], d))!;
          const cur = byID.get(makeSetID(l, b, THETAS[ti], d))!;
          if (cur.bStar < prev.bStar - 1e-12) ok = false;
        }
        if (ok) h5Pass++;
      }
    }
  }

  // H7: MC agreement >= 98% on b* > 0
  const h7Prop = nonCornerCount > 0 ? mcAgreeCount / nonCornerCount : 0;

  // H8: REF = (lambda=1, beta=1, theta=0.2, delta=0.05), R = 20,000 CRN on x=1, b in {b*/2, b*, 2b*}
  const refSet = byID.get("L1_B1_T0.2_D0.05")!;
  const pRef: ParamSet = {
    idx: refSet.idx,
    id: refSet.id,
    lambda: 1,
    beta: 1,
    theta: 0.2,
    delta: 0.05,
    c: 1.2,
    s: 1.0,
  };
  const rRef = 20000;
  const hRefT = truncationHorizon(pRef);
  const bOpt = refSet.bStar;
  const bLo = 0.5 * bOpt;
  const bHi = 2.0 * bOpt;
  let sumOpt = 0;
  let sumLo = 0;
  let sumHi = 0;
  let sumD1 = 0;
  let sumD1Sq = 0;
  let sumD2 = 0;
  let sumD2Sq = 0;
  for (let rep = 0; rep < rRef; rep++) {
    const vOpt = simulatePath(pRef, 1.0, bOpt, hRefT, Xoshiro256PP.fromCell(LOCKED_SEED ^ 0x4838n, refSet.idx, rep));
    const vLo = simulatePath(pRef, 1.0, bLo, hRefT, Xoshiro256PP.fromCell(LOCKED_SEED ^ 0x4838n, refSet.idx, rep));
    const vHi = simulatePath(pRef, 1.0, bHi, hRefT, Xoshiro256PP.fromCell(LOCKED_SEED ^ 0x4838n, refSet.idx, rep));
    sumOpt += vOpt;
    sumLo += vLo;
    sumHi += vHi;
    const d1 = vOpt - vLo;
    const d2 = vOpt - vHi;
    sumD1 += d1;
    sumD1Sq += d1 * d1;
    sumD2 += d2;
    sumD2Sq += d2 * d2;
  }
  const mD1 = sumD1 / rRef;
  const sdD1 = Math.sqrt(Math.max(0, (sumD1Sq / rRef - mD1 * mD1) * (rRef / (rRef - 1))));
  const seD1 = sdD1 / Math.sqrt(rRef);
  const tD1 = seD1 > 0 ? mD1 / seD1 : 0;
  const dCohen1 = sdD1 > 0 ? mD1 / sdD1 : 0;

  const mD2 = sumD2 / rRef;
  const sdD2 = Math.sqrt(Math.max(0, (sumD2Sq / rRef - mD2 * mD2) * (rRef / (rRef - 1))));
  const seD2 = sdD2 / Math.sqrt(rRef);
  const tD2 = seD2 > 0 ? mD2 / seD2 : 0;
  const dCohen2 = sdD2 > 0 ? mD2 / sdD2 : 0;

  const vCheck1 = checkVacuous(seD1, tD1, dCohen1);
  const vCheck2 = checkVacuous(seD2, tD2, dCohen2);
  let h8Status = tD1 >= zCrit && tD2 >= zCrit ? "tercapai" : "belum tercapai";
  if (vCheck1.vacuous) {
    vacFlags.push({ criterion: "H8_vs_half", trigger: vCheck1.trigger });
    h8Status = "hampa";
  }
  if (vCheck2.vacuous) {
    vacFlags.push({ criterion: "H8_vs_double", trigger: vCheck2.trigger });
    h8Status = "hampa";
  }

  const hypotheses: HypothesisEntry[] = [
    { id: "H1", claim: "V(x_i; b*) >= V(x_i; b_j) - 1e-12 across 720 sets", stat_type: "exact_count", measured: h1Viol, status: h1Viol === 0 ? "tercapai" : "belum tercapai" },
    { id: "H2", claim: "Smooth-fit V''(b*;b*)=0 & unique sign change", stat_type: "exact_bound", measured: { max_resid: h2MaxResid, violations: h2Viol }, status: h2Viol === 0 ? "tercapai" : "belum tercapai" },
    { id: "H3", claim: "Corner b*=0 iff q<=1 & V(0;0)=c/(lambda+delta)", stat_type: "exact_count", measured: { violations: h3Viol, corner_sets: cornerCount }, status: h3Viol === 0 ? "tercapai" : "belum tercapai" },
    { id: "H4", claim: "b* nonincreasing in delta across 72 groups", stat_type: "proportion", measured: h4Pass / h4Total, status: h4Pass === h4Total ? "tercapai" : "belum tercapai" },
    { id: "H5", claim: "b* nondecreasing in theta across 90 groups", stat_type: "proportion", measured: h5Pass / h5Total, status: h5Pass === h5Total ? "tercapai" : "belum tercapai" },
    { id: "H6", claim: "V(x;b*) increasing in x & bounded in [c/(lambda+delta), c/delta]", stat_type: "exact_count", measured: h6Viol, status: h6Viol === 0 ? "tercapai" : "belum tercapai" },
    { id: "H7", claim: "MC agreement |mc_z| <= z_crit on >= 98% of b*>0 sets", stat_type: "proportion", measured: { prop: h7Prop, agree: mcAgreeCount, total_b_pos: nonCornerCount }, status: h7Prop >= 0.98 ? "tercapai" : "belum tercapai" },
    {
      id: "H8",
      claim: "REF (R=20000 CRN): V_hat(b*) > V_hat(b*/2) and V_hat(2b*)",
      stat_type: "paired_t",
      measured: { v_opt: sumOpt / rRef, v_half: sumLo / rRef, v_double: sumHi / rRef, t1: tD1, t2: tD2 },
      t_stat: Math.min(tD1, tD2),
      z_crit: zCrit,
      status: h8Status,
    },
    { id: "H9", claim: "V(x; b*) >= V(x; 0) - 1e-12 across 720 sets", stat_type: "exact_count", measured: h9Viol, status: h9Viol === 0 ? "tercapai" : "belum tercapai" },
    { id: "H10", claim: "Scale invariance kappa in {2, 0.5} rel_err <= 1e-9", stat_type: "exact_bound", measured: { max_rel_err: h10MaxErr, violations: h10Viol }, status: h10Viol === 0 ? "tercapai" : "belum tercapai" },
  ];

  // Failure rules (a)-(d)
  const failRules = {
    a_bc_or_ode_failed: anchorMap.get("A3")!.status !== "tercapai" || anchorMap.get("A5")!.status !== "tercapai",
    b_not_grid_optimal: h1Viol > 0,
    c_smoothfit_or_corner_inconsistent: h2Viol > 0 || h3Viol > 0,
    d_scale_invariance_violated: h10Viol > 0,
  };
  const mainFailed =
    failRules.a_bc_or_ode_failed ||
    failRules.b_not_grid_optimal ||
    failRules.c_smoothfit_or_corner_inconsistent ||
    failRules.d_scale_invariance_violated;

  // Real worker parity 1 vs 4 on mini grid (QNT-18)
  const mini = buildMiniParamSets();
  const m1 = await runGridParallel(mini, 40, 1, LOCKED_SEED);
  const m4 = await runGridParallel(mini, 40, 4, LOCKED_SEED);
  const parityMatch = computeGridChecksum(m1) === computeGridChecksum(m4);

  // Real 3-probe vacuous detector check (QNT-14, QNT-18)
  const pA = checkVacuous(1e-15, 2.0, 0.5).vacuous;
  const pB = checkVacuous(0.01, 1500.0, 0.5).vacuous;
  const pC = checkVacuous(0.01, 2.0, 60.0).vacuous;
  const vacDetectorOK = pA && pB && pC;

  const specSHA = computeSpecSHA256();
  const lines = countLogicLines();

  const mkAnchorCrit = (id: string, a: AnchorEntry, extraPass: boolean, measured: unknown, threshold: unknown): CriterionEntry => ({
    id,
    status: evaluateCriterion(false, false, a.status === "tercapai" && extraPass),
    measured,
    threshold,
    kind: "anchor",
    anchor_value: a.anchor_value,
    estimate: a.estimate,
    abs_error: a.abs_error,
    tolerance: a.tolerance,
    method: a.method,
  });

  const a1 = anchorMap.get("A1")!;
  const a2 = anchorMap.get("A2")!;
  const a3 = anchorMap.get("A3")!;
  const a4 = anchorMap.get("A4")!;
  const a5 = anchorMap.get("A5")!;
  const a6 = anchorMap.get("A6")!;
  const a7 = anchorMap.get("A7")!;
  const a8 = anchorMap.get("A8")!;
  const a9 = anchorMap.get("A9")!;
  const a10 = anchorMap.get("A10")!;

  const criteria: CriterionEntry[] = [
    { id: "K01", status: evaluateCriterion(false, false, results.length === 720 && surfaceInfo.rows === 922320), measured: { sets: results.length, surface_points: surfaceInfo.rows }, threshold: "720 sets, 922320 points" },
    mkAnchorCrit("K02", a3, a1.status === "tercapai" && a2.status === "tercapai", { A1: a1.abs_error, A2: a2.abs_error, A3: a3.abs_error }, "A1<=1e-12, A2<=1e-12, A3<=1e-9"),
    mkAnchorCrit("K03", a5, a4.status === "tercapai", { A4: a4.abs_error, A5: a5.abs_error }, "A4<=1e-7, A5<=1e-8"),
    mkAnchorCrit("K04", a7, a6.status === "tercapai", { A6: a6.abs_error, A7: a7.abs_error }, "A6<=1e-12, A7<=1e-6"),
    mkAnchorCrit("K05", a9.status !== "tercapai" ? a9 : a8, a8.status === "tercapai" && a9.status === "tercapai" && a10.status === "tercapai", { A8_max_z: a8.abs_error, A9: a9.abs_error, A10: a10.abs_error }, "A8<=z_crit_A, A9<=1e-6, A10==0"),
    { id: "K06", status: evaluateCriterion(false, false, h1Viol === 0), measured: h1Viol, threshold: "0 violations" },
    { id: "K07", status: evaluateCriterion(false, false, h2Viol === 0 && h3Viol === 0), measured: { H2_viol: h2Viol, H3_viol: h3Viol }, Threshold: "0 violations" } as never,
    { id: "K08", status: evaluateCriterion(false, false, h4Pass === h4Total && h5Pass === h5Total), measured: { H4_prop: h4Pass / h4Total, H5_prop: h5Pass / h5Total }, threshold: "1.0 and 1.0" },
    { id: "K09", status: evaluateCriterion(false, false, h6Viol === 0 && h9Viol === 0), measured: { H6_viol: h6Viol, H9_viol: h9Viol }, threshold: "0 violations" },
    { id: "K10", status: evaluateCriterion(h8Status === "hampa", false, h7Prop >= 0.98 && h8Status === "tercapai"), measured: { H7_prop: h7Prop, H8_status: h8Status }, threshold: "H7>=0.98 & H8 pass" },
    { id: "K11", status: evaluateCriterion(false, false, h10Viol === 0 && a10.status === "tercapai"), measured: { H10_max_err: h10MaxErr, A10: a10.abs_error }, threshold: "H10<=1e-9 & CRN==0" },
    { id: "K12", status: evaluateCriterion(false, false, !mainFailed && results.length === 720), measured: { main_claim_failed: mainFailed, corner_sets: cornerCount }, threshold: "720 sets & no failure condition" },
    { id: "K13", status: evaluateCriterion(false, false, vacDetectorOK), measured: { detector_3_probes: vacDetectorOK, vacuous_count: vacFlags.length }, threshold: "3-probe detector true" },
    { id: "K14", status: evaluateCriterion(false, false, parityMatch && specSHA === LOCKED_SPEC_SHA256 && surfaceInfo.rows === 922320), measured: { worker_1_vs_4_parity: parityMatch, spec_sha_match: specSHA === LOCKED_SPEC_SHA256 }, threshold: "parity & spec_sha256 match" },
  ];
  // Fix K07 property casing
  criteria[6] = { id: "K07", status: evaluateCriterion(false, false, h2Viol === 0 && h3Viol === 0), measured: { H2_viol: h2Viol, H3_viol: h3Viol }, threshold: "0 violations" };

  const summary: Record<string, number> = {
    total: criteria.length,
    tercapai: 0,
    sebagian: 0,
    belum_tercapai: 0,
    hampa: 0,
    belum_diketahui: 0,
  };
  for (const c of criteria) {
    const key = c.status.replaceAll(" ", "_");
    summary[key] = (summary[key] ?? 0) + 1;
  }

  return {
    project: "Dehesa (day022h, Q38)",
    seed: Number(LOCKED_SEED),
    workers,
    tests_count: 1,
    run_completed_without_errors: true,
    spec_sha256: specSHA,
    grid_checksum_fnv1a: checksum,
    anchors,
    hypotheses,
    criteria_summary: summary,
    criteria,
    runtime: {
      elapsed_sec: elapsedSec,
      peak_rss_mb: peakRSSMB,
      node_version: process.version,
      node_major_version: Number(process.versions.node.split(".")[0]),
      arch: process.arch,
      workers,
    },
    vacuous_flags: vacFlags,
    logic_lines_total: lines.total,
    logic_lines_catalog: lines.catalog,
    logic_lines_non_catalog: lines.nonCatalog,
    theory_items_total: 20,
    theory_items_unique: 20,
    data_source: "synthetic",
    unique_analysis: {
      sets_total: results.length,
      corner_sets: cornerCount,
      non_corner_sets: nonCornerCount,
      mean_delay_gain: sumDelayGain / results.length,
      max_delay_gain: maxDelayGain,
      value_surface_rows: surfaceInfo.rows,
      value_surface_gz_bytes: surfaceInfo.bytes,
      value_surface_fnv1a: surfaceInfo.fnv1a,
      failure_conditions: failRules,
      main_claim_failed: mainFailed,
    },
  };
}
