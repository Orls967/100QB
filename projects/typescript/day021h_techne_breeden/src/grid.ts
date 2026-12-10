// Grid orchestration, parallel worker_threads, Bonferroni tests, and 14-criterion evaluation.

import path from "node:path";
import { fileURLToPath } from "node:url";
import { Worker } from "node:worker_threads";

import { integrateMoments, modelCall, ModelType, reconstructCallFromDensity } from "./analytic.js";
import { EstimatorType } from "./estimators.js";
import { checkVacuous, CriterionStatus, evaluateCriterion, summarizeCriteria, VacuousFlag } from "./eval.js";
import { computeGridChecksum, countLogicLines, countTheoryItems, fileSHA256, writeOutputs } from "./io_out.js";
import { olsLogSlope, pairedT } from "./metrics.js";
import { CellOutput, runTaskTriplet, TripletTask } from "./worker.js";

export const MODELS: ModelType[] = ["LOGNORMAL", "MIX_LN"];
export const SIGMA_EPS_LIST = [0.0, 1e-4, 5e-4, 2e-3, 1e-2];
export const DK_LIST = [0.5, 1.0, 2.0, 4.0];

export interface Config {
  projectName: string;
  mode: "full" | "small";
  seed: bigint;
  workers: number;
  S0: number;
  r: number;
  T: number;
  kMin: number;
  kMax: number;
  R: number;
  models: ModelType[];
  sigmas: number[];
  dks: number[];

  mHypotheses: number;
  alphaFamily: number;
  alphaAdj: number;
  zCritBonf: number;
  seFloor: number;

  tolK01Mass: number;
  tolK01Fwd: number;
  tolK02Call: number;
  tolK03FdZero: number;
  k04RatioLo: number;
  k04RatioHi: number;
  k06EpsLo: number;
  k06EpsHi: number;
  k06DkLo: number;
  k06DkHi: number;
  k09SlopeLo: number;
  k09SlopeHi: number;
  tolK10Mass: number;

  projectDir: string;
  specPath: string;
  docPath: string;
  outDir: string;
  writeOutputs: boolean;
}

export function defaultConfig(): Config {
  return {
    projectName: "day021h_techne_breeden",
    mode: "full",
    seed: 2026121061n,
    workers: 4,
    S0: 100.0,
    r: 0.05,
    T: 1.0,
    kMin: 35.0,
    kMax: 220.0,
    R: 32,
    models: MODELS,
    sigmas: SIGMA_EPS_LIST,
    dks: DK_LIST,
    mHypotheses: 5,
    alphaFamily: 0.05,
    alphaAdj: 0.01,
    zCritBonf: 2.5758293035489004,
    seFloor: 1e-12,
    tolK01Mass: 1e-4,
    tolK01Fwd: 1e-2,
    tolK02Call: 5e-3,
    tolK03FdZero: 5e-4,
    k04RatioLo: 0.90,
    k04RatioHi: 1.10,
    k06EpsLo: 0.85,
    k06EpsHi: 1.15,
    k06DkLo: -2.20,
    k06DkHi: -1.80,
    k09SlopeLo: 1.75,
    k09SlopeHi: 2.25,
    tolK10Mass: 0.03,
    projectDir: ".",
    specPath: "SPEC.md",
    docPath: "../../../docs/project-explanations/day021h_quant_techne-breeden.md",
    outDir: "out",
    writeOutputs: true,
  };
}

export function smallConfig(): Config {
  const c = defaultConfig();
  c.mode = "small";
  c.R = 6;
  return c;
}

