// Worker task execution for Breeden-Litzenberger density estimation (node:worker_threads).

import { isMainThread, parentPort, workerData } from "node:worker_threads";

import { modelCall, modelDensity, ModelType } from "./analytic.js";
import {
  convexProjPAVA,
  createWorkspace,
  EstimatorType,
  fdRaw,
  tikhonovGammaIdx,
  tikhonovSmooth,
} from "./estimators.js";
import { computeDensityMetrics, meanSdSe } from "./metrics.js";
import { deriveSeed, Xoshiro256PP } from "./rng.js";

export interface TripletTask {
  idRaw: number;
  idTik: number;
  idProj: number;
  model: ModelType;
  sigmaEps: number;
  dK: number;
  S0: number;
  r: number;
  T: number;
  kMin: number;
  kMax: number;
  R: number;
  baseSeedStr: string;
}

export interface CellOutput {
  row: Record<string, unknown>;
  repNegRate: number[];
  repNegMass: number[];
  repL2Err: number[];
  repMassErr: number[];
  repFwdErr: number[];
  repNoiseSD: number[];
}

export function runTaskTriplet(t: TripletTask): CellOutput[] {
  const n = Math.round((t.kMax - t.kMin) / t.dK) + 1;
  const strikes = new Float64Array(n);
  const cExact = new Float64Array(n);
  const qExact = new Float64Array(n);
  const cNoisy = new Float64Array(n);
  const qRaw = new Float64Array(n);
  const qTik = new Float64Array(n);
  const qProj = new Float64Array(n);

  for (let i = 0; i < n; i++) {
    const k = t.kMin + i * t.dK;
    strikes[i] = k;
    cExact[i] = modelCall(t.model, k, t.S0, t.r, t.T);
    qExact[i] = modelDensity(t.model, k, t.S0, t.r, t.T);
  }

  const ws = createWorkspace(n);
  const gammaIdx = tikhonovGammaIdx(t.sigmaEps, t.dK);
  const expectedFwd = t.S0 * Math.exp(t.r * t.T);
  const baseSeed = BigInt(t.baseSeedStr);

  const allocStats = () => ({
    negRate: new Array<number>(t.R),
    negMass: new Array<number>(t.R),
    l1Err: new Array<number>(t.R),
    l2Err: new Array<number>(t.R),
    totalMass: new Array<number>(t.R),
    massErr: new Array<number>(t.R),
    fwdErr: new Array<number>(t.R),
    minQ: new Array<number>(t.R),
    noiseSD: new Array<number>(t.R),
  });

  const stRaw = allocStats();
  const stTik = allocStats();
  const stProj = allocStats();

  for (let rep = 0; rep < t.R; rep++) {
    const rSeed = deriveSeed(baseSeed, t.model, t.sigmaEps, t.dK, rep);
    const rng = new Xoshiro256PP(rSeed);
    for (let i = 0; i < n; i++) {
      cNoisy[i] = t.sigmaEps > 0.0 ? cExact[i] + t.sigmaEps * rng.nextNormal() : cExact[i];
    }

    fdRaw(cNoisy, n, t.dK, t.r, t.T, qRaw);
    tikhonovSmooth(cNoisy, n, t.dK, gammaIdx, t.r, t.T, ws, qTik);
    convexProjPAVA(cNoisy, n, t.dK, t.r, t.T, ws, qProj);

    const record = (qHat: Float64Array, st: ReturnType<typeof allocStats>) => {
      const m = computeDensityMetrics(qHat, qExact, strikes, n, t.dK, expectedFwd);
      st.negRate[rep] = m.negRate;
      st.negMass[rep] = m.negMass;
      st.l1Err[rep] = m.l1Err;
      st.l2Err[rep] = m.l2Err;
      st.totalMass[rep] = m.totalMass;
      st.massErr[rep] = Math.abs(m.totalMass - 1.0);
      st.fwdErr[rep] = m.forwardErr;
      st.minQ[rep] = m.minQ;
      st.noiseSD[rep] = m.noiseSD;
    };

    record(qRaw, stRaw);
    record(qTik, stTik);
    record(qProj, stProj);
  }

  const summarize = (cid: number, est: EstimatorType, st: ReturnType<typeof allocStats>): CellOutput => {
    const nr = meanSdSe(st.negRate);
    const nm = meanSdSe(st.negMass);
    const l1 = meanSdSe(st.l1Err);
    const l2 = meanSdSe(st.l2Err);
    const tm = meanSdSe(st.totalMass);
    const fe = meanSdSe(st.fwdErr);
    const mq = meanSdSe(st.minQ);
    const nsd = meanSdSe(st.noiseSD);
    return {
      row: {
        id: cid,
        model: t.model,
        sigma_eps: t.sigmaEps,
        dk: t.dK,
        estimator: est,
        n_points: n,
        gamma_idx: est === "TIKHONOV" ? gammaIdx : 0.0,
        neg_rate_mean: nr.mean,
        neg_rate_se: nr.se,
        neg_mass_mean: nm.mean,
        neg_mass_se: nm.se,
        l1_err_mean: l1.mean,
        l1_err_se: l1.se,
        l2_err_mean: l2.mean,
        l2_err_se: l2.se,
        total_mass_mean: tm.mean,
        total_mass_se: tm.se,
        forward_err_mean: fe.mean,
        forward_err_se: fe.se,
        min_q_mean: mq.mean,
        noise_sd_mean: nsd.mean,
      },
      repNegRate: st.negRate,
      repNegMass: st.negMass,
      repL2Err: st.l2Err,
      repMassErr: st.massErr,
      repFwdErr: st.fwdErr,
      repNoiseSD: st.noiseSD,
    };
  };

  return [
    summarize(t.idRaw, "FD_RAW", stRaw),
    summarize(t.idTik, "TIKHONOV", stTik),
    summarize(t.idProj, "CONVEX_PROJ", stProj),
  ];
}

if (!isMainThread && parentPort) {
  const tasks = workerData as TripletTask[];
  const out: CellOutput[] = [];
  for (const t of tasks) {
    out.push(...runTaskTriplet(t));
  }
  parentPort.postMessage(out);
}
