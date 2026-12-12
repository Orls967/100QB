// Exact root-based row classifier (nunchi_row_classify) — independent of brute-force enumeration.
// Zero per-row heap allocations via preallocated RowClassifyWorkspace.

import { Fnv1a64 } from './treehash.js';
import { wingLimitG } from './ssvi_ts.js';

export const U_SCAN_N = 601;
const U_STEP = 0.04;
const BRENT_U_TOL = 1e-12;
const BRENT_K_TOL = 1e-15;
const NEAR_ZERO_MIN_TOL = 1e-9;

// Precomputed symmetric u-space tables: u_q = (-300 + q) * 0.04 so u_{600-q} === -u_q bit-identically.
const U_GRID = new Float64Array(U_SCAN_N);
const SINH_U = new Float64Array(U_SCAN_N);
const COSH_U = new Float64Array(U_SCAN_N);
const TANH_U = new Float64Array(U_SCAN_N);
const INV_COSH3_U = new Float64Array(U_SCAN_N);

for (let q = 0; q < U_SCAN_N; q++) {
  const u = (-300 + q) * U_STEP;
  U_GRID[q] = u;
  const sh = Math.sinh(u);
  const ch = Math.cosh(u);
  const invCh = 1.0 / ch;
  SINH_U[q] = sh;
  COSH_U[q] = ch;
  TANH_U[q] = sh * invCh;
  INV_COSH3_U[q] = invCh * invCh * invCh;
}

export class RowClassifyWorkspace {
  readonly gScan = new Float64Array(U_SCAN_N);
  readonly dScan = new Float64Array(U_SCAN_N);
  readonly gRoots = new Float64Array(64);
  readonly dRoots = new Float64Array(64);
  readonly gIntL = new Float64Array(32);
  readonly gIntR = new Float64Array(32);
  readonly dIntL = new Float64Array(32);
  readonly dIntR = new Float64Array(32);
  readonly nearMinK = new Float64Array(32);
  readonly checkedIdx = new Int32Array(512);
  readonly hasher = new Fnv1a64();

  // Result fields populated in-place to avoid allocating a result object per row.
  nOk = 0;
  nButterfly = 0;
  nCalendar = 0;
  gMinDet = 0.0;
  kGminDet = 0.0;
  rootsG = 0;
  rootsDtw = 0;
  detNegR = 0;
  detWing = 0;
  c1 = 0.0;
  c2 = 0.0;
  nBoundaryFixed = 0;
  a2WingErr = 0.0;
  nonFinite = 0;
  boundsViol = 0;
  selfMirrorMismatch = 0;
  digestHi = 0;
  digestLo = 0;
}

// Evaluate raw-SVI Durrleman g(k) at u via x = sig*sinh(u), s = sig*cosh(u).
function evalGAtU(
  a: number, b: number, rho: number, m: number, sig: number, bSig: number, bInvSig: number, u: number,
): number {
  const sh = Math.sinh(u);
  const ch = Math.cosh(u);
  const invCh = 1.0 / ch;
  const k = m + sig * sh;
  const w = a + bSig * (rho * sh + ch);
  const w1 = b * (rho + sh * invCh);
  const w2 = bInvSig * (invCh * invCh * invCh);
  const invW = 1.0 / w;
  const t1 = 1.0 - 0.5 * k * w1 * invW;
  return t1 * t1 - 0.25 * w1 * w1 * (invW + 0.25) + 0.5 * w2;
}

// Evaluate raw-SVI Durrleman g(k) directly at k (used for Brent root finding in k & A2 wing check).
function evalGAtK(
  a: number, b: number, rho: number, m: number, sig2: number, bSig2: number, k: number,
): number {
  const x = k - m;
  const s = Math.sqrt(x * x + sig2);
  const invS = 1.0 / s;
  const w = a + b * (rho * x + s);
  const w1 = b * (rho + x * invS);
  const w2 = bSig2 * (invS * invS * invS);
  const invW = 1.0 / w;
  const t1 = 1.0 - 0.5 * k * w1 * invW;
  return t1 * t1 - 0.25 * w1 * w1 * (invW + 0.25) + 0.5 * w2;
}

