// Forward Dupire PDE solver in log-strike:
//   d_T c = (v_loc(k, T)/2) * (d_kk c - d_k c), c(k, 0) = (1 - e^k)^+, k in [-3, 3]
//   c(-3, T) = 1 - e^{-3}, c(3, T) = 0.
// Discretization: 4 Backward Euler Rannacher half-steps (dt/2) + trapezoidal Crank-Nicolson,
// solved via Thomas tridiagonal algorithm in preallocated Float64Arrays.

import { blackCallNorm } from './black.js';
import { evalLocalVolVarianceForm } from './localvol.js';
import { SurfaceParams, phiOf, thetaOf } from './ssvi_ts.js';

export interface PDESnapshotError {
  T: number;
  maxAbsErr: number;
  rmseErr: number;
  worstK: number;
  cPdeWorst: number;
  cBlackWorst: number;
}

export interface PDEResolutionResult {
  surfId: number;
  resolution: 'coarse' | 'fine';
  dk: number;
  dt: number;
  maxAbsErr: number;
  snapshots: PDESnapshotError[];
  nonFinite: number;
  boundsViol: number;
}

export interface PDESurfaceSummary {
  surfId: number;
  coarse: PDEResolutionResult;
  fine: PDEResolutionResult;
  orderLog2: number;
}

const SNAP_TS = [0.25, 0.5, 1.0, 2.0] as const;

function evalSSVICall(s: SurfaceParams, k: number, T: number): number {
  const th = thetaOf(s.v0, s.vinf, s.kappa, T);
  const phi = phiOf(s.eta, s.gamma, th);
  const z = phi * k;
  const zp = z + s.rho;
  const w = 0.5 * th * (1.0 + s.rho * z + Math.sqrt(zp * zp + 1.0 - s.rho * s.rho));
  return blackCallNorm(k, w);
}

export function solveDupirePDE(
  s: SurfaceParams,
  resolution: 'coarse' | 'fine',
  dk: number,
  dt: number,
): PDEResolutionResult {
  const kMin = -3.0;
  const kMax = 3.0;
  const nk = Math.round((kMax - kMin) / dk) + 1;
  const nInt = nk - 2;
  const nt = Math.round(2.0 / dt);

  const ks = new Float64Array(nk);
  const c = new Float64Array(nk);
  for (let i = 0; i < nk; i++) {
    const k = kMin + i * dk;
    ks[i] = k;
    c[i] = k < 0.0 ? 1.0 - Math.exp(k) : 0.0;
  }

  const cLeft = 1.0 - Math.exp(kMin);
  const cRight = 0.0;
  const a = new Float64Array(nInt);
  const b = new Float64Array(nInt);
  const d = new Float64Array(nInt);
  const rhs = new Float64Array(nInt);
  const cp = new Float64Array(nInt);
  const dp = new Float64Array(nInt);
  const invDk2 = 1.0 / (dk * dk);
  const inv2Dk = 0.5 / dk;

  let nonFinite = 0;
  let boundsViol = 0;

  const advance = (t0: number, t1: number, isBE: boolean): void => {
    const h = t1 - t0;
    const thS = isBE ? 1.0 : 0.5;
    for (let m = 0; m < nInt; m++) {
      const i = m + 1;
      const ki = ks[i];
      const vImp = evalLocalVolVarianceForm(s, ki, t1);
      const aI = 0.5 * vImp * (invDk2 + inv2Dk);
      const bI = -vImp * invDk2;
      const gI = 0.5 * vImp * (invDk2 - inv2Dk);
      a[m] = -thS * h * aI;
      b[m] = 1.0 - thS * h * bI;
      d[m] = -thS * h * gI;

      let r = c[i];
      if (!isBE) {
        const vExp = evalLocalVolVarianceForm(s, ki, t0);
        const aE = 0.5 * vExp * (invDk2 + inv2Dk);
        const bE = -vExp * invDk2;
        const gE = 0.5 * vExp * (invDk2 - inv2Dk);
        r += 0.5 * h * (aE * c[i - 1] + bE * c[i] + gE * c[i + 1]);
      }
      if (m === 0) r -= a[m] * cLeft;
      if (m === nInt - 1) r -= d[m] * cRight;
      rhs[m] = r;
    }

    // Thomas tridiagonal solve.
    cp[0] = d[0] / b[0];
    dp[0] = rhs[0] / b[0];
    for (let m = 1; m < nInt; m++) {
      const denom = b[m] - a[m] * cp[m - 1];
      cp[m] = d[m] / denom;
      dp[m] = (rhs[m] - a[m] * dp[m - 1]) / denom;
    }
    c[0] = cLeft;
    c[nk - 1] = cRight;
    c[nInt] = dp[nInt - 1];
    for (let m = nInt - 2; m >= 0; m--) {
      c[m + 1] = dp[m] - cp[m] * c[m + 2];
    }
  };

  const snapSteps = SNAP_TS.map((t) => Math.round(t / dt));
  const snapshots: PDESnapshotError[] = [];
  let maxOverall = 0.0;
  let tCur = 0.0;

  for (let step = 1; step <= nt; step++) {
    if (step <= 2) {
      advance(tCur, tCur + 0.5 * dt, true);
      tCur += 0.5 * dt;
      advance(tCur, tCur + 0.5 * dt, true);
      tCur += 0.5 * dt;
    } else {
      advance(tCur, tCur + dt, false);
      tCur += dt;
    }

    const si = snapSteps.indexOf(step);
    if (si >= 0) {
      const T = SNAP_TS[si];
      let snapMax = 0.0;
      let sse = 0.0;
      let cnt = 0;
      let worstK = 0.0;
      let cPdeW = 0.0;
      let cBlkW = 0.0;
      for (let i = 0; i < nk; i++) {
        const ci = c[i];
        if (!Number.isFinite(ci)) nonFinite++;
        if (ci < -1e-12 || ci > 1.0 + 1e-12) boundsViol++;
        const k = ks[i];
        if (k < -1.0 - 1e-12 || k > 1.0 + 1e-12) continue;
        const cb = evalSSVICall(s, k, T);
        const err = Math.abs(ci - cb);
        sse += err * err;
        cnt++;
        if (err > snapMax) {
          snapMax = err;
          worstK = k;
          cPdeW = ci;
          cBlkW = cb;
        }
      }
      if (snapMax > maxOverall) maxOverall = snapMax;
      snapshots.push({
        T,
        maxAbsErr: snapMax,
        rmseErr: Math.sqrt(sse / cnt),
        worstK,
        cPdeWorst: cPdeW,
        cBlackWorst: cBlkW,
      });
    }
  }

  return {
    surfId: s.surfId,
    resolution,
    dk,
    dt,
    maxAbsErr: maxOverall,
    snapshots,
    nonFinite,
    boundsViol,
  };
}

