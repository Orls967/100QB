// Three Breeden-Litzenberger density estimators using pre-allocated Float64Array buffers (TS-06).

export type EstimatorType = "FD_RAW" | "TIKHONOV" | "CONVEX_PROJ";

export interface EstimatorWorkspace {
  n: number;
  // Tikhonov pentadiagonal LDL^T workspace
  d0: Float64Array;
  l1: Float64Array;
  l2: Float64Array;
  y: Float64Array;
  cSmooth: Float64Array;
  // PAVA workspace
  slopes: Float64Array;
  weights: Float64Array;
  cProj: Float64Array;
}

export function createWorkspace(maxN: number): EstimatorWorkspace {
  return {
    n: maxN,
    d0: new Float64Array(maxN),
    l1: new Float64Array(maxN),
    l2: new Float64Array(maxN),
    y: new Float64Array(maxN),
    cSmooth: new Float64Array(maxN),
    slopes: new Float64Array(maxN),
    weights: new Float64Array(maxN),
    cProj: new Float64Array(maxN),
  };
}

export function fdRaw(
  c: Float64Array,
  n: number,
  dK: number,
  r: number,
  T: number,
  outQ: Float64Array
): void {
  const scale = Math.exp(r * T) / (dK * dK);
  outQ[0] = 0.0;
  outQ[n - 1] = 0.0;
  for (let i = 1; i < n - 1; i++) {
    outQ[i] = scale * (c[i + 1] - 2.0 * c[i] + c[i - 1]);
  }
}

// Deterministic Tikhonov parameter in discrete-index units (no ground truth peeking).
export function tikhonovGammaIdx(sigmaEps: number, dK: number): number {
  if (sigmaEps <= 0.0) return 0.0;
  return (5000.0 * sigmaEps) / (dK * dK);
}

// Solve (I + gamma * D2^T D2) c = cNoisy via banded LDL^T (bandwidth 2).
export function tikhonovSmooth(
  cNoisy: Float64Array,
  n: number,
  dK: number,
  gammaIdx: number,
  r: number,
  T: number,
  ws: EstimatorWorkspace,
  outQ: Float64Array
): void {
  if (gammaIdx <= 0.0) {
    fdRaw(cNoisy, n, dK, r, T, outQ);
    return;
  }

  const d0 = ws.d0;
  const l1 = ws.l1;
  const l2 = ws.l2;
  const y = ws.y;
  const c = ws.cSmooth;

  // Build symmetric pentadiagonal A = I + gamma * D2^T D2 and factor A = L D L^T
  for (let i = 0; i < n; i++) {
    let aii = 1.0;
    if (i === 0 || i === n - 1) aii += gammaIdx;
    else if (i === 1 || i === n - 2) aii += 5.0 * gammaIdx;
    else aii += 6.0 * gammaIdx;

    let ai_im1 = 0.0;
    if (i >= 1) {
      ai_im1 = i === 1 || i === n - 1 ? -2.0 * gammaIdx : -4.0 * gammaIdx;
    }
    const ai_im2 = i >= 2 ? gammaIdx : 0.0;

    let sumD = aii;
    if (i >= 2) {
      const l2_prev = ai_im2 / d0[i - 2];
      l2[i - 2] = l2_prev;
      sumD -= l2_prev * l2_prev * d0[i - 2];
    }
    if (i >= 1) {
      const l1_prev = (ai_im1 - (i >= 2 ? l1[i - 2] * d0[i - 2] * l2[i - 2] : 0.0)) / d0[i - 1];
      l1[i - 1] = l1_prev;
      sumD -= l1_prev * l1_prev * d0[i - 1];
    }
    d0[i] = sumD;
  }

  // Forward solve L y = cNoisy
  for (let i = 0; i < n; i++) {
    let s = cNoisy[i];
    if (i >= 1) s -= l1[i - 1] * y[i - 1];
    if (i >= 2) s -= l2[i - 2] * y[i - 2];
    y[i] = s;
  }

  // Diagonal & backward solve D L^T c = y
  for (let i = n - 1; i >= 0; i--) {
    let s = y[i] / d0[i];
    if (i + 1 < n) s -= l1[i] * c[i + 1];
    if (i + 2 < n) s -= l2[i] * c[i + 2];
    c[i] = s;
  }

  fdRaw(c, n, dK, r, T, outQ);
}

// Structural butterfly-arbitrage-free convex projection via PAVA on discrete call slopes.
export function convexProjPAVA(
  cNoisy: Float64Array,
  n: number,
  dK: number,
  r: number,
  T: number,
  ws: EstimatorWorkspace,
  outQ: Float64Array
): void {
  const m = n - 1;
  const slopes = ws.slopes;
  const weights = ws.weights;
  const invDK = 1.0 / dK;
  const minSlope = -Math.exp(-r * T);

  // Pool Adjacent Violators Algorithm (monotone non-decreasing slopes)
  let nb = 0;
  for (let i = 0; i < m; i++) {
    slopes[nb] = (cNoisy[i + 1] - cNoisy[i]) * invDK;
    weights[nb] = 1.0;
    nb++;
    while (nb >= 2 && slopes[nb - 2] > slopes[nb - 1]) {
      const wTot = weights[nb - 2] + weights[nb - 1];
      slopes[nb - 2] =
        (slopes[nb - 2] * weights[nb - 2] + slopes[nb - 1] * weights[nb - 1]) / wTot;
      weights[nb - 2] = wTot;
      nb--;
    }
  }

  // Expand pooled blocks back to cProj slopes and clamp to [-e^(-rT), 0]
  const cProj = ws.cProj;
  cProj[0] = 0.0;
  let idx = 0;
  for (let b = 0; b < nb; b++) {
    let val = slopes[b];
    if (val < minSlope) val = minSlope;
    if (val > 0.0) val = 0.0;
    const cnt = Math.round(weights[b]);
    for (let k = 0; k < cnt; k++) {
      cProj[idx + 1] = cProj[idx] + val * dK;
      idx++;
    }
  }

  // Shift level to match mean of cNoisy (does not affect 2nd difference)
  let diffSum = 0.0;
  for (let i = 0; i < n; i++) diffSum += cNoisy[i] - cProj[i];
  const shift = diffSum / n;
  for (let i = 0; i < n; i++) cProj[i] += shift;

  fdRaw(cProj, n, dK, r, T, outQ);
  // Clamp tiny floating-point roundoff < 0 to 0.0
  for (let i = 1; i < n - 1; i++) {
    if (outQ[i] < 0.0 && outQ[i] > -1e-13) outQ[i] = 0.0;
  }
}
