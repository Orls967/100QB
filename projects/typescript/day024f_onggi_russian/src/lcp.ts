// Layer B: Perpetual LCP free-boundary solver (Brennan-Schwartz direct + PSOR fallback/verifier)
// and finite-maturity backward-Euler projected LCP solver in log-coordinate y = ln(psi).

import { performance } from 'node:perf_hooks';
import { RussianSolution, solveRussianFromRowId } from './russian.js';
import { Fnv1a64 } from './treehash.js';

export const LCP_DYS = [0.02, 0.01, 0.005, 0.0025];
export const FINITE_MATURITIES = [0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0, 32.0, 64.0];
export const FINITE_DY = 0.0025;
export const FINITE_DT = 1.0 / 2000.0;

export interface PerpetualLcpResult {
  rowId: number;
  dy: number;
  nGrid: number;
  bStar: number;
  bNum: number;
  bRaw: number;
  absErr: number;
  gridCellErr: number; // |bNum - bStar| / (bStar * dy)
  lcpResidual: number;
  usedPsorFallback: number;
  vAt0: number;
}

export interface FiniteMaturityPoint {
  rowId: number;
  T: number;
  bT: number;
  bStar: number;
  gapToPerpetual: number;
}

export interface LayerBResult {
  perpetualRows: PerpetualLcpResult[];
  finiteRows: FiniteMaturityPoint[];
  maxA5GridErr: number;
  h5PassCount: number;
  h5Slopes: number[];
  h6PassCount: number;
  b64Gaps: { rowId: number; bStar: number; b64: number; gap: number }[];
  nonFiniteCount: number;
  digestHi: number;
  digestLo: number;
  elapsedSec: number;
}

// Compute residual max_i |min((M u)_i, u_i - phi_i)| for M = -(L_h - beta).
function computeLcpResidual(
  u: Float64Array,
  phi: Float64Array,
  N: number,
  d0: number,
  r0: number,
  li: number,
  di: number,
  ri: number,
): number {
  let maxRes = 0.0;
  for (let i = 0; i < N; i++) {
    const muVal = i === 0 ? d0 * u[0] + r0 * u[1] : li * u[i - 1] + di * u[i] + ri * u[i + 1];
    const gap = u[i] - phi[i];
    const comp = Math.abs(Math.min(muVal, gap)) / Math.max(1.0, phi[i]);
    if (comp > maxRes) maxRes = comp;
  }
  return maxRes;
}

// Extract free boundary b_num via first active constraint (u_i - phi_i <= 1e-12 * phi_i)
// refined by linear secant interpolation of g = u - phi on the last two continuation nodes.
function extractFreeBoundary(u: Float64Array, phi: Float64Array, N: number, dy: number): { bRaw: number; bNum: number } {
  let iStop = N;
  for (let i = 1; i <= N; i++) {
    if (u[i] - phi[i] <= 1e-12 * phi[i]) {
      iStop = i;
      break;
    }
  }
  const bRaw = Math.exp(iStop * dy);
  let yNum = iStop * dy;
  if (iStop >= 2) {
    const gPrev2 = u[iStop - 2] - phi[iStop - 2];
    const gPrev1 = u[iStop - 1] - phi[iStop - 1];
    if (gPrev2 > gPrev1 && gPrev1 > 0.0) {
      yNum = (iStop - 1) * dy + (dy * gPrev1) / (gPrev2 - gPrev1);
    }
  }
  return { bRaw, bNum: Math.exp(yNum) };
}

// Independent Projected SOR solver (tol = 1e-14) used as fallback and selftest cross-verifier.
export function solvePerpetualLCPPSOR(
  sol: RussianSolution,
  dy: number,
  tol = 1e-14,
  maxIter = 200000,
): { u: Float64Array; phi: Float64Array; N: number; residual: number; iters: number; bRaw: number; bNum: number } {
  const Y = Math.log(4.0 * sol.bStar);
  const N = Math.ceil(Y / dy);
  const a = 0.5 * sol.sig * sol.sig;
  const c = sol.mu + a;
  const invDy2 = 1.0 / (dy * dy);
  const inv2Dy = 0.5 / dy;

  const d0 = 2.0 * a * invDy2 + sol.beta;
  const r0 = -2.0 * a * invDy2;
  const li = -(a * invDy2 + c * inv2Dy);
  const di = 2.0 * a * invDy2 + sol.beta;
  const ri = -(a * invDy2 - c * inv2Dy);

  const phi = new Float64Array(N + 1);
  const u = new Float64Array(N + 1);
  for (let i = 0; i <= N; i++) {
    const ev = Math.exp(i * dy);
    phi[i] = ev;
    u[i] = ev;
  }
  const omega = 1.4;
  let iters = 0;
  for (let it = 1; it <= maxIter; it++) {
    iters = it;
    let maxDiff = 0.0;
    // i = 0
    {
      const gs = (-r0 * u[1]) / d0;
      const cand = u[0] + omega * (gs - u[0]);
      const nxt = cand >= phi[0] ? cand : phi[0];
      const df = Math.abs(nxt - u[0]) / phi[0];
      if (df > maxDiff) maxDiff = df;
      u[0] = nxt;
    }
    for (let i = 1; i < N; i++) {
      const gs = (-li * u[i - 1] - ri * u[i + 1]) / di;
      const cand = u[i] + omega * (gs - u[i]);
      const nxt = cand >= phi[i] ? cand : phi[i];
      const df = Math.abs(nxt - u[i]) / phi[i];
      if (df > maxDiff) maxDiff = df;
      u[i] = nxt;
    }
    if (maxDiff < tol) break;
  }
  const residual = computeLcpResidual(u, phi, N, d0, r0, li, di, ri);
  const { bRaw, bNum } = extractFreeBoundary(u, phi, N, dy);
  return { u, phi, N, residual, iters, bRaw, bNum };
}

