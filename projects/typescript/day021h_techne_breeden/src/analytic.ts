// Closed-form Black-Scholes & Mixture Lognormal models + independent Simpson quadrature.

export type ModelType = "LOGNORMAL" | "MIX_LN";

const INV_SQRT2 = 1.0 / Math.sqrt(2.0);
const INV_SQRT2PI = 1.0 / Math.sqrt(2.0 * Math.PI);

// Machine-precision (~1e-16) erfc via Taylor series (|x| < 2.5) and continued fraction (|x| >= 2.5).
function erfcExact(x: number): number {
  const ax = Math.abs(x);
  if (ax > 26.0) return x >= 0 ? 0.0 : 2.0;
  const invSqrtPi = 0.56418958354775628694807945156077;
  let res: number;
  if (ax < 2.5) {
    let term = ax;
    let sum = term;
    const x2 = ax * ax;
    for (let k = 1; k <= 45; k++) {
      term *= (2.0 * x2) / (2.0 * k + 1.0);
      sum += term;
      if (term < 1e-17 * sum) break;
    }
    const erfVal = 2.0 * invSqrtPi * Math.exp(-x2) * sum;
    res = 1.0 - erfVal;
  } else {
    let cf = 0.0;
    for (let k = 30; k >= 1; k--) {
      cf = (0.5 * k) / (ax + cf);
    }
    res = (invSqrtPi * Math.exp(-ax * ax)) / (ax + cf);
  }
  return x >= 0 ? res : 2.0 - res;
}

export function normCDF(x: number): number {
  return 0.5 * erfcExact(-x * INV_SQRT2);
}

export function normPDF(x: number): number {
  return INV_SQRT2PI * Math.exp(-0.5 * x * x);
}

export function bsCall(S0: number, K: number, r: number, sigma: number, T: number): number {
  if (K <= 0) return S0;
  const sqrtT = Math.sqrt(T);
  const sigSqrtT = sigma * sqrtT;
  const d1 = (Math.log(S0 / K) + (r + 0.5 * sigma * sigma) * T) / sigSqrtT;
  const d2 = d1 - sigSqrtT;
  return S0 * normCDF(d1) - K * Math.exp(-r * T) * normCDF(d2);
}

export function lognormalDensity(K: number, S0: number, r: number, sigma: number, T: number): number {
  if (K <= 0) return 0.0;
  const muT = Math.log(S0) + (r - 0.5 * sigma * sigma) * T;
  const sigSqrtT = sigma * Math.sqrt(T);
  const z = (Math.log(K) - muT) / sigSqrtT;
  return Math.exp(-0.5 * z * z) / (K * sigSqrtT * Math.sqrt(2.0 * Math.PI));
}

export function modelCall(model: ModelType, K: number, S0: number, r: number, T: number): number {
  if (model === "LOGNORMAL") {
    return bsCall(S0, K, r, 0.20, T);
  }
  const w = 0.6;
  return w * bsCall(S0, K, r, 0.15, T) + (1.0 - w) * bsCall(S0, K, r, 0.35, T);
}

export function modelDensity(model: ModelType, K: number, S0: number, r: number, T: number): number {
  if (model === "LOGNORMAL") {
    return lognormalDensity(K, S0, r, 0.20, T);
  }
  const w = 0.6;
  return w * lognormalDensity(K, S0, r, 0.15, T) + (1.0 - w) * lognormalDensity(K, S0, r, 0.35, T);
}

export function reconstructCallFromDensity(
  model: ModelType,
  KTarget: number,
  S0: number,
  r: number,
  T: number,
  kMax = 600.0,
  nSub = 4000
): number {
  const n = nSub % 2 === 0 ? nSub : nSub + 1;
  const h = (kMax - KTarget) / n;
  let sum = 0.0;
  for (let i = 0; i <= n; i++) {
    const x = KTarget + i * h;
    const w = i === 0 || i === n ? 1.0 : i % 2 === 1 ? 4.0 : 2.0;
    sum += w * (x - KTarget) * modelDensity(model, x, S0, r, T);
  }
  return Math.exp(-r * T) * (h / 3.0) * sum;
}

export function integrateMoments(
  model: ModelType,
  S0: number,
  r: number,
  T: number,
  kMin = 1.0,
  kMax = 600.0,
  nSub = 4000
): { mass: number; forward: number; variance: number } {
  const n = nSub % 2 === 0 ? nSub : nSub + 1;
  const h = (kMax - kMin) / n;
  let m0 = 0.0;
  let m1 = 0.0;
  let m2 = 0.0;
  for (let i = 0; i <= n; i++) {
    const x = kMin + i * h;
    const w = i === 0 || i === n ? 1.0 : i % 2 === 1 ? 4.0 : 2.0;
    const q = modelDensity(model, x, S0, r, T);
    m0 += w * q;
    m1 += w * x * q;
    m2 += w * x * x * q;
  }
  const scale = h / 3.0;
  const mass = scale * m0;
  const forward = scale * m1;
  const variance = scale * m2 - forward * forward;
  return { mass, forward, variance };
}
