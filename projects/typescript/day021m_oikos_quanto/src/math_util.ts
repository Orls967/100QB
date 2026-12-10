const INV_SQRT_2 = 0.7071067811865475244;
const INV_SQRT_2PI = 0.39894228040143267794;

/**
 * Machine-precision (~1e-15) erfc(x) via Cody (1969) rational Chebyshev approximation.
 */
export function erfc(x: number): number {
  const ax = Math.abs(x);
  let res = 0.0;

  if (ax <= 0.46875) {
    const a = [
      3.1611237438705656,
      1.13864154151050156e2,
      3.77485237685302021e2,
      3.20937758913846947e3,
      1.85777706184603153e-1,
    ];
    const b = [
      2.36012909523441209e1,
      2.44024637934444173e2,
      1.28261652607737228e3,
      2.84423683343917062e3,
    ];
    const ysq = ax * ax;
    let xnum = a[4] * ysq;
    let xden = ysq;
    for (let i = 0; i < 3; i++) {
      xnum = (xnum + a[i]) * ysq;
      xden = (xden + b[i]) * ysq;
    }
    const erfVal = (ax * (xnum + a[3])) / (xden + b[3]);
    res = 1.0 - erfVal;
  } else if (ax <= 4.0) {
    const c = [
      5.64188496988670089e-1,
      8.88314979438837594,
      6.61191906371416295e1,
      2.98635138197400131e2,
      8.8195222124176909e2,
      1.71204761263407058e3,
      2.05107837782607147e3,
      1.23033935479799725e3,
      2.15311535474403846e-8,
    ];
    const d = [
      1.57449261107098347e1,
      1.17693950891312499e2,
      5.37181101862009858e2,
      1.62138957456669019e3,
      3.29079923573345963e3,
      4.36261909014324716e3,
      3.43936767414372164e3,
      1.23033935480374942e3,
    ];
    let xnum = c[8] * ax;
    let xden = ax;
    for (let i = 0; i < 7; i++) {
      xnum = (xnum + c[i]) * ax;
      xden = (xden + d[i]) * ax;
    }
    res = ((xnum + c[7]) / (xden + d[7])) * Math.exp(-ax * ax);
  } else if (ax < 26.5) {
    const p = [
      3.05326634961232344e-1,
      3.60344899949804439e-1,
      1.25781726111229246e-1,
      1.60837851487422766e-2,
      6.58749161529837803e-4,
      1.63153871373020978e-2,
    ];
    const q = [
      2.56852019228982242,
      1.87295284992346047,
      5.27905102951428412e-1,
      6.05183413124413191e-2,
      2.33520497626869185e-3,
    ];
    const ysq = 1.0 / (ax * ax);
    let xnum = p[5] * ysq;
    let xden = ysq;
    for (let i = 0; i < 4; i++) {
      xnum = (xnum + p[i]) * ysq;
      xden = (xden + q[i]) * ysq;
    }
    res =
      ((ysq * (xnum + p[4])) / (xden + q[4])) ;
    res = (INV_SQRT_2PI * Math.sqrt(2.0) / 2.0) / ax - res / ax;
    res *= Math.exp(-ax * ax);
  } else {
    res = 0.0;
  }

  return x < 0.0 ? 2.0 - res : res;
}

export function erf(x: number): number {
  return 1.0 - erfc(x);
}

export function normPdf(x: number): number {
  return INV_SQRT_2PI * Math.exp(-0.5 * x * x);
}

export function normCdf(x: number): number {
  return 0.5 * erfc(-x * INV_SQRT_2);
}

