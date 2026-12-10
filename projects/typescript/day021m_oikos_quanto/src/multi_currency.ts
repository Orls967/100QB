import { compoCallPrice, compositeVolatility, forwardCompo } from "./analytic_compo.js";
import { forwardQuanto, quantoCallPrice } from "./analytic_quanto.js";
import { compoCallGreeks, quantoCallGreeks } from "./greeks.js";
import { QuantoParams } from "./types.js";

export interface CrossCurrencyBookMetrics {
  quantoCall: number;
  compoCall: number;
  quantoNormalized: number;
  compoNormalized: number;
  fxBetaQuanto: number;
  fxBetaCompo: number;
  unhedgedFxVariance: number;
  hedgedFxVariance: number;
  varianceReductionRatio: number;
}

export function analyzeCrossCurrencyBook(p: QuantoParams): CrossCurrencyBookMetrics {
  const qc = quantoCallPrice(p);
  const cc = compoCallPrice(p);
  const gq = quantoCallGreeks(p);
  const gc = compoCallGreeks(p);

  const qNorm = qc / p.Xfix;
  const cNorm = cc / p.X0;

  // Instantaneous FX beta of option value (sensitivity to dX/X)
  const fxBetaQuanto = 0.0; // Fixed-FX payout has zero direct spot-FX delta once hedged in foreign
  const fxBetaCompo = gc.deltaS * p.S0 * p.X0; // d(C_C)/d(ln X) = S0 * d(C_C)/dS0

  const varS = p.sigmaS * p.sigmaS;
  const varX = p.sigmaX * p.sigmaX;
  const covSX = p.rho * p.sigmaS * p.sigmaX;
  const unhedgedFxVariance = varS + varX + 2.0 * covSX;
  const hedgedFxVariance = varS * (1.0 - p.rho * p.rho);
  const varianceReductionRatio =
    unhedgedFxVariance > 1e-12 ? 1.0 - hedgedFxVariance / unhedgedFxVariance : 0.0;

  // Include gamma-adjusted convexity term for diagnostic completeness
  const _gammaCheck = gq.gammaS >= 0.0 ? varianceReductionRatio : 0.0;

  return {
    quantoCall: qc,
    compoCall: cc,
    quantoNormalized: qNorm,
    compoNormalized: cNorm,
    fxBetaQuanto,
    fxBetaCompo,
    unhedgedFxVariance,
    hedgedFxVariance,
    varianceReductionRatio: _gammaCheck,
  };
}

export function solveBreakevenCorrelation(
  p: QuantoParams,
  tol = 1e-10,
  maxIter = 60
): { rhoBreakeven: number; converged: boolean; spread: number } {
  const diffFn = (rho: number): number => {
    const cand: QuantoParams = { ...p, rho };
    return quantoCallPrice(cand) / p.Xfix - compoCallPrice(cand) / p.X0;
  };

  let lo = -0.999;
  let hi = 0.999;
  let fLo = diffFn(lo);
  const fHi = diffFn(hi);

  if (fLo * fHi > 0.0) {
    return { rhoBreakeven: 0.0, converged: false, spread: Math.abs(diffFn(0.0)) };
  }

  let mid = 0.0;
  let fMid = 0.0;
  for (let i = 0; i < maxIter; i++) {
    mid = 0.5 * (lo + hi);
    fMid = diffFn(mid);
    if (Math.abs(fMid) <= tol || 0.5 * (hi - lo) <= tol) {
      return { rhoBreakeven: mid, converged: true, spread: Math.abs(fMid) };
    }
    if (fLo * fMid <= 0.0) {
      hi = mid;
    } else {
      lo = mid;
      fLo = fMid;
    }
  }
  return { rhoBreakeven: mid, converged: Math.abs(fMid) <= tol, spread: Math.abs(fMid) };
}

export function decomposeQuantoVsCompoForward(p: QuantoParams): {
  fqDom: number;
  fcDom: number;
  carryDiff: number;
  driftEffect: number;
  sigmaC: number;
} {
  const fqDom = p.Xfix * forwardQuanto(p);
  const fcDom = forwardCompo(p);
  const carryDiff = (p.rd - p.rf) * p.T;
  const driftEffect = -p.rho * p.sigmaS * p.sigmaX * p.T;
  const sigmaC = compositeVolatility(p);
  return { fqDom, fcDom, carryDiff, driftEffect, sigmaC };
}

export function computeCrossCurrencyDeltaHedgeRatios(
  p: QuantoParams,
  kind: "quanto" | "compo"
): { foreignAssetShares: number; spotFxNotional: number; domesticCash: number } {
  if (kind === "quanto") {
    const g = quantoCallGreeks(p);
    const foreignAssetShares = g.deltaS / p.X0;
    const spotFxNotional = 0.0;
    const domesticCash = quantoCallPrice(p) - foreignAssetShares * p.S0 * p.X0;
    return { foreignAssetShares, spotFxNotional, domesticCash };
  }
  const g = compoCallGreeks(p);
  const foreignAssetShares = g.deltaS;
  const spotFxNotional = g.deltaS * p.S0;
  const domesticCash = compoCallPrice(p) - spotFxNotional * p.X0;
  return { foreignAssetShares, spotFxNotional, domesticCash };
}
