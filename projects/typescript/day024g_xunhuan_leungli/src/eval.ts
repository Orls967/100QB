// Single-entry criterion evaluator (QNT-11, QNT-13, QNT-14, QNT-18, QNT-19) with real hampa detector.
import { invNormCdf } from './special.js';
import { verifyFixedPrngVectors, Xoshiro256PP, deriveStreamSeed } from './rng.js';
import { FULL_BF_CELLS_EXPECTED, FULL_CELLS_EXPECTED, FULL_ROWS_EXPECTED, verifyBigIntVsDecimalStrings } from './bigcount.js';
import { FullRunBundle } from './grid.js';
import { FULL_CLASSES } from './threshold.js';

export type CriterionStatus = 'tercapai' | 'sebagian' | 'belum tercapai' | 'hampa' | 'belum diketahui';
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
  status: CriterionStatus;
}

export interface HypothesisResult {
  id: string;
  claim: string;
  statistic: string;
  measured: number;
  threshold: number;
  status: CriterionStatus;
}

export interface CriterionResult {
  id: string;
  status: CriterionStatus;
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
  specSha256: string;
  compareWithProvided: boolean;
  run1Checksum: string;
  runsMatch: boolean;
  parity1248Match: boolean;
  parityHash1248: string;
  jitlessChecked: boolean;
  jitlessMatch: boolean;
  jitlessHash: string;
  projectFilesCount: number;
  testsCount: number;
  loopAllocsGc: number;
  heapDeltaBytes: number;
  elapsedSec: number;
  peakRssMb: number;
  maxArchiveBytes: number;
  allArchivesPresent: boolean;
}

export interface EvalBundle {
  anchors: AnchorResult[];
  hypotheses: HypothesisResult[];
  criteria: CriterionResult[];
  vacuousFlags: VacuousFlag[];
  criteriaSummary: {
    total: number;
    tercapai: number;
    sebagian: number;
    belum_tercapai: number;
    hampa: number;
    belum_diketahui: number;
  };
  a7MaxZ: number;
  a7PrngVectorsOk: boolean;
  a8DecimalMismatches: number;
  failCondA: boolean;
  failCondB: boolean;
  failCondC: boolean;
  failCondD: boolean;
  mainClaimFailed: boolean;
  vacuousProbesPassed: number;
}

const SE_FLOOR = 1e-12;
const T_STAT_CAP = 1e3;
const COHEN_D_CAP = 50.0;

// Bonferroni critical z for m_A = 28 stochastic anchor tests (A6: 24, A7: 4), alpha = 0.01 two-sided
export function zCritA(): number {
  return invNormCdf(1.0 - 0.01 / (2.0 * 28.0));
}

export function evaluateCriterion(
  id: string,
  passed: boolean,
  partial: boolean,
  measured: string,
  threshold: string,
  vacuousFlags: VacuousFlag[],
  vacCheck?: { se?: number; tStat?: number; cohenD?: number },
  anchorMeta?: { anchorValue: number; estimate: number; tolerance: number; method: AnchorMethod }
): CriterionResult {
  let vacTrigger: string | null = null;
  if (vacCheck) {
    if (vacCheck.se !== undefined && (!Number.isFinite(vacCheck.se) || vacCheck.se < SE_FLOOR)) {
      vacTrigger = `se=${vacCheck.se} < se_floor(${SE_FLOOR})`;
    } else if (vacCheck.tStat !== undefined && (!Number.isFinite(vacCheck.tStat) || Math.abs(vacCheck.tStat) > T_STAT_CAP)) {
      vacTrigger = `|t_stat|=${Math.abs(vacCheck.tStat)} > ${T_STAT_CAP}`;
    } else if (vacCheck.cohenD !== undefined && (!Number.isFinite(vacCheck.cohenD) || Math.abs(vacCheck.cohenD) > COHEN_D_CAP)) {
      vacTrigger = `|cohen_d|=${Math.abs(vacCheck.cohenD)} > ${COHEN_D_CAP}`;
    }
  }

  let status: CriterionStatus;
  if (vacTrigger !== null) {
    status = 'hampa';
    vacuousFlags.push({ criterion: id, trigger: vacTrigger });
  } else if (anchorMeta) {
    const absErr = Math.abs(anchorMeta.estimate - anchorMeta.anchorValue);
    status = Number.isFinite(absErr) && absErr <= anchorMeta.tolerance && passed ? 'tercapai' : partial ? 'sebagian' : 'belum tercapai';
  } else {
    status = passed ? 'tercapai' : partial ? 'sebagian' : 'belum tercapai';
  }

  const res: CriterionResult = { id, status, measured, threshold };
  if (anchorMeta) {
    res.kind = 'anchor';
    res.anchor_value = anchorMeta.anchorValue;
    res.estimate = anchorMeta.estimate;
    res.abs_error = Math.abs(anchorMeta.estimate - anchorMeta.anchorValue);
    res.tolerance = anchorMeta.tolerance;
    res.method = anchorMeta.method;
  }
  return res;
}

