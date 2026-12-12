// Normalized Black call and put (forward F = 1, r = 0) and independent lognormal
// payoff Simpson quadrature (A7).

import { INV_SQRT_2PI, normCdf } from './special.js';

export function blackCallNorm(k: number, w: number): number {
  if (w <= 0.0) {
    const diff = 1.0 - Math.exp(k);
    return diff > 0.0 ? diff : 0.0;
  }
  const sw = Math.sqrt(w);
  const dp = -k / sw + 0.5 * sw;
  const dm = dp - sw;
  const ndp = normCdf(dp);
  const ndm = normCdf(dm);
  if (ndm === 0.0) return ndp;
  const c = ndp - Math.exp(k) * ndm;
  return c > 0.0 ? c : 0.0;
}

export function blackPutNorm(k: number, w: number): number {
  if (w <= 0.0) {
    const diff = Math.exp(k) - 1.0;
    return diff > 0.0 ? diff : 0.0;
  }
  const sw = Math.sqrt(w);
  const dp = -k / sw + 0.5 * sw;
  const dm = dp - sw;
  const nmdm = normCdf(-dm);
  const nmdp = normCdf(-dp);
  if (nmdm === 0.0) return 0.0;
  const p = Math.exp(k) * nmdm - nmdp;
  return p > 0.0 ? p : 0.0;
}

export function blackCallQuadSimpson(k: number, w: number, nIntervals: number): number {
  if (w <= 0.0) return blackCallNorm(k, w);
  let n = nIntervals < 2 ? 2 : nIntervals;
  if ((n & 1) !== 0) n++;
  const sw = Math.sqrt(w);
  const z0 = k / sw + 0.5 * sw; // -d_-
  if (z0 > sw + 38.0) return 0.0;
  const zLo = z0 > -12.0 ? z0 : -12.0;
  const zHi = (zLo > sw ? zLo : sw) + 12.0;
  const h = (zHi - zLo) / n;

  const evalF = (z: number): number => {
    const u = z - sw;
    return Math.exp(-0.5 * u * u) - Math.exp(k - 0.5 * z * z);
  };

  let sumOdd = 0.0;
  let sumEven = 0.0;
  for (let i = 1; i < n; i++) {
    const v = evalF(zLo + h * i);
    if ((i & 1) !== 0) sumOdd += v;
    else sumEven += v;
  }
  const integral = (evalF(zLo) + evalF(zHi) + 4.0 * sumOdd + 2.0 * sumEven) * (h / 3.0) * INV_SQRT_2PI;
  return integral > 0.0 ? integral : 0.0;
}