// Exact O(N) Brennan-Schwartz direct tridiagonal LCP solver for perpetual Russian option.
export function solvePerpetualLCP(rowId: number, sol: RussianSolution, dy: number): PerpetualLcpResult {
  const Y = Math.log(4.0 * sol.bStar);
  const N = Math.ceil(Y / dy);
  const a = 0.5 * sol.sig * sol.sig;
  const c = sol.mu + a;
  const invDy2 = 1.0 / (dy * dy);
  const inv2Dy = 0.5 / dy;

  const d0 = 2.0 * a * invDy2 + sol.beta;
  const r0 = -2.0 * a * invDy2;
  const li = -(a * invDy2 + c * inv2Dy);
  const di = 2.0 * a * invDy2 + sol.beta;
  const ri = -(a * invDy2 - c * inv2Dy);

  const td = new Float64Array(N);
  td[0] = d0;
  for (let i = 1; i < N; i++) {
    const w = li / td[i - 1];
    td[i] = di - w * (i === 1 ? r0 : ri);
  }

  const phi = new Float64Array(N + 1);
  const u = new Float64Array(N + 1);
  for (let i = 0; i <= N; i++) phi[i] = Math.exp(i * dy);
  u[N] = phi[N];
  for (let i = N - 1; i >= 0; i--) {
    const rCur = i === 0 ? r0 : ri;
    const val = (-rCur * u[i + 1]) / td[i];
    u[i] = val >= phi[i] ? val : phi[i];
  }

  let residual = computeLcpResidual(u, phi, N, d0, r0, li, di, ri);
  let usedPsor = 0;
  let bRaw: number;
  let bNum: number;
  let vAt0 = u[0];

  if (!(residual <= 1e-9)) {
    const psor = solvePerpetualLCPPSOR(sol, dy, 1e-14);
    residual = psor.residual;
    bRaw = psor.bRaw;
    bNum = psor.bNum;
    vAt0 = psor.u[0];
    usedPsor = 1;
  } else {
    const ex = extractFreeBoundary(u, phi, N, dy);
    bRaw = ex.bRaw;
    bNum = ex.bNum;
  }

  const absErr = Math.abs(bNum - sol.bStar);
  const gridCellErr = absErr / (sol.bStar * dy);
  return {
    rowId,
    dy,
    nGrid: N,
    bStar: sol.bStar,
    bNum,
    bRaw,
    absErr,
    gridCellErr,
    lcpResidual: residual,
    usedPsorFallback: usedPsor,
    vAt0,
  };
}

// Finite-maturity backward Euler + prefactored Brennan-Schwartz projection on y in [0, ln(4*b*)].
export function solveFiniteMaturityRow(
  rowId: number,
  sol: RussianSolution,
  dy = FINITE_DY,
  dt = FINITE_DT,
  maturities = FINITE_MATURITIES,
): FiniteMaturityPoint[] {
  const Y = Math.log(4.0 * sol.bStar);
  const N = Math.ceil(Y / dy);
  const a = 0.5 * sol.sig * sol.sig;
  const c = sol.mu + a;
  const invDy2 = 1.0 / (dy * dy);
  const inv2Dy = 0.5 / dy;

  // Matrix A = I + dt * M
  const d0 = 1.0 + dt * (2.0 * a * invDy2 + sol.beta);
  const r0 = -dt * (2.0 * a * invDy2);
  const li = -dt * (a * invDy2 + c * inv2Dy);
  const di = 1.0 + dt * (2.0 * a * invDy2 + sol.beta);
  const ri = -dt * (a * invDy2 - c * inv2Dy);

  const wArr = new Float64Array(N);
  const invD = new Float64Array(N);
  let td = d0;
  invD[0] = 1.0 / td;
  for (let i = 1; i < N; i++) {
    const w = li * invD[i - 1];
    wArr[i] = w;
    td = di - w * (i === 1 ? r0 : ri);
    invD[i] = 1.0 / td;
  }

  const phi = new Float64Array(N + 1);
  const u = new Float64Array(N + 1);
  const g = new Float64Array(N);
  for (let i = 0; i <= N; i++) {
    const ev = Math.exp(i * dy);
    phi[i] = ev;
    u[i] = ev;
  }

  const targetSteps = maturities.map((T) => Math.round(T / dt));
  const maxStep = targetSteps[targetSteps.length - 1];
  const points: FiniteMaturityPoint[] = [];
  let ti = 0;

  for (let step = 1; step <= maxStep; step++) {
    g[0] = u[0];
    for (let i = 1; i < N; i++) {
      g[i] = u[i] - wArr[i] * g[i - 1];
    }
    u[N] = phi[N];
    for (let i = N - 1; i >= 1; i--) {
      const val = (g[i] - ri * u[i + 1]) * invD[i];
      u[i] = val >= phi[i] ? val : phi[i];
    }
    {
      const val = (g[0] - r0 * u[1]) * invD[0];
      u[0] = val >= phi[0] ? val : phi[0];
    }

    if (step === targetSteps[ti]) {
      const ex = extractFreeBoundary(u, phi, N, dy);
      points.push({
        rowId,
        T: maturities[ti],
        bT: ex.bNum,
        bStar: sol.bStar,
        gapToPerpetual: sol.bStar - ex.bNum,
      });
      ti++;
    }
  }
  return points;
}

