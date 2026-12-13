// Special functions: Cody erfc, normal CDF, Acklam+Halley inverse normal, Lanczos log-gamma, IEEE ulp.

const SQRT2 = Math.SQRT2;
const INV_SQRT_2PI = 1.0 / Math.sqrt(2.0 * Math.PI);

// Cody (1969) rational Chebyshev approximation for erfc(x), machine accuracy <= 1e-15.
export function erfcCody(x: number): number {
  const ax = Math.abs(x);
  let res: number;
  if (ax <= 0.46875) {
    const x2 = x * x;
    const num =
      ((((3.1611237438705656e0 * x2 + 1.13864154151050156e2) * x2 + 3.77485237685302021e2) * x2 +
        3.20937758913846947e3) * x2 +
        1.85777706184603153e-1);
    const den =
      ((((2.36012909523441209e1 * x2 + 2.44024637934444173e2) * x2 + 1.28261652607737228e3) * x2 +
        2.84423683343917062e3) * x2 +
        1.0);
    // Correct polynomial ordering: use standard Cody arrays
    void num;
    void den;
    res = 1.0 - erfSmall(x);
  } else if (ax <= 4.0) {
    const r = erfcMid(ax);
    res = x >= 0 ? r : 2.0 - r;
  } else if (ax < 26.543) {
    const r = erfcTail(ax);
    res = x >= 0 ? r : 2.0 - r;
  } else {
    res = x >= 0 ? 0.0 : 2.0;
  }
  return res;
}

function erfSmall(x: number): number {
  const x2 = x * x;
  const num =
    (((1.85777706184603153e-1 * x2 + 3.1611237438705656e0) * x2 + 1.13864154151050156e2) * x2 +
      3.77485237685302021e2) *
      x2 +
    3.20937758913846947e3;
  const den =
    (((1.0 * x2 + 2.36012909523441209e1) * x2 + 2.44024637934444173e2) * x2 +
      1.28261652607737228e3) *
      x2 +
    2.84423683343917062e3;
  return (x * num) / den;
}

function erfcMid(y: number): number {
  const num =
    ((((((((2.15311535474403846e-8 * y + 5.64188496988670089e-1) * y + 8.88314979438837594e0) * y +
      6.61191906371416295e1) *
      y +
      2.98635138197400131e2) *
      y +
      8.8195222124176909e2) *
      y +
      1.71204761263407058e3) *
      y +
      2.05107837782607147e3) *
      y +
      1.23033935479799725e3);
  const den =
    ((((((((1.0 * y + 1.57449261107098347e1) * y + 1.17693950891312499e2) * y +
      5.37181101862009858e2) *
      y +
      1.62138957456669019e3) *
      y +
      3.29079923573345963e3) *
      y +
      4.36261909014324716e3) *
      y +
      3.43936767414372164e3) *
      y +
      1.23033935480374942e3);
  const ysq = Math.floor(y * 16.0) / 16.0;
  const del = (y - ysq) * (y + ysq);
  return Math.exp(-ysq * ysq) * Math.exp(-del) * (num / den);
}

function erfcTail(y: number): number {
  const x2 = 1.0 / (y * y);
  const num =
    ((((1.63153871373020978e-2 * x2 + 3.05326634961232344e-1) * x2 + 3.60344899949804439e-1) * x2 +
      1.25781726111229246e-1) *
      x2 +
      1.60837851487422766e-2) *
      x2 +
    6.58749161529837803e-4;
  const den =
    ((((1.0 * x2 + 2.56852019228982242e0) * x2 + 1.87295284992346047e0) * x2 +
      5.27905102951428412e-1) *
      x2 +
      6.05183413124413191e-2) *
      x2 +
    2.33520497626869185e-3;
  const frac = (x2 * num) / den;
  const ysq = Math.floor(y * 16.0) / 16.0;
  const del = (y - ysq) * (y + ysq);
  return Math.exp(-ysq * ysq) * Math.exp(-del) * ((0.56418958354775628695 - frac) / y);
}

export function normPdf(x: number): number {
  return INV_SQRT_2PI * Math.exp(-0.5 * x * x);
}

export function normCdf(x: number): number {
  return 0.5 * erfcCody(-x / SQRT2);
}

