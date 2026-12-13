// Special mathematical functions for day024f (Onggi):
// - Cody rational erfc, normal PDF/CDF, Acklam+Halley inverse normal CDF,
// - exact IEEE-754 binary64 ulp(x) via DataView.

const INV_SQRT_2PI = 0.39894228040143267794;
const INV_SQRT_2 = 0.70710678118654752440;

const ERFC_A = [
  3.16112374387056560e00, 1.13864154151050156e02, 3.77485237685302021e02,
  3.20937758913846947e03, 1.85777706184603153e-1,
];
const ERFC_B = [
  2.36012909523441209e01, 2.44024637934444173e02, 1.28261652607737228e03,
  2.84423683343917062e03,
];
const ERFC_C = [
  5.64188496988670089e-1, 8.88314979438837594e00, 6.61191906371416295e01,
  2.98635138197400131e02, 8.81952221241769090e02, 1.71204761263407058e03,
  2.05107837782607147e03, 1.23033935479799725e03, 2.15311535474403846e-8,
];
const ERFC_D = [
  1.57449261107098347e01, 1.17693950891312499e02, 5.37181101862009858e02,
  1.62138957456669019e03, 3.29079923573345963e03, 4.36261909014324716e03,
  3.43936767414372164e03, 1.23033935480374942e03,
];
const ERFC_P = [
  3.05326634961232344e-1, 3.60344899949804439e-1, 1.25781726111229246e-1,
  1.60837851487422766e-2, 6.58749161529837803e-4, 1.63153871373020978e-2,
];
const ERFC_Q = [
  2.56852019228982242e00, 1.87295284992346047e00, 5.27905102951428412e-1,
  6.05183413124413191e-2, 2.33520497626869185e-3,
];

const ACKLAM_A = [
  -3.969683028665376e01, 2.209460984245205e02, -2.759285104469687e02,
  1.383577518672690e02, -3.066479806614716e01, 2.506628277459239e00,
];
const ACKLAM_B = [
  -5.447609879822406e01, 1.615858368580409e02, -1.556989798598866e02,
  6.680131188771972e01, -1.328068155288572e01,
];
const ACKLAM_C = [
  -7.784894002430293e-03, -3.223964580411365e-01, -2.400758277161838e00,
  -2.549732539343734e00, 4.374664141464968e00, 2.938163982698783e00,
];
const ACKLAM_D = [
  7.784695709041462e-03, 3.224671290700398e-01, 2.445134137142996e00,
  3.754408661907416e00,
];

export function erfcCody(x: number): number {
  const ax = Math.abs(x);
  let res = 0.0;
  if (ax <= 0.46875) {
    const ysq = ax * ax;
    let xnum = ERFC_A[4] * ysq;
    let xden = ysq;
    for (let i = 0; i < 3; i++) {
      xnum = (xnum + ERFC_A[i]) * ysq;
      xden = (xden + ERFC_B[i]) * ysq;
    }
    const erfVal = (ax * (xnum + ERFC_A[3])) / (xden + ERFC_B[3]);
    return x < 0.0 ? 1.0 + erfVal : 1.0 - erfVal;
  } else if (ax <= 4.0) {
    let xnum = ERFC_C[8] * ax;
    let xden = ax;
    for (let i = 0; i < 7; i++) {
      xnum = (xnum + ERFC_C[i]) * ax;
      xden = (xden + ERFC_D[i]) * ax;
    }
    res = (xnum + ERFC_C[7]) / (xden + ERFC_D[7]);
    const ysq = Math.floor(ax * 16.0) / 16.0;
    const del = (ax - ysq) * (ax + ysq);
    res = Math.exp(-ysq * ysq) * Math.exp(-del) * res;
  } else if (ax < 26.543) {
    const ysq = 1.0 / (ax * ax);
    let xnum = ERFC_P[5] * ysq;
    let xden = ysq;
    for (let i = 0; i < 4; i++) {
      xnum = (xnum + ERFC_P[i]) * ysq;
      xden = (xden + ERFC_Q[i]) * ysq;
    }
    res = (ysq * (xnum + ERFC_P[4])) / (xden + ERFC_Q[4]);
    res = (0.56418958354775628695 - res) / ax;
    const ysq2 = Math.floor(ax * 16.0) / 16.0;
    const del = (ax - ysq2) * (ax + ysq2);
    res = Math.exp(-ysq2 * ysq2) * Math.exp(-del) * res;
  } else {
    res = 0.0;
  }
  return x < 0.0 ? 2.0 - res : res;
}

export function normPdf(x: number): number {
  return INV_SQRT_2PI * Math.exp(-0.5 * x * x);
}

export function normCdf(x: number): number {
  return 0.5 * erfcCody(-x * INV_SQRT_2);
}

export function invNormCdf(p: number): number {
  if (!(p > 0.0 && p < 1.0)) {
    throw new RangeError(`invNormCdf probability out of (0,1): ${p}`);
  }
  const pLow = 0.02425;
  const pHigh = 1.0 - pLow;
  let x = 0.0;
  if (p < pLow) {
    const q = Math.sqrt(-2.0 * Math.log(p));
    x =
      (((((ACKLAM_C[0] * q + ACKLAM_C[1]) * q + ACKLAM_C[2]) * q + ACKLAM_C[3]) * q + ACKLAM_C[4]) * q + ACKLAM_C[5]) /
      ((((ACKLAM_D[0] * q + ACKLAM_D[1]) * q + ACKLAM_D[2]) * q + ACKLAM_D[3]) * q + 1.0);
  } else if (p <= pHigh) {
    const q = p - 0.5;
    const r = q * q;
    x =
      ((((((ACKLAM_A[0] * r + ACKLAM_A[1]) * r + ACKLAM_A[2]) * r + ACKLAM_A[3]) * r + ACKLAM_A[4]) * r + ACKLAM_A[5]) * q) /
      (((((ACKLAM_B[0] * r + ACKLAM_B[1]) * r + ACKLAM_B[2]) * r + ACKLAM_B[3]) * r + ACKLAM_B[4]) * r + 1.0);
  } else {
    const q = Math.sqrt(-2.0 * Math.log(1.0 - p));
    x =
      -(((((ACKLAM_C[0] * q + ACKLAM_C[1]) * q + ACKLAM_C[2]) * q + ACKLAM_C[3]) * q + ACKLAM_C[4]) * q + ACKLAM_C[5]) /
      ((((ACKLAM_D[0] * q + ACKLAM_D[1]) * q + ACKLAM_D[2]) * q + ACKLAM_D[3]) * q + 1.0);
  }
  // 2 Halley refinement steps to full IEEE-754 double precision.
  for (let it = 0; it < 2; it++) {
    const e = normCdf(x) - p;
    const u = e / normPdf(x);
    x -= u / (1.0 + 0.5 * x * u);
  }
  return x;
}

const ulpBuf = new ArrayBuffer(8);
const ulpView = new DataView(ulpBuf);

// Exact IEEE-754 binary64 unit-in-the-last-place ulp(|x|) for positive finite x.
export function ulpDouble(x: number): number {
  const ax = Math.abs(x);
  if (!Number.isFinite(ax) || ax === 0.0) return Number.MIN_VALUE;
  ulpView.setFloat64(0, ax, false);
  const hi = ulpView.getUint32(0, false);
  const lo = ulpView.getUint32(4, false);
  const nextLo = (lo + 1) >>> 0;
  const nextHi = nextLo === 0 ? (hi + 1) >>> 0 : hi;
  ulpView.setUint32(0, nextHi, false);
  ulpView.setUint32(4, nextLo, false);
  return ulpView.getFloat64(0, false) - ax;
}
