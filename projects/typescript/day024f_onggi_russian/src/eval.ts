// Criterion evaluator (QNT-11..QNT-19), anchors A1..A10, hypotheses H1..H10,
// vacuous/hampa detector, and K01..K14 for day024f (Onggi — Q13 Russian Option).

import { performance } from 'node:perf_hooks';
import { FULL_CELLS_EXPECTED, FULL_NY, SMALL_NY, verifyBigIntVsDecimalStrings } from './bigcount.js';
import { FullRunBundle, buildGridSpec, runMiniChecksum } from './grid.js';
import { runClassifyStage } from './pool.js';
import { Xoshiro256PP, deriveStreamSeed, verifyFixedPrngVectors } from './rng.js';
import { FULL_BLOCKS, FULL_ROWS } from './russian.js';
import { invNormCdf } from './special.js';

export type AnchorMethod = 'exact' | 'analytic' | 'independent_method';

export interface VacuousFlag {
  criterion: string;
  trigger: string;
}

export interface AnchorResult {
  id: string;
  kind: 'anchor';
  anchor_value: number;
  estimate: number;
  abs_error: number;
  tolerance: number;
  method: AnchorMethod;
  status: string;
}

export interface HypothesisResult {
  id: string;
  claim: string;
  statistic: string;
  measured: number;
  threshold: number;
  status: string;
}

export interface CriterionResult {
  id: string;
  status: string;
  measured: string;
  threshold: string;
  kind?: 'anchor';
  anchor_value?: number;
  estimate?: number;
  abs_error?: number;
  tolerance?: number;
  method?: AnchorMethod;
}

export interface RunAudit {
  fullMode: boolean;
  specSha256: string;
  trackedFilesCount: number;
  testsCount: number;
  vacuousProbesPassed: number;
  gcExposed: boolean;
  loopAllocs: number;
  heapDeltaBytes: number;
  parityMatch: boolean;
  parityHash: string;
  jitlessChecked: boolean;
  jitlessMatch: boolean;
  jitlessHash: string;
  compareProvided: boolean;
  run1Checksum: string;
  run2Checksum: string;
  compareMatch: boolean;
  archivesOk: boolean;
  maxArchiveBytes: number;
  elapsedBeforeAnchorsSec: number;
  peakRssMb: number;
}

export interface EvalBundle {
  anchors: AnchorResult[];
  hypotheses: HypothesisResult[];
  criteria: CriterionResult[];
  vacuousFlags: VacuousFlag[];
  unique: Record<string, unknown>;
  anchorsElapsedSec: number;
}

const SE_FLOOR = 1e-12;
const MAX_T_STAT = 1e3;
const MAX_COHEN_D = 50.0;
const MAX_ARCHIVE_BYTES = 8 * 1024 * 1024;
const MAX_TRACKED_FILES = 60;
const RUNTIME_LIMIT_SEC = 5400.0;
const PEAK_RSS_LIMIT_MB = 2048.0;

// Bonferroni critical z for m_A = 28 stochastic anchor tests (A6: 24, A7: 4), alpha = 0.01 two-sided.
export function zCritA(): number {
  return invNormCdf(1.0 - 0.01 / (2.0 * 28.0));
}