// Evaluate SSVI d_theta w directly at k.
function evalDthAtK(
  theta: number, phi: number, rho: number, gamma: number, k: number,
): number {
  const z = phi * k;
  const zp = z + rho;
  const oneMinusR2 = 1.0 - rho * rho;
  const R = Math.sqrt(zp * zp + oneMinusR2);
  const w = 0.5 * theta * (1.0 + rho * z + R);
  const ratio = rho + zp / R;
  return w / theta - 0.5 * gamma * phi * k * ratio;
}

// Direct SSVI cell classification identical to nunchiRowBruteforce: 0 = ok, 1 = butterfly, 2 = calendar.
function evalCellClassSSVI(
  theta: number,
  phi: number,
  rho: number,
  gamma: number,
  k: number,
): number {
  const halfTheta = 0.5 * theta;
  const halfThetaPhi = halfTheta * phi;
  const oneMinusR2 = 1.0 - rho * rho;
  const halfThetaPhi2OneMinusR2 = halfThetaPhi * phi * oneMinusR2;
  const halfGammaPhi = 0.5 * gamma * phi;
  const invTheta = 1.0 / theta;

  const z = phi * k;
  const zp = z + rho;
  const R = Math.sqrt(zp * zp + oneMinusR2);
  const invR = 1.0 / R;
  const w = halfTheta * (1.0 + rho * z + R);
  const ratio = rho + zp * invR;
  const w1 = halfThetaPhi * ratio;
  const w2 = halfThetaPhi2OneMinusR2 * (invR * invR * invR);
  const invW = 1.0 / w;
  const t1 = 1.0 - 0.5 * k * w1 * invW;
  const g = t1 * t1 - 0.25 * w1 * w1 * (invW + 0.25) + 0.5 * w2;
  const dth = w * invTheta - halfGammaPhi * k * ratio;

  if (dth <= 0.0) return 2;
  if (g <= 0.0) return 1;
  return 0;
}

// Brent's derivative-free minimization of g(u) on [ax, cx] to |du| <= BRENT_U_TOL.
function brentMinG(
  a: number, b: number, rho: number, m: number, sig: number, bSig: number, bInvSig: number,
  ax: number, bx: number, cx: number,
  outMin: Float64Array,
): void {
  const CGOLD = 0.3819660112501051;
  let lo = ax < cx ? ax : cx;
  let hi = ax < cx ? cx : ax;
  let x = bx;
  let w = bx;
  let v = bx;
  let fx = evalGAtU(a, b, rho, m, sig, bSig, bInvSig, x);
  let fw = fx;
  let fv = fx;
  let d = 0.0;
  let e = 0.0;

  for (let iter = 0; iter < 80; iter++) {
    const xm = 0.5 * (lo + hi);
    const tol1 = BRENT_U_TOL * Math.abs(x) + 1e-14;
    const tol2 = 2.0 * tol1;
    if (Math.abs(x - xm) <= tol2 - 0.5 * (hi - lo)) break;

    let useGolden = true;
    let u = 0.0;
    if (Math.abs(e) > tol1) {
      const r = (x - w) * (fx - fv);
      let q = (x - v) * (fx - fw);
      let p = (x - v) * q - (x - w) * r;
      q = 2.0 * (q - r);
      if (q > 0.0) p = -p;
      q = Math.abs(q);
      const etemp = e;
      e = d;
      if (Math.abs(p) < Math.abs(0.5 * q * etemp) && p > q * (lo - x) && p < q * (hi - x)) {
        d = p / q;
        u = x + d;
        if (u - lo < tol2 || hi - u < tol2) d = x < xm ? tol1 : -tol1;
        useGolden = false;
      }
    }
    if (useGolden) {
      e = x >= xm ? lo - x : hi - x;
      d = CGOLD * e;
    }
    u = Math.abs(d) >= tol1 ? x + d : x + (d >= 0.0 ? tol1 : -tol1);
    const fu = evalGAtU(a, b, rho, m, sig, bSig, bInvSig, u);
    if (fu <= fx) {
      if (u >= x) lo = x; else hi = x;
      v = w; fv = fw;
      w = x; fw = fx;
      x = u; fx = fu;
    } else {
      if (u < x) lo = u; else hi = u;
      if (fu <= fw || w === x) {
        v = w; fv = fw;
        w = u; fw = fu;
      } else if (fu <= fv || v === x || v === w) {
        v = u; fv = fu;
      }
    }
  }
  outMin[0] = x;
  outMin[1] = fx;
}

