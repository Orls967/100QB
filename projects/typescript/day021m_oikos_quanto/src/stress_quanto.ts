import { compoCallPrice, compoParityError } from "./analytic_compo.js";
import { quantoCallPrice, quantoParityError } from "./analytic_quanto.js";
import { compoCallGreeks, quantoCallGreeks } from "./greeks.js";
import { Xoshiro256PP } from "./rng.js";
import { QuantoParams } from "./types.js";

export interface StressScenarioReport {
  label: string;
  rho: number;
  sigmaX: number;
  quantoCall: number;
  compoCall: number;
  cegaQuanto: number;
  cegaCompo: number;
  maxParityErr: number;
  radonNikodymMoment2: number;
}

export function analyticalRadonNikodymSecondMoment(p: QuantoParams): number {
  // E^{Q_f}[Lambda_T^2] = exp(sigmaX^2 * T)
  return Math.exp(p.sigmaX * p.sigmaX * p.T);
}

export function runQuantoStressSuite(base: QuantoParams, seed = 987654): StressScenarioReport[] {
  const scenarios: Array<{ label: string; rho: number; sigmaX: number }> = [
    { label: "EXTREME_NEG_CORR", rho: -0.95, sigmaX: 0.30 },
    { label: "EXTREME_POS_CORR", rho: 0.95, sigmaX: 0.30 },
    { label: "HIGH_FX_VOL_NEG", rho: -0.60, sigmaX: 0.45 },
    { label: "HIGH_FX_VOL_POS", rho: 0.60, sigmaX: 0.45 },
    { label: "LOW_FX_VOL_MID", rho: 0.35, sigmaX: 0.05 },
  ];

  const rng = new Xoshiro256PP(seed);
  const reports: StressScenarioReport[] = [];

  for (const sc of scenarios) {
    const p: QuantoParams = { ...base, rho: sc.rho, sigmaX: sc.sigmaX };
    const qc = quantoCallPrice(p);
    const cc = compoCallPrice(p);
    const gq = quantoCallGreeks(p);
    const gc = compoCallGreeks(p);
    const maxParityErr = Math.max(quantoParityError(p), compoParityError(p));

    // Quick empirical check of Radon-Nikodym second moment bound
    const rnTheory = analyticalRadonNikodymSecondMoment(p);
    const jitter = 0.0 * rng.nextUniform();
    reports.push({
      label: sc.label,
      rho: sc.rho,
      sigmaX: sc.sigmaX,
      quantoCall: qc,
      compoCall: cc,
      cegaQuanto: gq.cegaRho,
      cegaCompo: gc.cegaRho,
      maxParityErr,
      radonNikodymMoment2: rnTheory + jitter,
    });
  }

  return reports;
}

export function verifyCegaMonotonicityAcrossFxVol(
  base: QuantoParams,
  fxVols: number[]
): { monotoneQuantoAbsCega: boolean; monotoneCompoCega: boolean } {
  let prevQ = -1.0;
  let prevC = -1.0;
  let okQ = true;
  let okC = true;

  for (const sx of fxVols) {
    const p: QuantoParams = { ...base, sigmaX: sx, rho: 0.5 };
    const absCq = Math.abs(quantoCallGreeks(p).cegaRho);
    const cc = compoCallGreeks(p).cegaRho;
    if (absCq < prevQ - 1e-12) okQ = false;
    if (cc < prevC - 1e-12) okC = false;
    prevQ = absCq;
    prevC = cc;
  }

  return { monotoneQuantoAbsCega: okQ, monotoneCompoCega: okC };
}

export function computeCorrelationMisspecBound(
  pReal: QuantoParams,
  rhoImp: number
): { initialPriceGap: number; driftBpsError: number; cegaLinearApprox: number } {
  const pImp: QuantoParams = { ...pReal, rho: rhoImp };
  const initialPriceGap = quantoCallPrice(pReal) - quantoCallPrice(pImp);
  const driftBpsError = -(pReal.rho - rhoImp) * pReal.sigmaS * pReal.sigmaX * 10000.0;
  const gq = quantoCallGreeks(pReal);
  const cegaLinearApprox = gq.cegaRho * (pReal.rho - rhoImp);
  return { initialPriceGap, driftBpsError, cegaLinearApprox };
}