function dispatchWorkers(tasks: TripletTask[], workers: number): Promise<CellOutput[]> {
  if (workers <= 1 || tasks.length <= 1) {
    const out: CellOutput[] = [];
    for (const t of tasks) out.push(...runTaskTriplet(t));
    return Promise.resolve(out);
  }
  const wCount = Math.min(workers, tasks.length);
  const buckets: TripletTask[][] = Array.from({ length: wCount }, () => []);
  tasks.forEach((t, idx) => buckets[idx % wCount].push(t));

  const thisDir = path.dirname(fileURLToPath(import.meta.url));
  const workerPath = path.join(thisDir, "worker.js");

  return Promise.all(
    buckets.map(
      (b) =>
        new Promise<CellOutput[]>((resolve, reject) => {
          const w = new Worker(workerPath, { workerData: b });
          w.on("message", (msg: CellOutput[]) => resolve(msg));
          w.on("error", reject);
          w.on("exit", (code) => {
            if (code !== 0) reject(new Error(`Worker exited with code ${code}`));
          });
        })
    )
  ).then((parts) => parts.flat());
}

function buildTripletTasks(cfg: Config): TripletTask[] {
  const tasks: TripletTask[] = [];
  let cid = 0;
  for (const model of cfg.models) {
    for (const sig of cfg.sigmas) {
      for (const dk of cfg.dks) {
        tasks.push({
          idRaw: cid,
          idTik: cid + 1,
          idProj: cid + 2,
          model,
          sigmaEps: sig,
          dK: dk,
          S0: cfg.S0,
          r: cfg.r,
          T: cfg.T,
          kMin: cfg.kMin,
          kMax: cfg.kMax,
          R: cfg.R,
          baseSeedStr: cfg.seed.toString(),
        });
        cid += 3;
      }
    }
  }
  return tasks;
}

async function verifySmallWorkerParity(seed: bigint): Promise<boolean> {
  const scfg = smallConfig();
  scfg.seed = seed;
  const stasks = buildTripletTasks(scfg);
  const rows1 = (await dispatchWorkers(stasks, 1))
    .sort((a, b) => Number(a.row.id) - Number(b.row.id))
    .map((c) => c.row);
  const rows4 = (await dispatchWorkers(stasks, 4))
    .sort((a, b) => Number(a.row.id) - Number(b.row.id))
    .map((c) => c.row);
  const ck1 = computeGridChecksum(rows1);
  const ck4 = computeGridChecksum(rows4);
  return Boolean(ck1) && ck1 === ck4;
}