// Brent root finder for g(k) = 0 on [k1, k2] to tolerance BRENT_K_TOL.
function brentRootG(
  a: number, b: number, rho: number, m: number, sig2: number, bSig2: number,
  k1: number, k2: number, f1: number, f2: number,
): number {
  let xa = k1;
  let xb = k2;
  let fa = f1;
  let fb = f2;
  if (fa === 0.0) return xa;
  if (fb === 0.0) return xb;
  let xc = xb;
  let fc = fb;
  let d = xb - xa;
  let e = d;

  for (let iter = 0; iter < 100; iter++) {
    if ((fb > 0.0 && fc > 0.0) || (fb < 0.0 && fc < 0.0)) {
      xc = xa; fc = fa; d = xb - xa; e = d;
    }
    if (Math.abs(fc) < Math.abs(fb)) {
      xa = xb; xb = xc; xc = xa;
      fa = fb; fb = fc; fc = fa;
    }
    const tol1 = 2.0 * 2.220446049250313e-16 * Math.abs(xb) + 0.5 * BRENT_K_TOL;
    const xm = 0.5 * (xc - xb);
    if (Math.abs(xm) <= tol1 || fb === 0.0) return xb;
    if (Math.abs(e) >= tol1 && Math.abs(fa) > Math.abs(fb)) {
      const s = fb / fa;
      let p = 0.0;
      let q = 0.0;
      if (xa === xc) {
        p = 2.0 * xm * s;
        q = 1.0 - s;
      } else {
        const qa = fa / fc;
        const r = fb / fc;
        p = s * (2.0 * xm * qa * (qa - r) - (xb - xa) * (r - 1.0));
        q = (qa - 1.0) * (r - 1.0) * (s - 1.0);
      }
      if (p > 0.0) q = -q;
      p = Math.abs(p);
      const min1 = 3.0 * xm * q - Math.abs(tol1 * q);
      const min2 = Math.abs(e * q);
      if (2.0 * p < (min1 < min2 ? min1 : min2)) {
        e = d; d = p / q;
      } else {
        d = xm; e = d;
      }
    } else {
      d = xm; e = d;
    }
    xa = xb; fa = fb;
    if (Math.abs(d) > tol1) xb += d;
    else xb += xm >= 0.0 ? tol1 : -tol1;
    fb = evalGAtK(a, b, rho, m, sig2, bSig2, xb);
  }
  return xb;
}