// Single authoritative criterion status mapper (QNT-11, QNT-14, QNT-19).
export function evaluateCriterion(
  id: string,
  measured: number,
  threshold: number,
  op: '>=' | '<=' | '==',
  se: number,
  tStat: number,
  cohenD: number,
  checkVacuous: boolean,
  flags: VacuousFlag[],
): string {
  if (!Number.isFinite(measured) || !Number.isFinite(threshold)) {
    return 'belum diketahui';
  }
  if (checkVacuous) {
    const triggers: string[] = [];
    if (Number.isFinite(se) && se < SE_FLOOR) {
      triggers.push(`se=${se.toExponential(3)} < 1e-12`);
    }
    if (Number.isFinite(tStat) && Math.abs(tStat) > MAX_T_STAT) {
      triggers.push(`|t_stat|=${Math.abs(tStat).toExponential(3)} > 1e3`);
    }
    if (Number.isFinite(cohenD) && Math.abs(cohenD) > MAX_COHEN_D) {
      triggers.push(`|cohen_d|=${Math.abs(cohenD).toExponential(3)} > 50`);
    }
    if (triggers.length > 0) {
      flags.push({ criterion: id, trigger: triggers.join('; ') });
      return 'hampa';
    }
  }
  let ok = false;
  if (op === '>=') ok = measured >= threshold;
  else if (op === '<=') ok = measured <= threshold;
  else ok = measured === threshold;
  return ok ? 'tercapai' : 'belum tercapai';
}

// Real synthetic vacuous-detector probes (QNT-14, QNT-18).
export function runVacuousDetectorProbes(): number {
  let passed = 0;
  const f1: VacuousFlag[] = [];
  if (evaluateCriterion('PROBE_SE', 1.0, 0.5, '>=', 0.0, 0.0, 0.0, true, f1) === 'hampa' && f1.length === 1) {
    passed++;
  }
  const f2: VacuousFlag[] = [];
  if (evaluateCriterion('PROBE_T', 1.0, 0.5, '>=', 1e-3, 1500.0, 0.0, true, f2) === 'hampa' && f2.length === 1) {
    passed++;
  }
  const f3: VacuousFlag[] = [];
  if (evaluateCriterion('PROBE_D', 1.0, 0.5, '>=', 1e-3, 10.0, 75.0, true, f3) === 'hampa' && f3.length === 1) {
    passed++;
  }
  return passed;
}