// Standalone constant local variance PDE solver for selftest verification vs Black (order 2).
export function solveConstantVolPDE(sigma2: number, dk: number, dt: number): number {
  const kMin = -3.0;
  const kMax = 3.0;
  const nk = Math.round((kMax - kMin) / dk) + 1;
  const nInt = nk - 2;
  const nt = Math.round(1.0 / dt);
  const ks = new Float64Array(nk);
  const c = new Float64Array(nk);
  for (let i = 0; i < nk; i++) {
    const k = kMin + i * dk;
    ks[i] = k;
    c[i] = k < 0.0 ? 1.0 - Math.exp(k) : 0.0;
  }
  const cLeft = 1.0 - Math.exp(kMin);
  const cRight = 0.0;
  const a = new Float64Array(nInt);
  const b = new Float64Array(nInt);
  const d = new Float64Array(nInt);
  const rhs = new Float64Array(nInt);
  const cp = new Float64Array(nInt);
  const dp = new Float64Array(nInt);
  const invDk2 = 1.0 / (dk * dk);
  const inv2Dk = 0.5 / dk;
  const alpha = 0.5 * sigma2 * (invDk2 + inv2Dk);
  const beta = -sigma2 * invDk2;
  const gam = 0.5 * sigma2 * (invDk2 - inv2Dk);

  const stepConst = (h: number, thS: number): void => {
    const aI = -thS * h * alpha;
    const bI = 1.0 - thS * h * beta;
    const dI = -thS * h * gam;
    const expF = (1.0 - thS) * h;
    for (let m = 0; m < nInt; m++) {
      const i = m + 1;
      a[m] = aI; b[m] = bI; d[m] = dI;
      let r = c[i] + expF * (alpha * c[i - 1] + beta * c[i] + gam * c[i + 1]);
      if (m === 0) r -= aI * cLeft;
      if (m === nInt - 1) r -= dI * cRight;
      rhs[m] = r;
    }
    cp[0] = d[0] / b[0];
    dp[0] = rhs[0] / b[0];
    for (let m = 1; m < nInt; m++) {
      const den = b[m] - a[m] * cp[m - 1];
      cp[m] = d[m] / den;
      dp[m] = (rhs[m] - a[m] * dp[m - 1]) / den;
    }
    c[0] = cLeft; c[nk - 1] = cRight; c[nInt] = dp[nInt - 1];
    for (let m = nInt - 2; m >= 0; m--) c[m + 1] = dp[m] - cp[m] * c[m + 2];
  };

  for (let s = 1; s <= nt; s++) {
    if (s <= 2) {
      stepConst(0.5 * dt, 1.0);
      stepConst(0.5 * dt, 1.0);
    } else {
      stepConst(dt, 0.5);
    }
  }
  let maxErr = 0.0;
  for (let i = 0; i < nk; i++) {
    const k = ks[i];
    if (k < -1.0 - 1e-12 || k > 1.0 + 1e-12) continue;
    const err = Math.abs(c[i] - blackCallNorm(k, sigma2));
    if (err > maxErr) maxErr = err;
  }
  return maxErr;
}
