// Density error metrics, negative-density rate/mass, moments, and OLS slope.

export interface DensityMetrics {
  negRate: number;
  negMass: number;
  l1Err: number;
  l2Err: number;
  totalMass: number;
  forwardErr: number;
  minQ: number;
  noiseSD: number;
}

export function computeDensityMetrics(
  qHat: Float64Array,
  qExact: Float64Array,
  strikes: Float64Array,
  n: number,
  dK: number,
  expectedForward: number
): DensityMetrics {
  const nInt = n - 2;
  let negCount = 0;
  let negMass = 0.0;
  let l1Sum = 0.0;
  let l2Sum = 0.0;
  let mass = 0.0;
  let fwd = 0.0;
  let minQ = Infinity;
  let diffSum = 0.0;
  let diffSqSum = 0.0;

  for (let i = 1; i < n - 1; i++) {
    const qh = qHat[i];
    const qe = qExact[i];
    const diff = qh - qe;
    if (qh < -1e-12) {
      negCount++;
      negMass += Math.abs(qh) * dK;
    }
    if (qh < minQ) minQ = qh;
    l1Sum += Math.abs(diff) * dK;
    l2Sum += diff * diff * dK;
    mass += qh * dK;
    fwd += strikes[i] * qh * dK;
    diffSum += diff;
    diffSqSum += diff * diff;
  }

  const meanDiff = diffSum / nInt;
  const varDiff = Math.max(0.0, diffSqSum / nInt - meanDiff * meanDiff);

  return {
    negRate: negCount / nInt,
    negMass,
    l1Err: l1Sum,
    l2Err: Math.sqrt(l2Sum),
    totalMass: mass,
    forwardErr: Math.abs(fwd - expectedForward),
    minQ,
    noiseSD: Math.sqrt(varDiff),
  };
}

export function meanSdSe(arr: Float64Array | number[]): { mean: number; sd: number; se: number } {
  const n = arr.length;
  if (n === 0) return { mean: 0, sd: 0, se: 0 };
  let sum = 0.0;
  for (let i = 0; i < n; i++) sum += arr[i];
  const mean = sum / n;
  if (n < 2) return { mean, sd: 0, se: 0 };
  let ss = 0.0;
  for (let i = 0; i < n; i++) {
    const d = arr[i] - mean;
    ss += d * d;
  }
  const sd = Math.sqrt(ss / (n - 1));
  return { mean, sd, se: sd / Math.sqrt(n) };
}

export function pairedT(a: number[], b: number[]): { mean: number; se: number; tStat: number; cohenD: number } {
  const n = a.length;
  const diff = new Float64Array(n);
  for (let i = 0; i < n; i++) diff[i] = a[i] - b[i];
  const { mean, sd, se } = meanSdSe(diff);
  const tStat = se > 0 ? mean / se : 0.0;
  const cohenD = sd > 0 ? mean / sd : 0.0;
  return { mean, se, tStat, cohenD };
}

export function olsLogSlope(xs: number[], ys: number[]): number {
  const lx: number[] = [];
  const ly: number[] = [];
  for (let i = 0; i < xs.length; i++) {
    if (xs[i] > 0 && ys[i] > 0) {
      lx.push(Math.log(xs[i]));
      ly.push(Math.log(ys[i]));
    }
  }
  if (lx.length < 2) return 0.0;
  const mx = lx.reduce((a, b) => a + b, 0) / lx.length;
  const my = ly.reduce((a, b) => a + b, 0) / ly.length;
  let num = 0.0;
  let den = 0.0;
  for (let i = 0; i < lx.length; i++) {
    const dx = lx[i] - mx;
    const dy = ly[i] - my;
    num += dx * dy;
    den += dx * dx;
  }
  return den > 0 ? num / den : 0.0;
}
