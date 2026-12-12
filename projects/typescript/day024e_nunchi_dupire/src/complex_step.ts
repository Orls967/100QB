// Allocation-free complex-step differentiation (h = 1e-30) using preallocated Float64Array slots.
// Used for A3 (d_T w via complex T + ih) and A10 (-e^{-k} d_k c via complex k + ih).

import { normCdf, normPdf } from './special.js';
import { SurfaceParams } from './ssvi_ts.js';

export const COMPLEX_STEP_H = 1e-30;

// Scratch layout: [re0, im0, re1, im1, ...]
export class ComplexWorkspace {
  readonly buf = new Float64Array(32);

  // Precompute complex theta(T + ih) -> slots 0..1, phi(theta_c) -> slots 2..3.
  prepareTimeStep(s: SurfaceParams, T: number): void {
    const h = COMPLEX_STEP_H;
    const expK = Math.exp(-s.kappa * T);
    const eRe = expK * Math.cos(-s.kappa * h);
    const eIm = expK * Math.sin(-s.kappa * h);
    const diff = s.v0 - s.vinf;
    const invK = 1.0 / s.kappa;

    const thRe = s.vinf * T + diff * (1.0 - eRe) * invK;
    const thIm = s.vinf * h + diff * (-eIm) * invK;

    // phi_c = eta * exp(-gamma * log(th_c))
    let phiRe = s.eta;
    let phiIm = 0.0;
    if (s.gamma !== 0.0) {
      const lnMod = 0.5 * Math.log(thRe * thRe + thIm * thIm);
      const arg = Math.atan2(thIm, thRe);
      const mag = s.eta * Math.exp(-s.gamma * lnMod);
      phiRe = mag * Math.cos(-s.gamma * arg);
      phiIm = mag * Math.sin(-s.gamma * arg);
    }

    const b = this.buf;
    b[0] = thRe;
    b[1] = thIm;
    b[2] = phiRe;
    b[3] = phiIm;
  }

  // Evaluate Im[w(k, T + ih)] / h using slots 0..3 prepared by prepareTimeStep.
  evalDTwComplexStep(rho: number, k: number): number {
    const b = this.buf;
    const thRe = b[0];
    const thIm = b[1];
    const phiRe = b[2];
    const phiIm = b[3];

    const zRe = phiRe * k;
    const zIm = phiIm * k;
    const zpRe = zRe + rho;
    const zpIm = zIm;
    const oneMinusR2 = 1.0 - rho * rho;

    const radRe = zpRe * zpRe - zpIm * zpIm + oneMinusR2;
    const radIm = 2.0 * zpRe * zpIm;
    const rMod = Math.hypot(radRe, radIm);
    const sqrtRe = Math.sqrt(0.5 * (rMod + radRe));
    const sqrtIm = radIm / (2.0 * sqrtRe);

    const brRe = 1.0 + rho * zRe + sqrtRe;
    const brIm = rho * zIm + sqrtIm;
    const wIm = 0.5 * (thRe * brIm + thIm * brRe);
    return wIm / COMPLEX_STEP_H;
  }

  // Evaluate -e^{-k} * Im[c(k + ih, w(k + ih, T))] / h for A10 (survival D(k)).
  evalSurvivalComplexStep(theta: number, phi: number, rho: number, k: number): number {
    const h = COMPLEX_STEP_H;
    const oneMinusR2 = 1.0 - rho * rho;

    // z_c = phi * (k + ih)
    const zRe = phi * k;
    const zIm = phi * h;
    const zpRe = zRe + rho;
    const zpIm = zIm;

    const radRe = zpRe * zpRe - zpIm * zpIm + oneMinusR2;
    const radIm = 2.0 * zpRe * zpIm;
    const rMod = Math.hypot(radRe, radIm);
    const RRe = Math.sqrt(0.5 * (rMod + radRe));
    const RIm = radIm / (2.0 * RRe);

    const wRe = 0.5 * theta * (1.0 + rho * zRe + RRe);
    const wIm = 0.5 * theta * (rho * zIm + RIm);

    const swRe = Math.sqrt(wRe);
    const swIm = wIm / (2.0 * swRe);

    // (k + ih) / (swRe + i*swIm)
    const invSw2 = 1.0 / (swRe * swRe + swIm * swIm);
    const qRe = (k * swRe + h * swIm) * invSw2;
    const qIm = (h * swRe - k * swIm) * invSw2;

    const dpRe = -qRe + 0.5 * swRe;
    const dpIm = -qIm + 0.5 * swIm;
    const dmRe = dpRe - swRe;
    const dmIm = dpIm - swIm;

    // Complex N(x + iy) for infinitesimal y = O(1e-30): N(x) + i * phi(x) * y
    const ndpIm = normPdf(dpRe) * dpIm;
    const ndmRe = normCdf(dmRe);
    const ndmIm = normPdf(dmRe) * dmIm;

    // e^{k + ih} = e^k * (1 + i*h) to O(h^2)
    const ek = Math.exp(k);
    const cIm = ndpIm - (ek * ndmIm + ek * h * ndmRe);
    return -(cIm / (ek * h));
  }
}