export function invNormCdf(p: number): number {
  if (p <= 0.0) return -Infinity;
  if (p >= 1.0) return Infinity;
  if (p === 0.5) return 0.0;

  const a = [
    -3.969683028665376e1,
    2.209460984245205e2,
    -2.759285104469687e2,
    1.38357751867269e2,
    -3.066479806614716e1,
    2.506628277459239,
  ];
  const b = [
    -5.447609879822406e1,
    1.615858368580409e2,
    -1.556989798598866e2,
    6.680131188771972e1,
    -1.328068155288572e1,
  ];
  const c = [
    -7.784894002430293e-3,
    -3.223964580411365e-1,
    -2.400758277161838,
    -2.549732539343734,
    4.374664141464968,
    2.938163982698783,
  ];
  const d = [
    7.784695709041462e-3,
    3.224671290700398e-1,
    2.445134137142996,
    3.754408661907416,
  ];

  const pLow = 0.02425;
  const pHigh = 1.0 - pLow;
  let x = 0.0;
  if (p < pLow) {
    const q = Math.sqrt(-2.0 * Math.log(p));
    x =
      (((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) /
      ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1.0);
  } else if (p <= pHigh) {
    const q = p - 0.5;
    const r = q * q;
    x =
      ((((((a[0] * r + a[1]) * r + a[2]) * r + a[3]) * r + a[4]) * r + a[5]) * q) /
      (((((b[0] * r + b[1]) * r + b[2]) * r + b[3]) * r + b[4]) * r + 1.0);
  } else {
    const q = Math.sqrt(-2.0 * Math.log(1.0 - p));
    x =
      -(((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) /
      ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1.0);
  }

  // One Halley refinement step
  const err = normCdf(x) - p;
  const pdf = normPdf(x);
  if (pdf > 1e-16) {
    const u = err / pdf;
    x -= u / (1.0 + 0.5 * x * u);
  }
  return x;
}

export function mean(arr: Float64Array | number[]): number {
  if (arr.length === 0) return 0.0;
  let sum = 0.0;
  for (let i = 0; i < arr.length; i++) sum += arr[i];
  return sum / arr.length;
}

export function stdDev(arr: Float64Array | number[]): number {
  const n = arr.length;
  if (n < 2) return 0.0;
  const mu = mean(arr);
  let sq = 0.0;
  for (let i = 0; i < n; i++) {
    const d = arr[i] - mu;
    sq += d * d;
  }
  return Math.sqrt(sq / (n - 1));
}

export function se(arr: Float64Array | number[]): number {
  if (arr.length === 0) return 0.0;
  return stdDev(arr) / Math.sqrt(arr.length);
}

export interface StatTest {
  meanDiff: number;
  se: number;
  tStat: number;
  cohenD: number;
}

export function oneSampleTTest(arr: Float64Array | number[], mu0 = 0.0): StatTest {
  const n = arr.length;
  if (n < 2) return { meanDiff: 0.0, se: 0.0, tStat: 0.0, cohenD: 0.0 };
  let sum = 0.0;
  for (let i = 0; i < n; i++) sum += arr[i] - mu0;
  const mu = sum / n;
  let sq = 0.0;
  for (let i = 0; i < n; i++) {
    const d = arr[i] - mu0 - mu;
    sq += d * d;
  }
  const sd = Math.sqrt(sq / (n - 1));
  const seVal = sd / Math.sqrt(n);
  return {
    meanDiff: mu,
    se: seVal,
    tStat: seVal > 0.0 ? mu / seVal : 0.0,
    cohenD: sd > 0.0 ? mu / sd : 0.0,
  };
}

export function pairedTTest(a: Float64Array | number[], b: Float64Array | number[]): StatTest {
  const n = Math.min(a.length, b.length);
  const diff = new Float64Array(n);
  for (let i = 0; i < n; i++) diff[i] = a[i] - b[i];
  return oneSampleTTest(diff, 0.0);
}

export function twoSampleTTest(a: Float64Array | number[], b: Float64Array | number[]): StatTest {
  const m1 = mean(a);
  const m2 = mean(b);
  const s1 = stdDev(a);
  const s2 = stdDev(b);
  const seVal = Math.sqrt((s1 * s1) / a.length + (s2 * s2) / b.length);
  const pooledSd = Math.sqrt(0.5 * (s1 * s1 + s2 * s2));
  const diff = m1 - m2;
  return {
    meanDiff: diff,
    se: seVal,
    tStat: seVal > 0.0 ? diff / seVal : 0.0,
    cohenD: pooledSd > 0.0 ? diff / pooledSd : 0.0,
  };
}

export function quantileSorted(sorted: Float64Array, q: number): number {
  if (sorted.length === 0) return 0.0;
  const pos = q * (sorted.length - 1);
  const lo = Math.floor(pos);
  const hi = Math.ceil(pos);
  const frac = pos - lo;
  return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
}

export function cvarLower(values: Float64Array, alpha = 0.05): number {
  const sorted = new Float64Array(values);
  sorted.sort();
  const count = Math.max(1, Math.floor(alpha * sorted.length));
  let sum = 0.0;
  for (let i = 0; i < count; i++) sum += sorted[i];
  return sum / count;
}