// Brent root finder for d_theta w(k) = 0 on [k1, k2].
function brentRootDth(
  theta: number, phi: number, rho: number, gamma: number,
  k1: number, k2: number, f1: number, f2: number,
): number {
  let xa = k1;
  let xb = k2;
  let fa = f1;
  let fb = f2;
  if (fa === 0.0) return xa;
  if (fb === 0.0) return xb;
  let xc = xb;
  let fc = fb;
  let d = xb - xa;
  let e = d;

  for (let iter = 0; iter < 100; iter++) {
    if ((fb > 0.0 && fc > 0.0) || (fb < 0.0 && fc < 0.0)) {
      xc = xa; fc = fa; d = xb - xa; e = d;
    }
    if (Math.abs(fc) < Math.abs(fb)) {
      xa = xb; xb = xc; xc = xa;
      fa = fb; fb = fc; fc = fa;
    }
    const tol1 = 2.0 * 2.220446049250313e-16 * Math.abs(xb) + 0.5 * BRENT_K_TOL;
    const xm = 0.5 * (xc - xb);
    if (Math.abs(xm) <= tol1 || fb === 0.0) return xb;
    if (Math.abs(e) >= tol1 && Math.abs(fa) > Math.abs(fb)) {
      const s = fb / fa;
      let p = 0.0;
      let q = 0.0;
      if (xa === xc) {
        p = 2.0 * xm * s;
        q = 1.0 - s;
      } else {
        const qa = fa / fc;
        const r = fb / fc;
        p = s * (2.0 * xm * qa * (qa - r) - (xb - xa) * (r - 1.0));
        q = (qa - 1.0) * (r - 1.0) * (s - 1.0);
      }
      if (p > 0.0) q = -q;
      p = Math.abs(p);
      const min1 = 3.0 * xm * q - Math.abs(tol1 * q);
      const min2 = Math.abs(e * q);
      if (2.0 * p < (min1 < min2 ? min1 : min2)) {
        e = d; d = p / q;
      } else {
        d = xm; e = d;
      }
    } else {
      d = xm; e = d;
    }
    xa = xb; fa = fb;
    if (Math.abs(d) > tol1) xb += d;
    else xb += xm >= 0.0 ? tol1 : -tol1;
    fb = evalDthAtK(theta, phi, rho, gamma, xb);
  }
  return xb;
}

// Integer count of grid indices i in [0, nk-1] with k_i in [kL, kR],
// where k_i = (2*i - (nk - 1)) / (nk / 2).
export function countIndicesInInterval(kL: number, kR: number, nk: number): number {
  const halfNk = 0.5 * nk;
  const M = nk - 1;
  const lo = Math.max(0, Math.ceil((halfNk * kL + M) * 0.5));
  const hi = Math.min(M, Math.floor((halfNk * kR + M) * 0.5));
  return hi >= lo ? hi - lo + 1 : 0;
}

function indexInIntervals(k: number, L: Float64Array, R: Float64Array, nInt: number): boolean {
  for (let idx = 0; idx < nInt; idx++) {
    if (k >= L[idx] && k <= R[idx]) return true;
  }
  return false;
}

const MIN_TMP = new Float64Array(2);