function olsSlope(xs: number[], ys: number[]): number {
  const n = xs.length;
  let mx = 0.0;
  let my = 0.0;
  for (let i = 0; i < n; i++) { mx += xs[i]; my += ys[i]; }
  mx /= n; my /= n;
  let num = 0.0;
  let den = 0.0;
  for (let i = 0; i < n; i++) {
    const dx = xs[i] - mx;
    num += dx * (ys[i] - my);
    den += dx * dx;
  }
  return den > 0.0 ? num / den : NaN;
}

export function runLayerBLcp(s12RowIds: number[], invScale: number): LayerBResult {
  const t0 = performance.now();
  const perpetualRows: PerpetualLcpResult[] = [];
  const finiteRows: FiniteMaturityPoint[] = [];
  const h5Slopes: number[] = [];
  const b64Gaps: { rowId: number; bStar: number; b64: number; gap: number }[] = [];

  let maxA5GridErr = 0.0;
  let h5PassCount = 0;
  let h6PassCount = 0;
  let nonFiniteCount = 0;

  const lnDys = LCP_DYS.map((d) => Math.log(d));

  for (const rowId of s12RowIds) {
    const sol = solveRussianFromRowId(rowId, invScale);
    const errs: number[] = [];
    for (let k = 0; k < LCP_DYS.length; k++) {
      const res = solvePerpetualLCP(rowId, sol, LCP_DYS[k]);
      perpetualRows.push(res);
      if (!Number.isFinite(res.bNum) || !Number.isFinite(res.lcpResidual)) nonFiniteCount++;
      errs.push(Math.log(Math.max(res.absErr, 1e-15)));
      if (k === LCP_DYS.length - 1 && res.gridCellErr > maxA5GridErr) {
        maxA5GridErr = res.gridCellErr;
      }
    }
    const sl = olsSlope(lnDys, errs);
    h5Slopes.push(sl);
    if (sl >= 0.8 && sl <= 2.2) h5PassCount++;

    const fmPts = solveFiniteMaturityRow(rowId, sol);
    let nonDec = true;
    const upperTol = sol.bStar + 2.0 * sol.bStar * FINITE_DY;
    let underBound = true;
    for (let i = 0; i < fmPts.length; i++) {
      finiteRows.push(fmPts[i]);
      if (!Number.isFinite(fmPts[i].bT)) nonFiniteCount++;
      if (i > 0 && fmPts[i].bT + 1e-12 < fmPts[i - 1].bT) nonDec = false;
      if (fmPts[i].bT > upperTol) underBound = false;
    }
    if (nonDec && underBound) h6PassCount++;
    const lastPt = fmPts[fmPts.length - 1];
    b64Gaps.push({ rowId, bStar: sol.bStar, b64: lastPt.bT, gap: sol.bStar - lastPt.bT });
  }

  // Deterministic canonical Layer B digest (ordered by s12RowIds, dy, T).
  const h = new Fnv1a64();
  for (const p of perpetualRows) {
    h.updateIntDecimal(p.rowId); h.updateByte(124);
    h.updateDoubleHex(p.dy); h.updateByte(124);
    h.updateDoubleHex(p.bNum); h.updateByte(124);
    h.updateDoubleHex(p.bRaw); h.updateByte(10);
  }
  for (const f of finiteRows) {
    h.updateIntDecimal(f.rowId); h.updateByte(124);
    h.updateDoubleHex(f.T); h.updateByte(124);
    h.updateDoubleHex(f.bT); h.updateByte(10);
  }

  return {
    perpetualRows,
    finiteRows,
    maxA5GridErr,
    h5PassCount,
    h5Slopes,
    h6PassCount,
    b64Gaps,
    nonFiniteCount,
    digestHi: h.hi,
    digestLo: h.lo,
    elapsedSec: (performance.now() - t0) / 1000.0,
  };
}