export function runVacuousDetectorProbes(): number {
  let passed = 0;
  // Probe 1: se = 0 -> hampa
  const f1: VacuousFlag[] = [];
  const r1 = evaluateCriterion('PROBE_SE', true, false, 'se=0', 'se>=1e-12', f1, { se: 0.0 });
  if (r1.status === 'hampa' && f1.length === 1) passed++;
  // Probe 2: |t_stat| > 1e3 -> hampa
  const f2: VacuousFlag[] = [];
  const r2 = evaluateCriterion('PROBE_T', true, false, 't=5000', '|t|<=1000', f2, { tStat: 5000.0 });
  if (r2.status === 'hampa' && f2.length === 1) passed++;
  // Probe 3: |cohen_d| > 50 -> hampa
  const f3: VacuousFlag[] = [];
  const r3 = evaluateCriterion('PROBE_D', true, false, 'd=99', '|d|<=50', f3, { cohenD: 99.0 });
  if (r3.status === 'hampa' && f3.length === 1) passed++;
  return passed;
}

export function runA7PrngMoments(seed: number, nSamples = 200000): { vectorsOk: boolean; maxZ: number } {
  const vectorsOk = verifyFixedPrngVectors();
  const [sh, sl] = deriveStreamSeed(seed, 0xa700, nSamples, 0);
  const rng = new Xoshiro256PP(sh, sl);

  let sumU = 0.0; let sumU2 = 0.0;
  let sumN = 0.0; let sumN2 = 0.0;
  for (let i = 0; i < nSamples; i++) {
    const u = rng.nextUniform53();
    sumU += u;
    sumU2 += (u - 0.5) * (u - 0.5);
    const z = rng.nextNormal();
    sumN += z;
    sumN2 += z * z;
  }
  const meanU = sumU / nSamples;
  const varU = sumU2 / nSamples;
  const meanN = sumN / nSamples;
  const varN = sumN2 / nSamples;

  const zMeanU = Math.abs(meanU - 0.5) / Math.sqrt(1.0 / (12.0 * nSamples));
  // Var((U - 0.5)^2) = 1/180
  const zVarU = Math.abs(varU - 1.0 / 12.0) / Math.sqrt(1.0 / (180.0 * nSamples));
  const zMeanN = Math.abs(meanN) / Math.sqrt(1.0 / nSamples);
  const zVarN = Math.abs(varN - 1.0) / Math.sqrt(2.0 / nSamples);
  return { vectorsOk, maxZ: Math.max(zMeanU, zVarU, zMeanN, zVarN) };
}

