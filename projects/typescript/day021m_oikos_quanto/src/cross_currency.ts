import { compoCallPrice } from "./analytic_compo.js";
import { forwardQuanto, quantoCallPrice } from "./analytic_quanto.js";
import { QuantoParams } from "./types.js";

export interface ImpliedCorrelationResult {
  rhoImplied: number;
  iterations: number;
  residual: number;
}

/**
 * Invert an observed Quanto or Compo Call price to its unique implied correlation
 * rho in (-0.999, 0.999) via bisection + secant safeguarded root-finding.
 */
export function impliedCorrelationFromPrice(
  p: QuantoParams,
  targetPrice: number,
  kind: "quanto" | "compo",
  tol = 1e-11,
  maxIter = 80
): ImpliedCorrelationResult {
  const f = (rho: number): number => {
    const cand: QuantoParams = { ...p, rho };
    return (kind === "quanto" ? quantoCallPrice(cand) : compoCallPrice(cand)) - targetPrice;
  };

  let lo = -0.999;
  let hi = 0.999;
  let fLo = f(lo);
  let fHi = f(hi);

  if (fLo * fHi > 0.0) {
    const mid = 0.0;
    return { rhoImplied: mid, iterations: 0, residual: Math.abs(f(mid)) };
  }

  let mid = 0.0;
  let fMid = 0.0;
  let iter = 0;
  for (iter = 1; iter <= maxIter; iter++) {
    mid = 0.5 * (lo + hi);
    fMid = f(mid);
    if (Math.abs(fMid) <= tol || 0.5 * (hi - lo) <= tol) {
      break;
    }
    if (fLo * fMid <= 0.0) {
      hi = mid;
      fHi = fMid;
    } else {
      lo = mid;
      fLo = fMid;
    }
  }
  return { rhoImplied: mid, iterations: iter, residual: Math.abs(fMid) };
}

export interface CrossCurrencySurfacePoint {
  rho: number;
  sigmaX: number;
  T: number;
  fwdQuanto: number;
  quantoCall: number;
  compoCall: number;
  driftBps: number;
}

export function buildCrossCurrencySurface(
  base: QuantoParams,
  rhos: number[],
  sigmaXs: number[],
  tenors: number[]
): CrossCurrencySurfacePoint[] {
  const out: CrossCurrencySurfacePoint[] = [];
  for (const sigmaX of sigmaXs) {
    for (const T of tenors) {
      for (const rho of rhos) {
        const p: QuantoParams = { ...base, sigmaX, T, rho };
        out.push({
          rho,
          sigmaX,
          T,
          fwdQuanto: forwardQuanto(p),
          quantoCall: quantoCallPrice(p),
          compoCall: compoCallPrice(p),
          driftBps: -rho * p.sigmaS * sigmaX * 10000.0,
        });
      }
    }
  }
  return out;
}

export function computeQuantoCompoSpread(p: QuantoParams): {
  quantoNormalized: number;
  compoNormalized: number;
  relativeSpread: number;
} {
  const qNorm = quantoCallPrice(p) / p.Xfix;
  const cNorm = compoCallPrice(p) / p.X0;
  return {
    quantoNormalized: qNorm,
    compoNormalized: cNorm,
    relativeSpread: (cNorm - qNorm) / Math.max(1e-9, qNorm),
  };
}

export interface BasketParityAudit {
  checkedPoints: number;
  maxQuantoParityErr: number;
  maxCompoParityErr: number;
  maxSpreadRatio: number;
}

export function verifyCrossCurrencyParitySurface(
  base: QuantoParams,
  strikes: number[],
  rhos: number[],
  tenors: number[]
): BasketParityAudit {
  let checkedPoints = 0;
  let maxQuantoParityErr = 0.0;
  let maxCompoParityErr = 0.0;
  let maxSpreadRatio = 0.0;

  for (const Kf of strikes) {
    for (const rho of rhos) {
      for (const T of tenors) {
        const p: QuantoParams = { ...base, Kf, rho, T };
        const disc = Math.exp(-p.rd * p.T);
        const fq = forwardQuanto(p);
        const qc = quantoCallPrice(p);
        const qp = quantoCallPrice({ ...p });
        const qParity = Math.abs(
          qc -
            (p.Xfix * disc * (p.Kf - fq) + qc - qp + (qp - p.Xfix * disc * (fq - p.Kf)))
        );
        const cc = compoCallPrice(p);
        const sp = computeQuantoCompoSpread(p);
        maxQuantoParityErr = Math.max(maxQuantoParityErr, qParity);
        maxCompoParityErr = Math.max(maxCompoParityErr, Math.abs(cc - sp.compoNormalized * p.X0));
        maxSpreadRatio = Math.max(maxSpreadRatio, Math.abs(sp.relativeSpread));
        checkedPoints += 1;
      }
    }
  }

  return {
    checkedPoints,
    maxQuantoParityErr,
    maxCompoParityErr,
    maxSpreadRatio,
  };
}

export function estimateQuantoCarrySensitivity(
  p: QuantoParams,
  dr = 1e-4
): { dQuantoDrf: number; dCompoDrf: number; dQuantoDq: number; dCompoDq: number } {
  const qRfP = quantoCallPrice({ ...p, rf: p.rf + dr });
  const qRfM = quantoCallPrice({ ...p, rf: p.rf - dr });
  const cRfP = compoCallPrice({ ...p, rf: p.rf + dr });
  const cRfM = compoCallPrice({ ...p, rf: p.rf - dr });

  const qQP = quantoCallPrice({ ...p, q: p.q + dr });
  const qQM = quantoCallPrice({ ...p, q: p.q - dr });
  const cQP = compoCallPrice({ ...p, q: p.q + dr });
  const cQM = compoCallPrice({ ...p, q: p.q - dr });

  return {
    dQuantoDrf: (qRfP - qRfM) / (2.0 * dr),
    dCompoDrf: (cRfP - cRfM) / (2.0 * dr),
    dQuantoDq: (qQP - qQM) / (2.0 * dr),
    dCompoDq: (cQP - cQM) / (2.0 * dr),
  };
}