export async function buildEvaluation(
  bundle: FullRunBundle,
  seed: number,
  workers: number,
  audit: RunAudit,
): Promise<EvalBundle> {
  const tAnch0 = performance.now();
  const zCrit = zCritA();
  const anchors: AnchorResult[] = [];
  const hypotheses: HypothesisResult[] = [];
  const criteria: CriterionResult[] = [];
  const vacuousFlags: VacuousFlag[] = [];

  const addAnchor = (
    id: string,
    anchorVal: number,
    est: number,
    tol: number,
    method: AnchorMethod,
  ): void => {
    const absErr = Math.abs(est - anchorVal);
    const tmp: VacuousFlag[] = [];
    const st = evaluateCriterion(id, absErr, tol, '<=', 1.0, 0.0, 0.0, false, tmp);
    anchors.push({
      id,
      kind: 'anchor',
      anchor_value: anchorVal,
      estimate: est,
      abs_error: absErr,
      tolerance: tol,
      method,
      status: st,
    });
  };

  const cl = bundle.classify;
  const bf = bundle.bruteforce;
  const lb = bundle.layerB;
  const lc = bundle.layerC;

  // A1..A4: measured during Layer A streaming pass across all rows / every 50th row.
  addAnchor('A1', 0.0, cl.maxA1, 1e-12, 'exact');
  addAnchor('A2', 0.0, cl.maxA2, 1e-11, 'exact');
  addAnchor('A3', 0.0, cl.maxA3, 1e-10, 'analytic');
  addAnchor('A4', 0.0, cl.maxA4, 1e-12, 'independent_method');

  // A5: Numerical free boundary vs closed form at finest dy = 0.0025 (in grid cell units b* dy).
  addAnchor('A5', 0.0, lb.maxA5GridErr, 2.0, 'independent_method');

  // A6: Monte Carlo threshold policy vs closed-form V(psi0) across 24 z-tests (12 rows x 2 starts).
  addAnchor('A6', 0.0, lc.maxA6AbsZ, zCrit, 'independent_method');

  // A7: PRNG fixed vectors + 4 z-tests (uniform & normal mean/var) + --jitless vs JIT check.
  const vecOk = verifyFixedPrngVectors();
  const [s7Hi, s7Lo] = deriveStreamSeed(seed, 0xa700, 1);
  const r7 = new Xoshiro256PP(s7Hi, s7Lo);
  const nA7 = 200_000;
  let su = 0.0, su2 = 0.0, sn = 0.0, sn2 = 0.0;
  for (let i = 0; i < nA7; i++) {
    const u = r7.nextUniformOpen();
    su += u; su2 += u * u;
    const z = r7.nextNormal();
    sn += z; sn2 += z * z;
  }
  const muU = su / nA7;
  const varU = (su2 - nA7 * muU * muU) / (nA7 - 1);
  const muN = sn / nA7;
  const varN = (sn2 - nA7 * muN * muN) / (nA7 - 1);
  const zUm = Math.abs(muU - 0.5) / Math.sqrt(1.0 / 12.0 / nA7);
  const zUv = Math.abs(varU - 1.0 / 12.0) / Math.sqrt(1.0 / 180.0 / nA7);
  const zNm = Math.abs(muN) / Math.sqrt(1.0 / nA7);
  const zNv = Math.abs(varN - 1.0) / Math.sqrt(2.0 / (nA7 - 1));
  let a7Est = Math.max(zUm, zUv, zNm, zNv);
  if (!vecOk || (audit.jitlessChecked && !audit.jitlessMatch)) a7Est = 999.0;
  addAnchor('A7', 0.0, a7Est, zCrit, 'exact');

  // A8: BigInt accumulation exactness (607.5e18 in full mode + 10,000 random >2^64 decimal string checks).
  const expectedCells = audit.fullMode ? FULL_CELLS_EXPECTED : BigInt(cl.rowsProcessed) * BigInt(SMALL_NY);
  const bigChk = verifyBigIntVsDecimalStrings(seed, 10_000);
  let a8Diff = bigChk.mismatches;
  if (cl.cellsClassified !== expectedCells) a8Diff++;
  if (!bigChk.floatLossDetected) a8Diff++;
  addAnchor('A8', 0.0, a8Diff, 0.0, 'exact');

  // A9: PLB_ORDER — 27 full blocks (block_id % 100 === 0) shuffled + different worker count, plus shuffled mini-grid.
  let a9Mis = 0;
  if (audit.fullMode) {
    const subBlocks: number[] = [];
    for (let b = 0; b < FULL_BLOCKS; b += 100) subBlocks.push(b);
    const shuf = subBlocks.slice();
    const [r9Hi, r9Lo] = deriveStreamSeed(seed, 0xa900, 1);
    const r9 = new Xoshiro256PP(r9Hi, r9Lo);
    for (let i = shuf.length - 1; i > 0; i--) {
      const j = r9.nextU32Max(i + 1);
      const tmp = shuf[i]; shuf[i] = shuf[j]; shuf[j] = tmp;
    }
    const specFull = buildGridSpec(true);
    const altW = workers >= 4 ? 2 : 1;
    const shufRes = await runClassifyStage(
      Int32Array.from(shuf),
      specFull.sIndices,
      specFull.lIndices,
      specFull.ny,
      specFull.invScale,
      0,
      specFull.anchorStride,
      altW,
      false,
      false,
    );
    for (let idx = 0; idx < subBlocks.length; idx++) {
      const bid = subBlocks[idx];
      const mainHi = cl.blockDigests[bid * 2];
      const mainLo = cl.blockDigests[bid * 2 + 1];
      const shHi = shufRes.blockDigests[idx * 2];
      const shLo = shufRes.blockDigests[idx * 2 + 1];
      if (mainHi !== shHi || mainLo !== shLo) a9Mis++;
    }
  }
  const miniSpec = buildGridSpec(false);
  const miniShuf = Int32Array.from(miniSpec.blockIds);
  const [r9mHi, r9mLo] = deriveStreamSeed(seed, 0xa901, 2);
  const r9m = new Xoshiro256PP(r9mHi, r9mLo);
  for (let i = miniShuf.length - 1; i > 0; i--) {
    const j = r9m.nextU32Max(i + 1);
    const tmp = miniShuf[i]; miniShuf[i] = miniShuf[j]; miniShuf[j] = tmp;
  }
  const miniRef = await runMiniChecksum(seed, 2);
  const miniOrd = await runMiniChecksum(seed, 3, miniShuf);
  if (miniRef !== miniOrd) a9Mis++;
  addAnchor('A9', 0.0, a9Mis, 0.0, 'exact');

  // A10: First-order optimality |d V_b(1)/db| at b = b* via complex-step h = 1e-30.
  addAnchor('A10', 0.0, cl.maxA10, 1e-10, 'analytic');

  const anchorsElapsedSec = (performance.now() - tAnch0) / 1000.0;

  // ---------------- Hypotheses H1..H10 (no se/t_stat/cohen_d per QNT-19) ----------------
  const addHyp = (
    id: string,
    claim: string,
    stat: string,
    measured: number,
    threshold: number,
    op: '>=' | '<=' | '==',
  ): void => {
    const tmp: VacuousFlag[] = [];
    const st = evaluateCriterion(id, measured, threshold, op, 1.0, 0.0, 0.0, false, tmp);
    hypotheses.push({ id, claim, statistic: stat, measured, threshold, status: st });
  };

  const h3Prop = cl.h3Total > 0 ? cl.h3Pass / cl.h3Total : 0.0;
  const h4Prop = cl.h4Total > 0 ? cl.h4Pass / cl.h4Total : 0.0;
  const h5Prop = lb.h5Slopes.length > 0 ? lb.h5PassCount / lb.h5Slopes.length : 0.0;
  const h6Prop = lb.b64Gaps.length > 0 ? lb.h6PassCount / lb.b64Gaps.length : 0.0;
  const h7Prop = bf.h7WindowsWithBStar > 0 ? bf.h7PassWindows / bf.h7WindowsWithBStar : 0.0;
  const h7CountProp = bf.h7WindowsWithBStar > 0 ? bf.h7FuzzyCountPassWindows / bf.h7WindowsWithBStar : 0.0;
  const h10Prop = lc.h10Slopes.length > 0 ? lc.h10PassCount / lc.h10Slopes.length : 0.0;

  addHyp('H1', 'Exact closed-form classifier matches independent h-prime brute force across 2,430 windows (243B cells)', 'mismatched_windows', bf.h1MismatchedWindows, 0.0, '==');
  addHyp('H2', 'Dominance V_ext(psi_i) >= psi_i - 4*ulp(psi_i) across all brute-force cells', 'violations', bf.h2DomViolations, 0.0, '==');
  addHyp('H3', 'Impatience lowers free boundary: b* strictly decreasing in lambda across 405,000 (r,delta,sigma) series', 'proportion', h3Prop, 1.0, '==');
  addHyp('H4', 'Option value of waiting increases with volatility: b* increasing in sigma across 810,000 (r,delta,lambda) series', 'proportion', h4Prop, 0.99, '>=');
  addHyp('H5', 'Numerical LCP free-boundary convergence slope ln|b_num - b*| vs ln(dy) in [0.8, 2.2] on >= 10/12 S12 rows', 'proportion', h5Prop, 10.0 / 12.0, '>=');
  addHyp('H6', 'Finite-maturity free boundary b_T non-decreasing over 9 maturities and <= b* + 2*b*dy on >= 10/12 S12 rows', 'proportion', h6Prop, 10.0 / 12.0, '>=');
  addHyp('H7', 'Smooth-fit fuzzy width: fuzzy_misclass / fuzzy_pred in [1/3, 3] on >= 90% of brute-force windows containing b*', 'proportion', h7Prop, 0.90, '>=');
  addHyp('H8', 'Global optimality: V_b(1) <= V_{b*}(1)*(1 + 1e-13) across 31 thresholds and all 121.5M rows', 'violations', cl.h8Viol, 0.0, '==');
  addHyp('H9', 'PLB_REPARAM: identical (mu_bp, beta_bp, sigma_bp) triples produce bit-identical canonical records', 'mismatched_classes', cl.h9MismatchedClasses, 0.0, '==');
  addHyp('H10', 'Monte Carlo threshold-policy convergence slope ln(sd_n) vs ln(n) in [-0.70, -0.30] on >= 10/12 S12 rows', 'proportion', h10Prop, 10.0 / 12.0, '>=');

  const anchMap = new Map<string, AnchorResult>();
  for (const a of anchors) anchMap.set(a.id, a);
  const hypMap = new Map<string, HypothesisResult>();
  for (const h of hypotheses) hypMap.set(h.id, h);

  const anchOk = (id: string): boolean => anchMap.get(id)?.status === 'tercapai';
  const hypOk = (id: string): boolean => hypMap.get(id)?.status === 'tercapai';

  // Unique section (QNT-06) + explicit failure conditions (a)-(d).
  const failA = !hypOk('H1') || !anchOk('A1') || !anchOk('A2') || !anchOk('A3') || !anchOk('A4') || !anchOk('A10');
  const failB = !anchOk('A5') || !hypOk('H5');
  const failC = !hypOk('H8') || !hypOk('H2') || !hypOk('H9');
  const failD = !anchOk('A6') || !hypOk('H10');
  const mainFailed = failA || failB || failC || failD;

  // Accurate floating-point fractions from BigInt using scaled division (1e12 precision).
  const fracStop = cl.cellsClassified > 0n ? Number((cl.totalStop * 1_000_000_000_000n) / cl.cellsClassified) / 1e12 : 0.0;
  const fracCont = cl.cellsClassified > 0n ? Number((cl.totalCont * 1_000_000_000_000n) / cl.cellsClassified) / 1e12 : 0.0;

  const unique: Record<string, unknown> = {
    cells_classified: cl.cellsClassified,
    cells_classified_str: cl.cellsClassified.toString(10),
    cells_evaluated_bruteforce: bf.cellsEvaluated,
    cells_evaluated_bruteforce_str: bf.cellsEvaluated.toString(10),
    rows_layer_a: cl.rowsProcessed,
    rows_bruteforce: bf.rows.length,
    total_stop_cells: cl.totalStop,
    total_stop_cells_str: cl.totalStop.toString(10),
    total_cont_cells: cl.totalCont,
    total_cont_cells_str: cl.totalCont.toString(10),
    frac_stop_cells: fracStop,
    frac_cont_cells: fracCont,
    boundary_outside_grid_rows: cl.outsideRows,
    n_boundary_fixed_total: cl.nBoundaryFixedTotal,
    h1_mismatched_windows: bf.h1MismatchedWindows,
    h2_dom_violations: bf.h2DomViolations,
    h7_windows_with_bstar: bf.h7WindowsWithBStar,
    h7_misclass_pass_windows: bf.h7PassWindows,
    h7_fuzzy_count_pass_windows: bf.h7FuzzyCountPassWindows,
    h7_fuzzy_count_pass_prop: h7CountProp,
    total_fuzzy_count: bf.totalFuzzyCount,
    total_fuzzy_count_str: bf.totalFuzzyCount.toString(10),
    total_fuzzy_misclass: bf.totalFuzzyMisclass,
    total_fuzzy_misclass_str: bf.totalFuzzyMisclass.toString(10),
    total_fuzzy_misclass_left: bf.totalFuzzyMisclassLeft,
    total_fuzzy_misclass_left_str: bf.totalFuzzyMisclassLeft.toString(10),
    h9_equiv_classes_checked: cl.h9EquivClassesChecked,
    h9_mismatched_classes: cl.h9MismatchedClasses,
    lcp_max_a5_grid_err: lb.maxA5GridErr,
    lcp_h5_pass_count: lb.h5PassCount,
    lcp_h5_slopes: lb.h5Slopes,
    lcp_h6_pass_count: lb.h6PassCount,
    b_star_minus_b64: lb.b64Gaps,
    mc_max_a6_abs_z: lc.maxA6AbsZ,
    mc_h10_pass_count: lc.h10PassCount,
    mc_h10_slopes: lc.h10Slopes,
    mc_min_se: lc.minMcSe,
    mc_total_trunc_count: lc.totalTruncCount,
    mc_max_trunc_bias_bound: lc.maxTruncBiasBound,
    fail_cond_a_classifier_or_identities: failA,
    fail_cond_b_lcp_or_order: failB,
    fail_cond_c_opt_dom_reparam: failC,
    fail_cond_d_mc_or_conv: failD,
    main_claim_failed: mainFailed,
  };

  // ---------------- Criteria K01..K14 ----------------
  const addK = (
    id: string,
    val: number,
    thr: number,
    op: '>=' | '<=' | '==',
    measuredStr: string,
    thresholdStr: string,
    se = 1.0,
    checkVac = false,
  ): void => {
    const st = evaluateCriterion(id, val, thr, op, se, 0.0, 0.0, checkVac, vacuousFlags);
    criteria.push({ id, status: st, measured: measuredStr, threshold: thresholdStr });
  };

  const totalNf = cl.nonFiniteCount + bf.nonFiniteCount + lb.nonFiniteCount + lc.nonFiniteCount;
  const totalBadPhys = cl.badPhysCount + lc.negPayoffsTotal;

  // K01: Structure, exact volume, archives, zero NaN/Inf/physical violations.
  const k01Ok =
    (audit.fullMode
      ? cl.cellsClassified === FULL_CELLS_EXPECTED &&
        cl.rowsProcessed === FULL_ROWS &&
        bf.cellsEvaluated === 243_000_000_000n &&
        bf.rows.length === 2430
      : cl.cellsClassified === BigInt(cl.rowsProcessed) * BigInt(SMALL_NY) &&
        bf.cellsEvaluated === cl.cellsClassified) &&
    lb.perpetualRows.length === 48 &&
    lb.finiteRows.length === 108 &&
    lc.convRuns.length === 576 &&
    lc.anchorRuns.length === 24 &&
    audit.archivesOk &&
    audit.maxArchiveBytes <= MAX_ARCHIVE_BYTES &&
    totalNf === 0 &&
    totalBadPhys === 0
      ? 1.0
      : 0.0;
  addK(
    'K01',
    k01Ok,
    1.0,
    '==',
    `classified=${cl.cellsClassified.toString(10)}(rows=${cl.rowsProcessed}),bf=${bf.cellsEvaluated.toString(10)}(win=${bf.rows.length}),B=12x(4+9),C=${lc.convRuns.length}+${lc.anchorRuns.length},nf=${totalNf},bp=${totalBadPhys},max_gz=${audit.maxArchiveBytes}B`,
    `classified=${FULL_CELLS_EXPECTED.toString(10)}(rows=121500000),bf=243000000000(win=2430),B=12x(4+9),C=576+24,nf=0,bp=0,gz<=8MiB`,
  );

  // K02..K06: Paired anchors (QNT-13 anchor metadata on worst normalized pair member).
  const addKAnchors = (id: string, id1: string, id2: string, checkVac = false, seVal = 1.0): void => {
    const r1 = anchMap.get(id1)!;
    const r2 = anchMap.get(id2)!;
    let rep = r1;
    if (r2.status !== 'tercapai' && r1.status === 'tercapai') {
      rep = r2;
    } else if (r1.status === r2.status) {
      const n1 = r1.tolerance > 0.0 ? r1.abs_error / r1.tolerance : r1.abs_error;
      const n2 = r2.tolerance > 0.0 ? r2.abs_error / r2.tolerance : r2.abs_error;
      if (n2 > n1) rep = r2;
    }
    const st = evaluateCriterion(id, rep.abs_error, rep.tolerance, '<=', seVal, 0.0, 0.0, checkVac, vacuousFlags);
    criteria.push({
      id,
      status: st,
      measured: `${id1}=${r1.abs_error.toExponential(3)},${id2}=${r2.abs_error.toExponential(3)}`,
      threshold: `${id1}<=${r1.tolerance.toExponential(2)},${id2}<=${r2.tolerance.toExponential(2)}`,
      kind: 'anchor',
      anchor_value: rep.anchor_value,
      estimate: rep.estimate,
      abs_error: rep.abs_error,
      tolerance: rep.tolerance,
      method: rep.method,
    });
  };
  addKAnchors('K02', 'A1', 'A2');
  addKAnchors('K03', 'A3', 'A4');
  addKAnchors('K04', 'A5', 'A6', true, lc.minMcSe);
  addKAnchors('K05', 'A7', 'A8');
  addKAnchors('K06', 'A9', 'A10');

  // K07: H1, H2, H3, H4.
  const k07Ok = hypOk('H1') && hypOk('H2') && hypOk('H3') && hypOk('H4') ? 1.0 : 0.0;
  addK(
    'K07',
    k07Ok,
    1.0,
    '==',
    `H1=${bf.h1MismatchedWindows},H2=${bf.h2DomViolations},H3=${h3Prop.toFixed(6)}(${cl.h3Pass}/${cl.h3Total}),H4=${h4Prop.toFixed(6)}(${cl.h4Pass}/${cl.h4Total})`,
    'H1=0,H2=0,H3=1.0,H4>=0.99',
  );

  // K08: H5, H6.
  const k08Ok = hypOk('H5') && hypOk('H6') ? 1.0 : 0.0;
  addK(
    'K08',
    k08Ok,
    1.0,
    '==',
    `H5=${h5Prop.toFixed(4)}(${lb.h5PassCount}/${lb.h5Slopes.length}),H6=${h6Prop.toFixed(4)}(${lb.h6PassCount}/${lb.b64Gaps.length})`,
    'H5>=0.8333(>=10/12),H6>=0.8333(>=10/12)',
  );

  // K09: H7, H8.
  const k09Ok = hypOk('H7') && hypOk('H8') ? 1.0 : 0.0;
  addK(
    'K09',
    k09Ok,
    1.0,
    '==',
    `H7=${h7Prop.toFixed(4)}(${bf.h7PassWindows}/${bf.h7WindowsWithBStar};cnt_ratio_pass=${bf.h7FuzzyCountPassWindows}/${bf.h7WindowsWithBStar}),H8=${cl.h8Viol}`,
    'H7>=0.90,H8=0',
  );

  // K10: H9 PLB_REPARAM.
  addK(
    'K10',
    cl.h9MismatchedClasses,
    0.0,
    '==',
    `H9_mis=${cl.h9MismatchedClasses}(equiv_classes=${cl.h9EquivClassesChecked})`,
    'H9_mis=0',
  );

  // K11: H10 MC convergence (+ SE floor vacuous check).
  addK(
    'K11',
    h10Prop,
    10.0 / 12.0,
    '>=',
    `H10=${h10Prop.toFixed(4)}(${lc.h10PassCount}/${lc.h10Slopes.length}),min_se=${lc.minMcSe.toExponential(3)}`,
    'H10>=0.8333(>=10/12),min_se>=1e-12',
    lc.minMcSe,
    true,
  );

  // K12: Unique section + failure conditions (a)-(d).
  addK(
    'K12',
    mainFailed ? 1.0 : 0.0,
    0.0,
    '==',
    `fail_a=${failA},fail_b=${failB},fail_c=${failC},fail_d=${failD},outside=${cl.outsideRows},bnd_fix=${cl.nBoundaryFixedTotal},fuzzy_cnt=${bf.totalFuzzyCount.toString(10)},fuzzy_mis=${bf.totalFuzzyMisclass.toString(10)},trunc=${lc.totalTruncCount}`,
    'main_claim_failed=false',
  );

  // K13: Vacuous / hampa detector + SE floor.
  const k13Ok = audit.vacuousProbesPassed === 3 && lc.minMcSe >= SE_FLOOR && vacuousFlags.length === 0 ? 1.0 : 0.0;
  addK(
    'K13',
    k13Ok,
    1.0,
    '==',
    `probes=${audit.vacuousProbesPassed}/3,min_se=${lc.minMcSe.toExponential(4)},flags=${vacuousFlags.length}`,
    'probes=3/3,min_se>=1e-12,flags=0',
  );

  // K14: Determinism, worker parity 1/2/4/8, --jitless vs JIT, spec lock, files <= 60, 1 test, loop_allocs=0, budget.
  const sha12 = audit.specSha256.slice(0, 12);
  const k14Elapsed = audit.elapsedBeforeAnchorsSec + anchorsElapsedSec;
  const coreOk =
    audit.parityMatch &&
    audit.specSha256.length === 64 &&
    audit.trackedFilesCount <= MAX_TRACKED_FILES &&
    audit.testsCount === 1 &&
    audit.gcExposed &&
    audit.loopAllocs === 0 &&
    totalNf === 0 &&
    totalBadPhys === 0 &&
    (!audit.compareProvided || audit.compareMatch) &&
    (!audit.jitlessChecked || audit.jitlessMatch);
  const fullInRunVerified =
    audit.compareProvided && audit.compareMatch && audit.jitlessChecked && audit.jitlessMatch;
  const budgetOk = k14Elapsed <= RUNTIME_LIMIT_SEC && audit.peakRssMb <= PEAK_RSS_LIMIT_MB;

  let k14Status: string;
  if (coreOk && fullInRunVerified && budgetOk) {
    k14Status = evaluateCriterion('K14', 1.0, 1.0, '==', lc.minMcSe, 0.0, 0.0, false, vacuousFlags);
  } else if (coreOk) {
    k14Status = 'sebagian';
  } else {
    k14Status = evaluateCriterion('K14', 0.0, 1.0, '==', lc.minMcSe, 0.0, 0.0, false, vacuousFlags);
  }
  const k14Measured =
    `parity_1248=${audit.parityMatch}(${audit.parityHash})` +
    `,run1_vs_run2=${audit.compareProvided ? (audit.compareMatch ? 'match' : 'mismatch') : 'not_provided'}` +
    `,jitless_vs_jit=${audit.jitlessChecked ? (audit.jitlessMatch ? `match(${audit.jitlessHash})` : 'mismatch') : 'selftest_only'}` +
    `,spec=${sha12},files=${audit.trackedFilesCount},tests=${audit.testsCount}` +
    `,loop_allocs=${audit.loopAllocs}(gc_proxy,heap_delta=${audit.heapDeltaBytes}B)` +
    `,elapsed=${k14Elapsed.toFixed(2)}s,rss=${audit.peakRssMb.toFixed(2)}MB`;
  criteria.push({
    id: 'K14',
    status: k14Status,
    measured: k14Measured,
    threshold: 'parity=true,run1==run2,jitless==jit,spec_locked,files<=60,tests=1,loop_allocs=0,elapsed<=5400s,rss<=2048MB',
  });

  // Unused import guard for FULL_NY
  if (FULL_NY <= 0) throw new Error('invalid FULL_NY');

  return {
    anchors,
    hypotheses,
    criteria,
    vacuousFlags,
    unique,
    anchorsElapsedSec,
  };
}