export function buildEvaluation(bundle: FullRunBundle, audit: RunAudit, seed: number): EvalBundle {
  const zCrit = zCritA();
  const fullMode = bundle.spec.fullMode;
  const vacuousFlags: VacuousFlag[] = [];

  const a7Stats = runA7PrngMoments(seed, fullMode ? 500000 : 50000);
  const a8Stats = verifyBigIntVsDecimalStrings(seed, fullMode ? 10000 : 1000);
  const expectedCells = fullMode
    ? FULL_CELLS_EXPECTED
    : BigInt(bundle.classifyStage.rowsProcessed) * BigInt(bundle.spec.nX);
  const a8CellsMismatch = bundle.classifyStage.cellsClassified === expectedCells ? 0 : 1;
  const a8TotalErr = a8Stats.mismatches + a8CellsMismatch + bundle.classifyStage.badPhysCount;

  const makeAnchor = (
    id: string,
    estimate: number,
    tolerance: number,
    method: AnchorMethod,
    extraOk = true
  ): AnchorResult => {
    const absErr = Math.abs(estimate - 0.0);
    const ok = Number.isFinite(absErr) && absErr <= tolerance && extraOk;
    return {
      id,
      kind: 'anchor',
      anchor_value: 0,
      estimate,
      abs_error: absErr,
      tolerance,
      method,
      status: ok ? 'tercapai' : 'belum tercapai',
    };
  };

  const a7ExtraOk = a7Stats.vectorsOk && (!audit.jitlessChecked || audit.jitlessMatch);
  const anchors: AnchorResult[] = [
    makeAnchor('A1', bundle.classStage.a1MaxOdeResid, 1e-10, 'analytic'),
    makeAnchor('A2', bundle.classStage.a2MaxThreshErr, 1e-12, 'exact'),
    makeAnchor('A3', bundle.classStage.a3MaxRk45RelErr, 1e-9, 'independent_method'),
    makeAnchor('A4', bundle.classStage.a4MaxGoldenDiff, 1e-7, 'independent_method'),
    makeAnchor('A5', bundle.layerB.maxA5GridErr, 2.0, 'independent_method'),
    makeAnchor('A6', bundle.mcStage.maxA6AbsZ, zCrit, 'independent_method'),
    makeAnchor('A7', a7Stats.maxZ, zCrit, 'exact', a7ExtraOk),
    makeAnchor('A8', a8TotalErr, 0, 'exact', a8Stats.numberPrecisionLossDemonstrated),
    makeAnchor('A9', bundle.a9Mismatches, 0, 'exact'),
    makeAnchor('A10', bundle.a10MaxRelErr, 1e-11, 'independent_method'),
  ];

  // Hypotheses H1..H10
  const nS12 = bundle.s12ClassIds.length;
  const s12MinPass = nS12 === 12 ? 10 / 12 : Math.ceil(nS12 * (10 / 12)) / Math.max(1, nS12);
  const h4Prop = bundle.classStage.h4PassSeries / Math.max(1, bundle.classStage.h4TotalSeries);
  const h5Prop = bundle.layerB.h5PassCount / Math.max(1, nS12);
  const h7Prop =
    bundle.bruteforceStage.h7WindowsWithBStar > 0
      ? bundle.bruteforceStage.h7MisclassPassWindows / bundle.bruteforceStage.h7WindowsWithBStar
      : 0.0;
  const h8Prop = bundle.classifyStage.h8BlocksPass / Math.max(1, bundle.classifyStage.h8BlocksChecked);
  const h10Prop = bundle.mcStage.h10PassCount / Math.max(1, nS12);

  const hypotheses: HypothesisResult[] = [
    {
      id: 'H1',
      claim: 'Exact closed-form class-mapped classifier matches independent Taylor h-prime brute force within <= 2 cells & <= 2*dx across 2,430 windows (243B cells)',
      statistic: 'failed_windows',
      measured: bundle.bruteforceStage.h1FailedWindows,
      threshold: 0,
      status: bundle.bruteforceStage.h1FailedWindows === 0 ? 'tercapai' : 'belum tercapai',
    },
    {
      id: 'H2',
      claim: 'Dominance V_ext(x_i) >= (x_i - c) - 4*ulp on all brute-force hold cells',
      statistic: 'violations',
      measured: bundle.bruteforceStage.h2DomViolations,
      threshold: 0,
      status: bundle.bruteforceStage.h2DomViolations === 0 ? 'tercapai' : 'belum tercapai',
    },
    {
      id: 'H3',
      claim: 'Higher transaction cost raises liquidation threshold: z* strictly increasing in cHat across 150 kappa series',
      statistic: 'violations',
      measured: bundle.classStage.h3Violations,
      threshold: 0,
      status: bundle.classStage.h3Violations === 0 ? 'tercapai' : 'belum tercapai',
    },
    {
      id: 'H4',
      claim: 'Higher relative discount lowers liquidation threshold: z* decreasing in kappa across 150 cHat series',
      statistic: 'proportion',
      measured: h4Prop,
      threshold: 0.99,
      status: h4Prop >= 0.99 ? 'tercapai' : 'belum tercapai',
    },
    {
      id: 'H5',
      claim: 'Numerical LCP threshold convergence slope ln|z_num - z*| vs ln(dz) in [0.8, 2.2] on >= 10/12 S12 classes',
      statistic: 'proportion',
      measured: h5Prop,
      threshold: s12MinPass,
      status: h5Prop >= s12MinPass - 1e-12 ? 'tercapai' : 'belum tercapai',
    },
    {
      id: 'H6',
      claim: 'Global optimality (Q45): (b - c)/F(b) maximized at b* over 61 thresholds z* + 0.05j across all 22,500 classes (rel tol 1e-13)',
      statistic: 'violations',
      measured: bundle.classStage.h6Violations,
      threshold: 0,
      status: bundle.classStage.h6Violations === 0 ? 'tercapai' : 'belum tercapai',
    },
    {
      id: 'H7',
      claim: 'Smooth-fit fuzzy width: fuzzy_misclass / fuzzy_pred in [1/3, 3] on >= 90% of brute-force windows containing b*',
      statistic: 'proportion',
      measured: h7Prop,
      threshold: 0.9,
      status: h7Prop >= 0.9 ? 'tercapai' : 'belum tercapai',
    },
    {
      id: 'H8',
      claim: 'Placement consistency: n_sell monotone in s with direction sign(z*) across 33,750,000 (class, theta) series',
      statistic: 'proportion',
      measured: h8Prop,
      threshold: 0.999,
      status: h8Prop >= 0.999 ? 'tercapai' : 'belum tercapai',
    },
    {
      id: 'H9',
      claim: 'PLB_TIMESCALE: power-of-two rescaling (mu=2, sigma^2=4/s^2, r=2*kappa) gives bit-identical kappa, s, b*, n_sell across 30.375M rows',
      statistic: 'mismatches',
      measured: bundle.classifyStage.h9Mismatch,
      threshold: 0,
      status: bundle.classifyStage.h9Mismatch === 0 ? 'tercapai' : 'belum tercapai',
    },
    {
      id: 'H10',
      claim: 'Monte Carlo threshold-policy convergence slope ln(sd_n) vs ln(n) in [-0.70, -0.30] on >= 10/12 S12 classes',
      statistic: 'proportion',
      measured: h10Prop,
      threshold: s12MinPass,
      status: h10Prop >= s12MinPass - 1e-12 ? 'tercapai' : 'belum tercapai',
    },
  ];

  // QNT-06 Main claim failure conditions (a)-(d)
  const failCondA =
    hypotheses[0].status !== 'tercapai' ||
    anchors[0].status !== 'tercapai' ||
    anchors[1].status !== 'tercapai' ||
    anchors[2].status !== 'tercapai' ||
    anchors[3].status !== 'tercapai' ||
    anchors[9].status !== 'tercapai';
  const failCondB =
    hypotheses[5].status !== 'tercapai' ||
    anchors[4].status !== 'tercapai' ||
    hypotheses[4].status !== 'tercapai';
  const failCondC = hypotheses[1].status !== 'tercapai' || hypotheses[8].status !== 'tercapai';
  const failCondD = anchors[5].status !== 'tercapai' || hypotheses[9].status !== 'tercapai';
  const mainClaimFailed = failCondA || failCondB || failCondC || failCondD;

  const vacuousProbesPassed = runVacuousDetectorProbes();

  // 14 Criteria K01..K14 mapped strictly via evaluateCriterion
  const criteria: CriterionResult[] = [];
  const maxGzLimit = 8 * 1024 * 1024;
  const k01Ok =
    bundle.classifyStage.cellsClassified === expectedCells &&
    (!fullMode ||
      (bundle.classifyStage.rowsProcessed === FULL_ROWS_EXPECTED &&
        bundle.classStage.classes.length === FULL_CLASSES &&
        bundle.bruteforceStage.cellsEvaluated === BigInt(FULL_BF_CELLS_EXPECTED) &&
        bundle.layerB.rows.length === 48 &&
        bundle.mcStage.results.length === 600)) &&
    bundle.classifyStage.nonFiniteCount === 0 &&
    bundle.classifyStage.badPhysCount === 0 &&
    audit.allArchivesPresent &&
    audit.maxArchiveBytes <= maxGzLimit;

  criteria.push(
    evaluateCriterion(
      'K01',
      k01Ok,
      false,
      `classified=${bundle.classifyStage.cellsClassified.toString()}(rows=${bundle.classifyStage.rowsProcessed},cls=${bundle.classStage.classes.length}),bf=${bundle.bruteforceStage.cellsEvaluated.toString()}(win=${bundle.bruteforceStage.rows.length}),B=${bundle.layerB.rows.length},C=${bundle.mcStage.results.length},nf=${bundle.classifyStage.nonFiniteCount},bp=${bundle.classifyStage.badPhysCount},max_gz=${audit.maxArchiveBytes}B`,
      `classified=${expectedCells.toString()},bf=${fullMode ? FULL_BF_CELLS_EXPECTED : bundle.bruteforceStage.cellsEvaluated.toString()},B=12x4,C=576+24,nf=0,bp=0,gz<=8MiB`,
      vacuousFlags
    )
  );

  // K02: A1, A2
  criteria.push(
    evaluateCriterion(
      'K02',
      anchors[0].status === 'tercapai' && anchors[1].status === 'tercapai',
      false,
      `A1=${anchors[0].estimate.toExponential(3)},A2=${anchors[1].estimate.toExponential(3)}`,
      `A1<=1.00e-10,A2<=1.00e-12`,
      vacuousFlags,
      undefined,
      { anchorValue: 0, estimate: anchors[0].estimate, tolerance: 1e-10, method: 'analytic' }
    )
  );

  // K03: A3, A4
  criteria.push(
    evaluateCriterion(
      'K03',
      anchors[2].status === 'tercapai' && anchors[3].status === 'tercapai',
      false,
      `A3=${anchors[2].estimate.toExponential(3)},A4=${anchors[3].estimate.toExponential(3)}`,
      `A3<=1.00e-9,A4<=1.00e-7`,
      vacuousFlags,
      undefined,
      { anchorValue: 0, estimate: anchors[2].estimate, tolerance: 1e-9, method: 'independent_method' }
    )
  );

  // K04: A5, A6 (with real MC se check)
  criteria.push(
    evaluateCriterion(
      'K04',
      anchors[4].status === 'tercapai' && anchors[5].status === 'tercapai',
      false,
      `A5=${anchors[4].estimate.toExponential(3)},A6=${anchors[5].estimate.toExponential(3)}`,
      `A5<=2.00e+0,A6<=${zCrit.toExponential(2)}`,
      vacuousFlags,
      { se: bundle.mcStage.minSe },
      { anchorValue: 0, estimate: anchors[5].estimate, tolerance: zCrit, method: 'independent_method' }
    )
  );

  // K05: A7, A8
  criteria.push(
    evaluateCriterion(
      'K05',
      anchors[6].status === 'tercapai' && anchors[7].status === 'tercapai',
      false,
      `A7=${anchors[6].estimate.toExponential(3)},A8=${anchors[7].estimate.toExponential(3)}`,
      `A7<=${zCrit.toExponential(2)},A8<=0.00e+0`,
      vacuousFlags,
      undefined,
      { anchorValue: 0, estimate: anchors[6].estimate, tolerance: zCrit, method: 'exact' }
    )
  );

  // K06: A9, A10
  criteria.push(
    evaluateCriterion(
      'K06',
      anchors[8].status === 'tercapai' && anchors[9].status === 'tercapai',
      false,
      `A9=${anchors[8].estimate.toExponential(3)},A10=${anchors[9].estimate.toExponential(3)}`,
      `A9<=0.00e+0,A10<=1.00e-11`,
      vacuousFlags,
      undefined,
      { anchorValue: 0, estimate: anchors[9].estimate, tolerance: 1e-11, method: 'independent_method' }
    )
  );

  // K07: H1, H2, H3, H4
  criteria.push(
    evaluateCriterion(
      'K07',
      hypotheses[0].status === 'tercapai' &&
        hypotheses[1].status === 'tercapai' &&
        hypotheses[2].status === 'tercapai' &&
        hypotheses[3].status === 'tercapai',
      false,
      `H1=${hypotheses[0].measured},H2=${hypotheses[1].measured},H3=${hypotheses[2].measured},H4=${h4Prop.toFixed(6)}(${bundle.classStage.h4PassSeries}/${bundle.classStage.h4TotalSeries})`,
      `H1=0,H2=0,H3=0,H4>=0.99`,
      vacuousFlags
    )
  );

  // K08: H5, H6
  criteria.push(
    evaluateCriterion(
      'K08',
      hypotheses[4].status === 'tercapai' && hypotheses[5].status === 'tercapai',
      false,
      `H5=${h5Prop.toFixed(4)}(${bundle.layerB.h5PassCount}/${nS12}),H6=${hypotheses[5].measured}`,
      `H5>=${s12MinPass.toFixed(4)}(>=10/12),H6=0`,
      vacuousFlags
    )
  );

  // K09: H7, H8
  criteria.push(
    evaluateCriterion(
      'K09',
      hypotheses[6].status === 'tercapai' && hypotheses[7].status === 'tercapai',
      false,
      `H7=${h7Prop.toFixed(4)}(${bundle.bruteforceStage.h7MisclassPassWindows}/${bundle.bruteforceStage.h7WindowsWithBStar};cnt_ratio_pass=${bundle.bruteforceStage.h7FuzzyCountPassWindows}/${bundle.bruteforceStage.h7WindowsWithBStar}),H8=${h8Prop.toFixed(6)}(${bundle.classifyStage.h8BlocksPass}/${bundle.classifyStage.h8BlocksChecked})`,
      `H7>=0.90,H8>=0.999`,
      vacuousFlags
    )
  );

  // K10: H9 (PLB_TIMESCALE)
  criteria.push(
    evaluateCriterion(
      'K10',
      hypotheses[8].status === 'tercapai',
      false,
      `H9_mis=${bundle.classifyStage.h9Mismatch}(checked=${bundle.classifyStage.h9Checked})`,
      `H9_mis=0`,
      vacuousFlags
    )
  );

  // K11: H10 (MC convergence)
  criteria.push(
    evaluateCriterion(
      'K11',
      hypotheses[9].status === 'tercapai',
      false,
      `H10=${h10Prop.toFixed(4)}(${bundle.mcStage.h10PassCount}/${nS12}),min_se=${bundle.mcStage.minSe.toExponential(3)}`,
      `H10>=${s12MinPass.toFixed(4)}(>=10/12),min_se>=1e-12`,
      vacuousFlags,
      { se: bundle.mcStage.minSe }
    )
  );

  // K12: Unique section & fail conditions
  criteria.push(
    evaluateCriterion(
      'K12',
      !mainClaimFailed,
      false,
      `fail_a=${failCondA},fail_b=${failCondB},fail_c=${failCondC},fail_d=${failCondD},outside=${bundle.classifyStage.outsideRows},bnd_fix=${bundle.classifyStage.boundaryFixedTotal},h1_diff=${bundle.bruteforceStage.totalDiffCells},fuzzy_cnt=${bundle.bruteforceStage.totalFuzzyCount.toString()},fuzzy_mis=${bundle.bruteforceStage.totalFuzzyMisclass.toString()},trunc=${bundle.mcStage.totalTruncCount}`,
      `main_claim_failed=false`,
      vacuousFlags
    )
  );

  // K13: Vacuous detector & SE floor
  criteria.push(
    evaluateCriterion(
      'K13',
      vacuousProbesPassed === 3 && bundle.mcStage.minSe >= SE_FLOOR && vacuousFlags.length === 0,
      false,
      `probes=${vacuousProbesPassed}/3,min_se=${bundle.mcStage.minSe.toExponential(4)},flags=${vacuousFlags.length}`,
      `probes=3/3,min_se>=1e-12,flags=0`,
      vacuousFlags
    )
  );

  // K14: Determinism, performance, and integrity
  const runtimeOk = audit.elapsedSec <= 5400.0 && audit.peakRssMb <= 2048.0;
  const detFullOk =
    audit.parity1248Match &&
    audit.compareWithProvided &&
    audit.runsMatch &&
    audit.jitlessChecked &&
    audit.jitlessMatch &&
    audit.specSha256.length === 64 &&
    audit.projectFilesCount <= 60 &&
    audit.testsCount === 1 &&
    audit.loopAllocsGc === 0;
  const k14Pass = detFullOk && runtimeOk;
  const k14Partial =
    !k14Pass &&
    audit.parity1248Match &&
    audit.specSha256.length === 64 &&
    audit.projectFilesCount <= 60 &&
    audit.testsCount === 1 &&
    audit.loopAllocsGc === 0 &&
    (!audit.compareWithProvided || !runtimeOk);

  criteria.push(
    evaluateCriterion(
      'K14',
      k14Pass,
      k14Partial,
      `parity_1248=${audit.parity1248Match}(${audit.parityHash1248}),run1_vs_run2=${audit.compareWithProvided ? (audit.runsMatch ? 'match' : 'mismatch') : 'not_provided'},jitless_vs_jit=${audit.jitlessChecked ? (audit.jitlessMatch ? `match(${audit.jitlessHash})` : 'mismatch') : 'skipped'},spec=${audit.specSha256.slice(0, 12)},files=${audit.projectFilesCount},tests=${audit.testsCount},loop_allocs=${audit.loopAllocsGc}(gc_proxy,heap_delta=${audit.heapDeltaBytes}B),elapsed=${audit.elapsedSec.toFixed(2)}s,rss=${audit.peakRssMb.toFixed(2)}MB`,
      `parity=true,run1==run2,jitless==jit,spec_locked,files<=60,tests=1,loop_allocs=0,elapsed<=5400s,rss<=2048MB`,
      vacuousFlags
    )
  );

  // Count criteria summary
  const summary = { total: criteria.length, tercapai: 0, sebagian: 0, belum_tercapai: 0, hampa: 0, belum_diketahui: 0 };
  for (const c of criteria) {
    if (c.status === 'tercapai') summary.tercapai++;
    else if (c.status === 'sebagian') summary.sebagian++;
    else if (c.status === 'belum tercapai') summary.belum_tercapai++;
    else if (c.status === 'hampa') summary.hampa++;
    else summary.belum_diketahui++;
  }

  return {
    anchors,
    hypotheses,
    criteria,
    vacuousFlags,
    criteriaSummary: summary,
    a7MaxZ: a7Stats.maxZ,
    a7PrngVectorsOk: a7Stats.vectorsOk,
    a8DecimalMismatches: a8Stats.mismatches,
    failCondA,
    failCondB,
    failCondC,
    failCondD,
    mainClaimFailed,
    vacuousProbesPassed,
  };
}