export function nunchiRowClassify(
  rowId: number,
  theta: number,
  thetaPrime: number,
  phi: number,
  rho: number,
  gamma: number,
  nk: number,
  ws: RowClassifyWorkspace,
): void {
  ws.nonFinite = 0;
  ws.boundsViol = 0;
  ws.selfMirrorMismatch = 0;
  ws.nBoundaryFixed = 0;

  if (!(theta > 0.0) || !(thetaPrime > 0.0) || !(phi > 0.0)) {
    ws.boundsViol = 1;
  }

  const oneMinusR2 = 1.0 - rho * rho;
  const invPhi = 1.0 / phi;
  const a = 0.5 * theta * oneMinusR2;
  const b = 0.5 * theta * phi;
  const m = -rho * invPhi;
  const sig = Math.sqrt(oneMinusR2) * invPhi;
  const sig2 = sig * sig;
  const bSig = b * sig;
  const bSig2 = b * sig2;
  const bInvSig = b / sig;
  const invTheta = 1.0 / theta;
  const halfGammaPhi = 0.5 * gamma * phi;

  const absRho = rho < 0.0 ? -rho : rho;
  ws.c1 = theta * phi * (1.0 + absRho);
  ws.c2 = ws.c1 * phi;

  // Closed wing limits & A2 check at k = +/- 1e12.
  const gInfNeg = wingLimitG(b, rho, -1);
  const gInfPos = wingLimitG(b, rho, 1);
  const gFarNeg = evalGAtK(a, b, rho, m, sig2, bSig2, -1e12);
  const gFarPos = evalGAtK(a, b, rho, m, sig2, bSig2, 1e12);
  const eNeg = Math.abs(gFarNeg - gInfNeg);
  const ePos = Math.abs(gFarPos - gInfPos);
  ws.a2WingErr = eNeg > ePos ? eNeg : ePos;
  if (!Number.isFinite(ws.a2WingErr)) ws.nonFinite++;

  // Step 2: 601-point u-space scan of g and d_theta w.
  const gScan = ws.gScan;
  const dScan = ws.dScan;
  let gMinGridVal = 1e300;
  let gMinGridQ = 0;
  let dMinGridVal = 1e300;
  let anyGNeg = false;
  let anyDNeg = false;

  for (let q = 0; q < U_SCAN_N; q++) {
    const sh = SINH_U[q];
    const ch = COSH_U[q];
    const k = m + sig * sh;
    const w = a + bSig * (rho * sh + ch);
    const ratio = rho + TANH_U[q];
    const w1 = b * ratio;
    const w2 = bInvSig * INV_COSH3_U[q];
    const invW = 1.0 / w;
    const t1 = 1.0 - 0.5 * k * w1 * invW;
    const g = t1 * t1 - 0.25 * w1 * w1 * (invW + 0.25) + 0.5 * w2;
    const dth = w * invTheta - halfGammaPhi * k * ratio;
    gScan[q] = g;
    dScan[q] = dth;
    if (w <= 0.0) ws.boundsViol++;
    if (g < gMinGridVal) {
      gMinGridVal = g;
      gMinGridQ = q;
    }
    if (g <= 0.0) anyGNeg = true;
    if (dth < dMinGridVal) dMinGridVal = dth;
    if (dth <= 0.0) anyDNeg = true;
  }

  // Refine global minimum & any near-zero local minima of g via Brent (|du| <= 1e-12).
  let bestG = gMinGridVal;
  let bestK = m + sig * SINH_U[gMinGridQ];
  let nNearMin = 0;
  let nGRoots = 0;
  const gRoots = ws.gRoots;
  const nearMinK = ws.nearMinK;

  // Check wing limits as potential global minimum.
  if (gInfNeg < bestG) {
    bestG = gInfNeg;
    bestK = -1e12;
  }
  if (gInfPos < bestG) {
    bestG = gInfPos;
    bestK = 1e12;
  }

  // Refine local minima in interior q = 1..599.
  const locThresh = Math.max(0.05, gMinGridVal + 0.02);
  for (let q = 1; q < U_SCAN_N - 1; q++) {
    const gq = gScan[q];
    if (gq <= gScan[q - 1] && gq <= gScan[q + 1]) {
      if (q === gMinGridQ || gq <= locThresh) {
        brentMinG(a, b, rho, m, sig, bSig, bInvSig, U_GRID[q - 1], U_GRID[q], U_GRID[q + 1], MIN_TMP);
        const uMin = MIN_TMP[0];
        const gMin = MIN_TMP[1];
        const kMin = m + sig * Math.sinh(uMin);
        if (gMin < bestG) {
          bestG = gMin;
          bestK = kMin;
        }
        if (Math.abs(gMin) <= NEAR_ZERO_MIN_TOL && nNearMin < 32) {
          nearMinK[nNearMin++] = kMin;
        }
        // Catch ultra-narrow negative valley strictly between positive scan points!
        if (gMin <= 0.0 && gScan[q - 1] > 0.0 && gq > 0.0 && gScan[q + 1] > 0.0) {
          anyGNeg = true;
          const kL = m + sig * SINH_U[q - 1];
          const kR = m + sig * SINH_U[q + 1];
          if (nGRoots < 62) {
            gRoots[nGRoots++] = brentRootG(a, b, rho, m, sig2, bSig2, kL, kMin, gScan[q - 1], gMin);
            gRoots[nGRoots++] = brentRootG(a, b, rho, m, sig2, bSig2, kMin, kR, gMin, gScan[q + 1]);
          }
        }
      }
    }
  }

  // Also refine sign changes of g across [u_0, u_600] and wings beyond |u|=12.
  const kScanLeft = m + sig * SINH_U[0];
  const kScanRight = m + sig * SINH_U[U_SCAN_N - 1];
  const leftWingNeg = gInfNeg < 0.0;
  const rightWingNeg = gInfPos < 0.0;

  if (anyGNeg || leftWingNeg || rightWingNeg) {
    // Check beyond left scan endpoint if sign differs from wing limit.
    if ((gScan[0] <= 0.0) !== leftWingNeg) {
      let kOut = kScanLeft;
      let gOut = gScan[0];
      let step = Math.abs(kScanLeft) + 10.0;
      for (let it = 0; it < 40; it++) {
        kOut -= step;
        gOut = evalGAtK(a, b, rho, m, sig2, bSig2, kOut);
        if ((gOut <= 0.0) === leftWingNeg) break;
        step *= 2.0;
      }
      if ((gOut <= 0.0) !== (gScan[0] <= 0.0) && nGRoots < 64) {
        gRoots[nGRoots++] = brentRootG(a, b, rho, m, sig2, bSig2, kOut, kScanLeft, gOut, gScan[0]);
      }
    }

    // Interior scan sign changes.
    for (let q = 0; q < U_SCAN_N - 1; q++) {
      const g0 = gScan[q];
      const g1 = gScan[q + 1];
      if ((g0 <= 0.0 && g1 > 0.0) || (g0 > 0.0 && g1 <= 0.0)) {
        const k0 = m + sig * SINH_U[q];
        const k1 = m + sig * SINH_U[q + 1];
        if (nGRoots < 64) {
          gRoots[nGRoots++] = brentRootG(a, b, rho, m, sig2, bSig2, k0, k1, g0, g1);
        }
      }
    }

    // Beyond right scan endpoint if sign differs from wing limit.
    if ((gScan[U_SCAN_N - 1] <= 0.0) !== rightWingNeg) {
      let kOut = kScanRight;
      let gOut = gScan[U_SCAN_N - 1];
      let step = Math.abs(kScanRight) + 10.0;
      for (let it = 0; it < 40; it++) {
        kOut += step;
        gOut = evalGAtK(a, b, rho, m, sig2, bSig2, kOut);
        if ((gOut <= 0.0) === rightWingNeg) break;
        step *= 2.0;
      }
      if ((gOut <= 0.0) !== (gScan[U_SCAN_N - 1] <= 0.0) && nGRoots < 64) {
        gRoots[nGRoots++] = brentRootG(a, b, rho, m, sig2, bSig2, kScanRight, kOut, gScan[U_SCAN_N - 1], gOut);
      }
    }
  }

  // Sort gRoots ascending (small n <= 64, insertion sort, zero allocation).
  for (let i = 1; i < nGRoots; i++) {
    const key = gRoots[i];
    let j = i - 1;
    while (j >= 0 && gRoots[j] > key) {
      gRoots[j + 1] = gRoots[j];
      j--;
    }
    gRoots[j + 1] = key;
  }

  // Deduplicate near-identical roots (within 1e-13).
  if (nGRoots > 1) {
    let wIdx = 1;
    for (let i = 1; i < nGRoots; i++) {
      if (gRoots[i] - gRoots[wIdx - 1] > 1e-13) {
        gRoots[wIdx++] = gRoots[i];
      }
    }
    nGRoots = wIdx;
  }

  // Build negative intervals for g <= 0 from sorted roots & leftWingNeg.
  let nGInt = 0;
  const gIntL = ws.gIntL;
  const gIntR = ws.gIntR;
  let curNeg = leftWingNeg;
  let curStart = -1e100;
  for (let i = 0; i < nGRoots; i++) {
    const r = gRoots[i];
    if (curNeg) {
      if (nGInt < 32) {
        gIntL[nGInt] = curStart;
        gIntR[nGInt] = r;
        nGInt++;
      }
      curNeg = false;
    } else {
      curStart = r;
      curNeg = true;
    }
  }
  if (curNeg && nGInt < 32) {
    gIntL[nGInt] = curStart;
    gIntR[nGInt] = 1e100;
    nGInt++;
  }
  // If no roots and scan was negative everywhere (e.g., g < 0 everywhere on R):
  if (nGRoots === 0 && (leftWingNeg || rightWingNeg || anyGNeg)) {
    gIntL[0] = -1e100;
    gIntR[0] = 1e100;
    nGInt = 1;
  }

  // Calendar roots & intervals for d_theta w <= 0.
  let nDRoots = 0;
  let nDInt = 0;
  const dRoots = ws.dRoots;
  const dIntL = ws.dIntL;
  const dIntR = ws.dIntR;
  if (anyDNeg) {
    for (let q = 0; q < U_SCAN_N - 1; q++) {
      const d0 = dScan[q];
      const d1 = dScan[q + 1];
      if ((d0 <= 0.0 && d1 > 0.0) || (d0 > 0.0 && d1 <= 0.0)) {
        const k0 = m + sig * SINH_U[q];
        const k1 = m + sig * SINH_U[q + 1];
        if (nDRoots < 64) {
          dRoots[nDRoots++] = brentRootDth(theta, phi, rho, gamma, k0, k1, d0, d1);
        }
      }
    }
    const leftDNeg = dScan[0] <= 0.0;
    let cDN = leftDNeg;
    let cDS = -1e100;
    for (let i = 0; i < nDRoots; i++) {
      const r = dRoots[i];
      if (cDN) {
        if (nDInt < 32) { dIntL[nDInt] = cDS; dIntR[nDInt] = r; nDInt++; }
        cDN = false;
      } else {
        cDS = r; cDN = true;
      }
    }
    if (cDN && nDInt < 32) { dIntL[nDInt] = cDS; dIntR[nDInt] = 1e100; nDInt++; }
    if (nDRoots === 0) { dIntL[0] = -1e100; dIntR[0] = 1e100; nDInt = 1; }
  }

  // Step 3: Exact integer counting of indices in [0, nk-1].
  let nCal = 0;
  for (let idx = 0; idx < nDInt; idx++) {
    nCal += countIndicesInInterval(dIntL[idx], dIntR[idx], nk);
  }
  let nBut = 0;
  for (let idx = 0; idx < nGInt; idx++) {
    const cG = countIndicesInInterval(gIntL[idx], gIntR[idx], nk);
    if (nDInt === 0) {
      nBut += cG;
    } else {
      // Subtract overlap with calendar intervals (calendar takes precedence).
      let ov = 0;
      for (let dIdx = 0; dIdx < nDInt; dIdx++) {
        const oL = gIntL[idx] > dIntL[dIdx] ? gIntL[idx] : dIntL[dIdx];
        const oR = gIntR[idx] < dIntR[dIdx] ? gIntR[idx] : dIntR[dIdx];
        if (oR >= oL) ov += countIndicesInInterval(oL, oR, nk);
      }
      nBut += cG - ov;
    }
  }
  let nOk = nk - nBut - nCal;

  // Step 4: Direct SSVI verification on +/- 3 indices around every root and near-zero local min.
  const halfNk = 0.5 * nk;
  const M = nk - 1;
  const kGridEdge = M / halfNk + 1e-4;
  let nChecked = 0;
  const checkedIdx = ws.checkedIdx;
  let nFixed = 0;

  const verifyNearK = (kVal: number): void => {
    if (kVal < -kGridEdge || kVal > kGridEdge) return;
    const iCenter = Math.round((halfNk * kVal + M) * 0.5);
    const iStart = iCenter - 3 < 0 ? 0 : iCenter - 3;
    const iEnd = iCenter + 3 > M ? M : iCenter + 3;
    for (let i = iStart; i <= iEnd; i++) {
      let seen = false;
      for (let s = 0; s < nChecked; s++) {
        if (checkedIdx[s] === i) { seen = true; break; }
      }
      if (seen) continue;
      if (nChecked < 512) checkedIdx[nChecked++] = i;
      const ki = (2 * i - M) / halfNk;
      let pred = 0;
      if (nDInt > 0 && indexInIntervals(ki, dIntL, dIntR, nDInt)) pred = 2;
      else if (nGInt > 0 && indexInIntervals(ki, gIntL, gIntR, nGInt)) pred = 1;
      const actual = evalCellClassSSVI(theta, phi, rho, gamma, ki);
      if (actual !== pred) {
        if (pred === 0) nOk--; else if (pred === 1) nBut--; else nCal--;
        if (actual === 0) nOk++; else if (actual === 1) nBut++; else nCal++;
        nFixed++;
      }
    }
  };

  for (let i = 0; i < nGRoots; i++) verifyNearK(gRoots[i]);
  for (let i = 0; i < nDRoots; i++) verifyNearK(dRoots[i]);
  for (let i = 0; i < nNearMin; i++) verifyNearK(nearMinK[i]);

  if (nOk + nBut + nCal !== nk || nOk < 0 || nBut < 0 || nCal < 0) {
    ws.boundsViol++;
  }

  // Self-mirror check when rho === 0 (H9): intervals must be symmetric around k = 0.
  if (rho === 0.0 && nGInt > 0) {
    for (let idx = 0; idx < nGInt; idx++) {
      const mIdx = nGInt - 1 - idx;
      const cA = countIndicesInInterval(gIntL[idx], gIntR[idx], nk);
      const cB = countIndicesInInterval(-gIntR[mIdx], -gIntL[mIdx], nk);
      if (cA !== cB) ws.selfMirrorMismatch++;
    }
  }

  const detNegR = (bestG <= 0.0 || leftWingNeg || rightWingNeg || nBut > 0) ? 1 : 0;
  const detWing = (leftWingNeg || rightWingNeg) ? 1 : 0;

  ws.nOk = nOk;
  ws.nButterfly = nBut;
  ws.nCalendar = nCal;
  ws.gMinDet = bestG;
  ws.kGminDet = bestK;
  ws.rootsG = nGRoots;
  ws.rootsDtw = nDRoots;
  ws.detNegR = detNegR;
  ws.detWing = detWing;
  ws.nBoundaryFixed = nFixed;

  if (!Number.isFinite(bestG) || !Number.isFinite(bestK)) ws.nonFinite++;

  // Canonical row FNV-1a 64-bit digest (SPEC Section 4).
  const h = ws.hasher;
  h.reset();
  h.updateInt(rowId); h.updateByte(124);
  h.updateInt(nOk); h.updateByte(124);
  h.updateInt(nBut); h.updateByte(124);
  h.updateInt(nCal); h.updateByte(124);
  h.updateHexDouble(bestG); h.updateByte(124);
  h.updateHexDouble(bestK); h.updateByte(124);
  h.updateInt(nGRoots); h.updateByte(124);
  h.updateInt(nDRoots); h.updateByte(124);
  h.updateInt(detNegR); h.updateByte(124);
  h.updateInt(detWing); h.updateByte(124);
  h.updateInt(nFixed); h.updateByte(10);
  ws.digestHi = h.hi;
  ws.digestLo = h.lo;
}
