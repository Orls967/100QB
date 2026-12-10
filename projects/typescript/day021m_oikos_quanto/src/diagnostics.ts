import { compoCallPrice } from "./analytic_compo.js";
import { quantoCallPrice } from "./analytic_quanto.js";
import { simulateGirsanovQfRep } from "./girsanov.js";
import { simulateQuantoHedgingRep } from "./hedging.js";
import { mean, se } from "./math_util.js";
import { simulateMcQdRep } from "./mc2d.js";
import { solvePde2DAdi } from "./pde2d_adi.js";
import { deriveSeed, Xoshiro256PP } from "./rng.js";
import { QuantoParams } from "./types.js";

export interface AdiConvergenceRow {
  nu: number;
  nv: number;
  nTau: number;
  quantoErr: number;
  compoErr: number;
}

export function evaluateAdiConvergence(p: QuantoParams): AdiConvergenceRow[] {
  const qRef = quantoCallPrice(p);
  const cRef = compoCallPrice(p);
  const configs: Array<[number, number, number]> = [
    [33, 25, 18],
    [65, 49, 32],
    [97, 65, 48],
  ];
  return configs.map(([nu, nv, nTau]) => {
    const pq = solvePde2DAdi(p, "quanto", true, nu, nv, nTau);
    const pc = solvePde2DAdi(p, "compo", true, nu, nv, nTau);
    return {
      nu,
      nv,
      nTau,
      quantoErr: Math.abs(pq - qRef),
      compoErr: Math.abs(pc - cRef),
    };
  });
}

export interface MeasureCrossAudit {
  qdMean: number;
  qdSe: number;
  qfMean: number;
  qfSe: number;
  lambdaMean: number;
  lambdaSe: number;
  zDiff: number;
}

export function auditMeasureEquivalence(
  p: QuantoParams,
  reps: number,
  mcPairs: number,
  seed: number
): MeasureCrossAudit {
  const fq = p.S0 * Math.exp((p.rf - p.q - p.rho * p.sigmaS * p.sigmaX) * p.T);
  const fc = p.S0 * p.X0 * Math.exp((p.rd - p.q) * p.T);

  const qdVals = new Float64Array(reps);
  const qfVals = new Float64Array(reps);
  const lamVals = new Float64Array(reps);

  for (let r = 0; r < reps; r++) {
    const rngD = new Xoshiro256PP(deriveSeed(seed, 888, r, 1));
    const rngF = new Xoshiro256PP(deriveSeed(seed, 888, r, 2));
    const resD = simulateMcQdRep(p, mcPairs, rngD, fq, fc);
    const resF = simulateGirsanovQfRep(p, mcPairs, rngF);
    qdVals[r] = resD.quantoCall;
    qfVals[r] = resF.quantoCall;
    lamVals[r] = resF.lambdaMean;
  }

  const qdMean = mean(qdVals);
  const qdSe = se(qdVals);
  const qfMean = mean(qfVals);
  const qfSe = se(qfVals);
  const lambdaMean = mean(lamVals);
  const lambdaSe = se(lamVals);
  const combSe = Math.sqrt(qdSe * qdSe + qfSe * qfSe);
  const zDiff = combSe > 0 ? Math.abs(qdMean - qfMean) / combSe : 0.0;

  return { qdMean, qdSe, qfMean, qfSe, lambdaMean, lambdaSe, zDiff };
}

export interface HedgeMisspecProfile {
  rhoImp: number;
  meanPnl: number;
  cvar5: number;
  stdPnl: number;
}

export function profileHedgeMisspecification(
  pReal: QuantoParams,
  rhoImps: number[],
  nPaths: number,
  nSteps: number,
  seed: number
): HedgeMisspecProfile[] {
  return rhoImps.map((rhoImp, idx) => {
    const rng = new Xoshiro256PP(deriveSeed(seed, 777, idx, 1));
    const st = simulateQuantoHedgingRep(pReal, rhoImp, nPaths, nSteps, rng);
    return {
      rhoImp,
      meanPnl: st.meanPnl,
      cvar5: st.cvar5Pnl,
      stdPnl: st.stdPnl,
    };
  });
}