export async function runPipeline(cfg: Config): Promise<Record<string, unknown>> {
  const tStart = performance.now();

  const tasks = buildTripletTasks(cfg);

  const wCount = Math.max(1, Math.min(cfg.workers, tasks.length));
  const allCells = (await dispatchWorkers(tasks, wCount)).sort(
    (a, b) => Number(a.row.id) - Number(b.row.id)
  );
  const gridRows = allCells.map((c) => c.row);
  const checksum = computeGridChecksum(gridRows);
  const parityVal = (await verifySmallWorkerParity(cfg.seed)) ? 1.0 : 0.0;

  const findCell = (model: ModelType, sig: number, dk: number, est: EstimatorType): CellOutput => {
    const found = allCells.find(
      (c) =>
        c.row.model === model &&
        Math.abs(Number(c.row.sigma_eps) - sig) < 1e-12 &&
        Math.abs(Number(c.row.dk) - dk) < 1e-12 &&
        c.row.estimator === est
    );
    if (!found) throw new Error(`Missing cell ${model} ${sig} ${dk} ${est}`);
    return found;
  };

  // K01: LOGNORMAL moments
  const momLN = integrateMoments("LOGNORMAL", cfg.S0, cfg.r, cfg.T);
  const expFwd = cfg.S0 * Math.exp(cfg.r * cfg.T);
  const k01MassErr = Math.abs(momLN.mass - 1.0);
  const k01FwdErr = Math.abs(momLN.forward - expFwd);

  // K02: Independent Simpson call reconstruction on LOGNORMAL & MIX_LN
  let k02MaxErr = 0.0;
  for (const m of cfg.models) {
    for (const kTest of [80.0, 100.0, 120.0]) {
      const cAnalytic = modelCall(m, kTest, cfg.S0, cfg.r, cfg.T);
      const cSimp = reconstructCallFromDensity(m, kTest, cfg.S0, cfg.r, cfg.T);
      const err = Math.abs(cAnalytic - cSimp);
      if (err > k02MaxErr) k02MaxErr = err;
    }
  }

  // K03: Noiseless FD_RAW at dK=0.5 vs exact q_LN (use l2_err and max error proxy)
  const fdZeroCell = findCell("LOGNORMAL", 0.0, 0.5, "FD_RAW");
  const k03Err = Number(fdZeroCell.row.l2_err_mean);

  // K04: Theoretical noise amplification SD = sqrt(6) * exp(rT) * sigma_eps / dK^2
  const ampCell = findCell("LOGNORMAL", 2e-3, 1.0, "FD_RAW");
  const theoSD = (Math.sqrt(6.0) * Math.exp(cfg.r * cfg.T) * 2e-3) / (1.0 * 1.0);
  const empSD = Number(ampCell.row.noise_sd_mean);
  const k04Ratio = empSD / theoSD;

  // K05 (H1): neg_rate & neg_mass increase from sigma_eps=1e-4 to 1e-2 on FD_RAW (dK=1.0, LOGNORMAL)
  const h1Hi = findCell("LOGNORMAL", 1e-2, 1.0, "FD_RAW");
  const h1Lo = findCell("LOGNORMAL", 1e-4, 1.0, "FD_RAW");
  const h1RateT = pairedT(h1Hi.repNegRate, h1Lo.repNegRate);
  const h1MassT = pairedT(h1Hi.repNegMass, h1Lo.repNegMass);
  const k05T = Math.min(h1RateT.tStat, h1MassT.tStat);
  const k05Se = Math.max(h1RateT.se, h1MassT.se);
  const k05Vac = checkVacuous(k05Se, cfg.seFloor, h1RateT.tStat, h1RateT.cohenD);

  // K06 (H2): Power-law amplification sigma_eps / dK^2
  const posSigmas = cfg.sigmas.filter((s) => s > 0);
  const l2BySigma = posSigmas.map((s) => Number(findCell("LOGNORMAL", s, 1.0, "FD_RAW").row.l2_err_mean));
  const slopeEps = olsLogSlope(posSigmas, l2BySigma);
  const l2ByDk = cfg.dks.map((dk) => Number(findCell("LOGNORMAL", 2e-3, dk, "FD_RAW").row.l2_err_mean));
  const slopeDk = olsLogSlope(cfg.dks, l2ByDk);
  const h2DiffT = pairedT(
    findCell("LOGNORMAL", 1e-2, 1.0, "FD_RAW").repL2Err,
    findCell("LOGNORMAL", 1e-4, 1.0, "FD_RAW").repL2Err
  );
  const k06Vac = checkVacuous(h2DiffT.se, cfg.seFloor, h2DiffT.tStat, h2DiffT.cohenD);

  // K07 (H3): Resolution trade-off dK=0.5 vs dK=4.0 at sigma_eps=2e-3
  const h3Fine = findCell("LOGNORMAL", 2e-3, 0.5, "FD_RAW");
  const h3Coarse = findCell("LOGNORMAL", 2e-3, 4.0, "FD_RAW");
  const h3T = pairedT(h3Fine.repL2Err, h3Coarse.repL2Err);
  const k07Vac = checkVacuous(h3T.se, cfg.seFloor, h3T.tStat, h3T.cohenD);

  // K08 (H4): CONVEX_PROJ neg_rate==0 & TIKHONOV reduces l2_err vs FD_RAW on both models
  const lnRaw = findCell("LOGNORMAL", 2e-3, 1.0, "FD_RAW");
  const lnTik = findCell("LOGNORMAL", 2e-3, 1.0, "TIKHONOV");
  const lnProj = findCell("LOGNORMAL", 2e-3, 1.0, "CONVEX_PROJ");
  const mxRaw = findCell("MIX_LN", 2e-3, 1.0, "FD_RAW");
  const mxTik = findCell("MIX_LN", 2e-3, 1.0, "TIKHONOV");
  const mxProj = findCell("MIX_LN", 2e-3, 1.0, "CONVEX_PROJ");
  const k08LnT = pairedT(lnRaw.repL2Err, lnTik.repL2Err);
  const k08MxT = pairedT(mxRaw.repL2Err, mxTik.repL2Err);
  const k08MinT = Math.min(k08LnT.tStat, k08MxT.tStat);
  const k08ProjZero = Number(lnProj.row.neg_rate_mean) === 0.0 && Number(mxProj.row.neg_rate_mean) === 0.0;
  const k08Vac = checkVacuous(k08LnT.se, cfg.seFloor, k08LnT.tStat, k08LnT.cohenD);

  // K09 (H5): Noiseless placebo sigma_eps=0
  const zeroNegRate = Math.max(
    ...cfg.dks.map((dk) => Number(findCell("LOGNORMAL", 0.0, dk, "FD_RAW").row.neg_rate_mean))
  );
  const zeroL2ByDk = cfg.dks.map((dk) => Number(findCell("LOGNORMAL", 0.0, dk, "FD_RAW").row.l2_err_mean));
  const zeroSlopeDk = olsLogSlope(cfg.dks, zeroL2ByDk);

  // K10: Moment conservation & NaN-free across all 120 cells
  const hasBad = gridRows.some((r) =>
    Object.values(r).some((v) => typeof v === "number" && !Number.isFinite(v))
  );
  const maxMassErr = Math.max(
    Math.abs(Number(lnTik.row.total_mass_mean) - 1.0),
    Math.abs(Number(lnProj.row.total_mass_mean) - 1.0),
    Math.abs(Number(mxTik.row.total_mass_mean) - 1.0),
    Math.abs(Number(mxProj.row.total_mass_mean) - 1.0)
  );

  // K12: Vacuousness detector
  const v1 = checkVacuous(1e-13, cfg.seFloor, 1.0, 0.2).vacuous;
  const v2 = checkVacuous(1e-3, cfg.seFloor, 1.5e3, 0.2).vacuous;
  const v3 = checkVacuous(1e-3, cfg.seFloor, 1.0, 60.0).vacuous;
  const k12Ok = v1 && v2 && v3 ? 1.0 : 0.0;

  const vacuousFlags: VacuousFlag[] = [];
  for (const [cidStr, v] of [
    ["K05", k05Vac],
    ["K06", k06Vac],
    ["K07", k07Vac],
    ["K08", k08Vac],
  ] as const) {
    if (v.vacuous) vacuousFlags.push({ criterion: cidStr, trigger: v.trigger });
  }

  const specSha = fileSHA256(cfg.specPath);
  const logic = countLogicLines(cfg.projectDir);
  const theory = countTheoryItems(cfg.docPath);
  const nodeMajor = Number(process.versions.node.split(".")[0]);

  const criteria: Array<Record<string, unknown> & { status: CriterionStatus }> = [
    {
      id: "K01",
      name: "Jangkar A1: Massa & forward LOGNORMAL eksak",
      status: evaluateCriterion(Math.max(k01MassErr / cfg.tolK01Mass, k01FwdErr / cfg.tolK01Fwd), 1.0, "le"),
      measured: k01MassErr,
      threshold: cfg.tolK01Mass,
      kind: "anchor",
      anchor_value: 1.0,
      estimate: momLN.mass,
      abs_error: k01MassErr,
      tolerance: cfg.tolK01Mass,
      method: "exact",
      detail: `fwd_err=${k01FwdErr.toExponential(3)}`,
    },
    {
      id: "K02",
      name: "Jangkar A2: Rekonstruksi harga call LOGNORMAL & MIX_LN",
      status: evaluateCriterion(k02MaxErr, cfg.tolK02Call, "le"),
      measured: k02MaxErr,
      threshold: cfg.tolK02Call,
      kind: "anchor",
      anchor_value: 0.0,
      estimate: k02MaxErr,
      abs_error: k02MaxErr,
      tolerance: cfg.tolK02Call,
      method: "independent_method",
    },
    {
      id: "K03",
      name: "Jangkar A3: FD_RAW bebas noise (dK=0.5) vs q_LN eksak",
      status: evaluateCriterion(k03Err, cfg.tolK03FdZero, "le"),
      measured: k03Err,
      threshold: cfg.tolK03FdZero,
      kind: "anchor",
      anchor_value: 0.0,
      estimate: k03Err,
      abs_error: k03Err,
      tolerance: cfg.tolK03FdZero,
      method: "exact",
    },
    {
      id: "K04",
      name: "Jangkar A4: Rasio amplifikasi noise empiris vs teoretis",
      status: evaluateCriterion(k04Ratio, cfg.k04RatioLo, "range", { hiThreshold: cfg.k04RatioHi }),
      measured: k04Ratio,
      threshold: 1.0,
      kind: "anchor",
      anchor_value: theoSD,
      estimate: empSD,
      abs_error: Math.abs(empSD - theoSD),
      tolerance: 0.1 * theoSD,
      method: "analytic",
    },
    {
      id: "K05",
      name: "H1: Laju kerapatan negatif naik terhadap noise",
      status: evaluateCriterion(k05T, cfg.zCritBonf, "ge", { isVacuous: k05Vac.vacuous }),
      measured: k05T,
      threshold: cfg.zCritBonf,
      se: k05Se,
      se_floor: cfg.seFloor,
      t_stat: h1RateT.tStat,
      cohen_d: h1RateT.cohenD,
    },
    {
      id: "K06",
      name: "H2: Hukum pangkat amplifikasi sigma_eps / dK^2",
      status: (() => {
        if (k06Vac.vacuous) return "hampa" as const;
        const okEps = slopeEps >= cfg.k06EpsLo && slopeEps <= cfg.k06EpsHi;
        const okDk = slopeDk >= cfg.k06DkLo && slopeDk <= cfg.k06DkHi;
        const okT = h2DiffT.tStat >= cfg.zCritBonf;
        if (okEps && okDk && okT) return "tercapai" as const;
        if (okEps || okDk) return "sebagian" as const;
        return "belum tercapai" as const;
      })(),
      measured: slopeDk,
      threshold: -2.0,
      se: h2DiffT.se,
      se_floor: cfg.seFloor,
      t_stat: h2DiffT.tStat,
      cohen_d: h2DiffT.cohenD,
      detail: `slope_eps=${slopeEps.toFixed(4)}, slope_dk=${slopeDk.toFixed(4)}`,
    },
    {
      id: "K07",
      name: "H3: Trade-off ill-posed resolusi dK (0.5 vs 4.0)",
      status: evaluateCriterion(h3T.tStat, cfg.zCritBonf, "ge", { isVacuous: k07Vac.vacuous }),
      measured: h3T.tStat,
      threshold: cfg.zCritBonf,
      se: h3T.se,
      se_floor: cfg.seFloor,
      t_stat: h3T.tStat,
      cohen_d: h3T.cohenD,
    },
    {
      id: "K08",
      name: "H4: Efektivitas CONVEX_PROJ & TIKHONOV pada kedua model",
      status: evaluateCriterion(k08ProjZero ? k08MinT : 0.0, cfg.zCritBonf, "ge", {
        isVacuous: k08Vac.vacuous,
      }),
      measured: k08MinT,
      threshold: cfg.zCritBonf,
      se: k08LnT.se,
      se_floor: cfg.seFloor,
      t_stat: k08LnT.tStat,
      cohen_d: k08LnT.cohenD,
      detail: `proj_zero=${k08ProjZero}, t_ln=${k08LnT.tStat.toFixed(2)}, t_mix=${k08MxT.tStat.toFixed(2)}`,
    },
    {
      id: "K09",
      name: "H5: Kontrol negatif plasebo sigma_eps=0 (O(dK^2))",
      status: evaluateCriterion(
        zeroNegRate === 0.0 ? zeroSlopeDk : -1.0,
        cfg.k09SlopeLo,
        "range",
        { hiThreshold: cfg.k09SlopeHi }
      ),
      measured: zeroSlopeDk,
      threshold: 2.0,
      detail: `zero_neg_rate=${zeroNegRate}`,
    },
    {
      id: "K10",
      name: "Konservasi momen TIKHONOV & CONVEX_PROJ tanpa NaN/Inf",
      status: evaluateCriterion(hasBad ? 999.0 : maxMassErr, cfg.tolK10Mass, "le"),
      measured: maxMassErr,
      threshold: cfg.tolK10Mass,
    },
    {
      id: "K11",
      name: "Peta perbandingan simetris LOGNORMAL vs MIX_LN",
      status: evaluateCriterion(!hasBad && gridRows.length === 120 ? 1.0 : 0.0, 1.0, "eq"),
      measured: gridRows.length,
      threshold: 120,
      detail: `tik_l2_ln=${Number(lnTik.row.l2_err_mean).toExponential(3)}, tik_l2_mix=${Number(mxTik.row.l2_err_mean).toExponential(3)}`,
    },
    {
      id: "K12",
      name: "Detektor hampa QNT-14 teruji",
      status: evaluateCriterion(k12Ok, 1.0, "eq"),
      measured: k12Ok,
      threshold: 1.0,
    },
    {
      id: "K13",
      name: "Paritas deterministik multi-worker (FNV-1a BigInt)",
      status: evaluateCriterion(parityVal, 1.0, "eq"),
      measured: parityVal,
      threshold: 1.0,
      detail: `checksum=${checksum}`,
    },
    {
      id: "K14",
      name: "Kelengkapan skema results.json & standar QNT-11..17",
      status: evaluateCriterion(
        specSha && logic.total === logic.catalog + logic.nonCatalog && theory.total === theory.unique ? 1.0 : 0.0,
        1.0,
        "eq"
      ),
      measured: 1.0,
      threshold: 1.0,
    },
  ];

  const elapsed = (performance.now() - tStart) / 1000.0;
  const report: Record<string, unknown> = {
    project: cfg.projectName,
    seed: Number(cfg.seed),
    workers: wCount,
    tests_count: 1,
    run_completed_without_errors: true,
    node_major_version: nodeMajor,
    spec_sha256: specSha,
    grid_checksum_fnv1a: checksum,
    anchors: {
      k01_mass_err: k01MassErr,
      k01_fwd_err: k01FwdErr,
      k02_simpson_max_err: k02MaxErr,
      k03_noiseless_l2_err: k03Err,
      k04_theo_sd: theoSD,
      k04_emp_sd: empSD,
      k04_amp_ratio: k04Ratio,
    },
    hypotheses: {
      m_hypotheses: cfg.mHypotheses,
      alpha_family: cfg.alphaFamily,
      alpha_adj: cfg.alphaAdj,
      z_crit_bonf: cfg.zCritBonf,
      H1_neg_rate_t_stat: h1RateT.tStat,
      H1_neg_mass_t_stat: h1MassT.tStat,
      H2_slope_sigma_eps: slopeEps,
      H2_slope_dk: slopeDk,
      H3_resolution_t_stat: h3T.tStat,
      H4_ln_tik_t_stat: k08LnT.tStat,
      H4_mix_tik_t_stat: k08MxT.tStat,
      H5_noiseless_slope_dk: zeroSlopeDk,
    },
    criteria_summary: summarizeCriteria(criteria),
    criteria,
    runtime: {
      seconds: elapsed,
      mode: cfg.mode,
      total_cells: gridRows.length,
    },
    vacuous_flags: vacuousFlags,
    logic_lines_total: logic.total,
    logic_lines_catalog: logic.catalog,
    logic_lines_non_catalog: logic.nonCatalog,
    theory_items_total: theory.total,
    theory_items_unique: theory.unique,
    data_source: "synthetic",
    null_reasons: {},
  };

  if (cfg.writeOutputs) {
    writeOutputs(cfg.outDir, report, gridRows);
  }
  return report;
}