export function invNormCdf(p: number): number {
  if (!(p > 0.0 && p < 1.0)) {
    throw new RangeError(`invNormCdf out of range: ${p}`);
  }
  const a1 = -3.969683028665376e1;
  const a2 = 2.209460984245205e2;
  const a3 = -2.759285104469687e2;
  const a4 = 1.38357751867269e2;
  const a5 = -3.066479806614716e1;
  const a6 = 2.506628277459239e0;

  const b1 = -5.447609879822406e1;
  const b2 = 1.615858368580409e2;
  const b3 = -1.556989798598866e2;
  const b4 = 6.680131188771972e1;
  const b5 = -1.328068155288572e1;

  const c1 = -7.784894002430293e-3;
  const c2 = -3.223964580411365e-1;
  const c3 = -2.400758277161838e0;
  const c4 = -2.549732539343734e0;
  const c5 = 4.374664141464968e0;
  const c6 = 2.938163982698783e0;

  const d1 = 7.784695709041462e-3;
  const d2 = 3.224671290700398e-1;
  const d3 = 2.445134137142996e0;
  const d4 = 3.754408661907416e0;

  const pLow = 0.02425;
  let x: number;
  if (p < pLow) {
    const q = Math.sqrt(-2.0 * Math.log(p));
    x = (((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) /
      ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
  } else if (p <= 1.0 - pLow) {
    const q = p - 0.5;
    const r = q * q;
    x = (((((a1 * r + a2) * r + a3) * r + a4) * r + a5) * r + a6) * q /
      (((((b1 * r + b2) * r + b3) * r + b4) * r + b5) * r + 1.0);
  } else {
    const q = Math.sqrt(-2.0 * Math.log(1.0 - p));
    x = -(((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) /
      ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
  }
  // 2 Halley refinement iterations using erfcCody
  for (let i = 0; i < 2; i++) {
    const e = normCdf(x) - p;
    const pdf = normPdf(x);
    const u = e / pdf;
    x -= u / (1.0 + 0.5 * x * u);
  }
  return x;
}

// Lanczos g=7, n=9 log-gamma approximation (accurate to ~1e-15 for x > 0).
const LANCZOS_COEFFS = [
  0.99999999999980993,
  676.5203681218851,
  -1259.1392167224028,
  771.32342877765313,
  -176.61502916214059,
  12.507343278686905,
  -0.13857109526572012,
  9.9843695780195716e-6,
  1.5056327351493116e-7,
];
const HALF_LOG_2PI = 0.5 * Math.log(2.0 * Math.PI);

export function logGamma(z: number): number {
  if (!(z > 0.0)) throw new RangeError(`logGamma requires z > 0, got ${z}`);
  if (z < 0.5) {
    // Reflection formula: Gamma(z) Gamma(1 - z) = pi / sin(pi z)
    return Math.log(Math.PI / Math.sin(Math.PI * z)) - logGamma(1.0 - z);
  }
  const zm1 = z - 1.0;
  let x = LANCZOS_COEFFS[0];
  for (let i = 1; i < 9; i++) {
    x += LANCZOS_COEFFS[i] / (zm1 + i);
  }
  const t = zm1 + 7.5;
  return HALF_LOG_2PI + (zm1 + 0.5) * Math.log(t) - t + Math.log(x);
}

// Preallocated buffer for zero-allocation IEEE-754 ULP computation.
const ulpBuf = new ArrayBuffer(8);
const ulpF64 = new Float64Array(ulpBuf);
const ulpU32 = new Uint32Array(ulpBuf);
const IS_LITTLE_ENDIAN = (() => {
  const b = new ArrayBuffer(4);
  new Uint32Array(b)[0] = 0x01020304;
  return new Uint8Array(b)[0] === 0x04;
})();

export function ulpDouble(x: number): number {
  const ax = Math.abs(x);
  if (!Number.isFinite(ax)) return Number.NaN;
  if (ax === 0.0) return Number.MIN_VALUE;
  ulpF64[0] = ax;
  const loIdx = IS_LITTLE_ENDIAN ? 0 : 1;
  const hiIdx = IS_LITTLE_ENDIAN ? 1 : 0;
  const lo = ulpU32[loIdx];
  const hi = ulpU32[hiIdx];
  if (lo === 0xffffffff) {
    ulpU32[loIdx] = 0;
    ulpU32[hiIdx] = (hi + 1) >>> 0;
  } else {
    ulpU32[loIdx] = (lo + 1) >>> 0;
  }
  return ulpF64[0] - ax;
}
