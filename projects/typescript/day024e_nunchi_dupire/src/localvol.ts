// Gatheral local variance in total-variance form and equivalent Dupire price-derivative form
// (via closed-form Black Greeks chain rule through w(k, T)).

import { normPdf } from './special.js';
import { SurfaceParams, evalDurrlemanG, phiOf, thetaOf, thetaPrimeOf } from './ssvi_ts.js';

export function evalLocalVolVarianceForm(s: SurfaceParams, k: number, T: number): number {
  const th = thetaOf(s.v0, s.vinf, s.kappa, T);
  const thp = thetaPrimeOf(s.v0, s.vinf, s.kappa, T);
  const phi = phiOf(s.eta, s.gamma, th);
  const z = phi * k;
  const zp = z + s.rho;
  const oneMinusR2 = 1.0 - s.rho * s.rho;
  const R = Math.sqrt(zp * zp + oneMinusR2);
  const invR = 1.0 / R;
  const w = 0.5 * th * (1.0 + s.rho * z + R);
  const ratio = s.rho + zp * invR;
  const w1 = 0.5 * th * phi * ratio;
  const w2 = 0.5 * th * phi * phi * oneMinusR2 * (invR * invR * invR);
  const g = evalDurrlemanG(k, w, w1, w2);
  const dth = w / th - 0.5 * s.gamma * phi * k * ratio;
  return (thp * dth) / g;
}

// Compute v_price = 2 * d_T c / (d_kk c - d_k c) using closed-form Black Greeks chain rule:
//   d_T c = c_w * d_T w
//   d_kk c - d_k c = (c_kk - c_k) + (2*c_kw - c_w)*w' + c_ww*(w')^2 + c_w*w''
// For |d_-| <= 35 uses exact unscaled e^k * phi(d_-); for |d_-| > 35 factors out the common
// positive Gaussian tail weight to prevent 0/0 IEEE-754 underflow while keeping all five
// Black Greeks separate.
export function evalLocalVolPriceFormFromRow(
  theta: number,
  thetaPrime: number,
  phi: number,
  rho: number,
  gamma: number,
  k: number,
): { vPrice: number; vVar: number; g: number } {
  const z = phi * k;
  const zp = z + rho;
  const oneMinusR2 = 1.0 - rho * rho;
  const R = Math.sqrt(zp * zp + oneMinusR2);
  const invR = 1.0 / R;
  const w = 0.5 * theta * (1.0 + rho * z + R);
  const ratio = rho + zp * invR;
  const w1 = 0.5 * theta * phi * ratio;
  const w2 = 0.5 * theta * phi * phi * oneMinusR2 * (invR * invR * invR);
  const g = evalDurrlemanG(k, w, w1, w2);
  const dTw = thetaPrime * (w / theta - 0.5 * gamma * phi * k * ratio);
  const vVar = dTw / g;

  const sw = Math.sqrt(w);
  const dm = -k / sw - 0.5 * sw;
  const dp = dm + sw;
  const fac = Math.abs(dm) <= 35.0 ? Math.exp(k) * normPdf(dm) : 1.0;

  const cW = (0.5 * fac) / sw;
  const cKKMinusCK = fac / sw;
  const cKW = (0.5 * fac * dp) / w;
  const cWW = (0.25 * fac * (dp * dm - 1.0)) / (w * sw);

  const dTc = cW * dTw;
  const denom = cKKMinusCK + (2.0 * cKW - cW) * w1 + cWW * w1 * w1 + cW * w2;
  const vPrice = (2.0 * dTc) / denom;
  return { vPrice, vVar, g };
}
