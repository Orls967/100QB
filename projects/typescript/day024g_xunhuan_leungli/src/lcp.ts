// Layer B: Numerical liquidation threshold via tridiagonal finite-difference LCP
// -(L - kappa) V >= 0, V >= z - cHat on z in [cHat - 6; z* + 4], solved exactly with O(N) Brennan-Schwartz
// (with PSOR 1e-14 fallback & selftest cross-verification) in Float64Array.
import { evalFTildeScaled } from './ou_fundamental.js';
import { ClassRecord } from './threshold.js';

export const LCP_DZS = [0.02, 0.01, 0.005, 0.0025];

export interface ThresholdLcpResult {
  classId: number;
  dz: number;
  nGrid: number;
  zMin: number;
  zMax: number;
  zStar: number;
  zNum: number;
  zRaw: number;
  absErr: number;
  gridCellErr: number;
  lcpResidual: number;
  leftBcValue: number;
  vAtOrigin: number;
}

export interface LayerBResult {
  rows: ThresholdLcpResult[];
  maxA5GridErr: number;
  h5PassCount: number;
  h5Slopes: number[];
}

function buildLcpSystem(
  kappa: number,
  cHat: number,
  zStar: number,
  fStarScaled: number,
  shiftStar: number,
  dz: number
): {
  nGrid: number;
  z: Float64Array;
  payoff: Float64Array;
  sub: Float64Array;
  diag: Float64Array;
  sup: Float64Array;
  vLeft: number;
  vRight: number;
} {
  const zMin = cHat - 6.0;
  const zMax = zStar + 4.0;
  const nGrid = Math.ceil((zMax - zMin) / dz);
  const z = new Float64Array(nGrid + 1);
  const payoff = new Float64Array(nGrid + 1);
  for (let i = 0; i <= nGrid; i++) {
    const zi = zMin + i * dz;
    z[i] = zi;
    payoff[i] = zi - cHat;
  }
  // Left boundary condition from exact F_tilde asymptotic: V(z_min) = (z* - cHat) * F_tilde(z_min) / F_tilde(z*)
  const leftF = evalFTildeScaled(kappa, zMin, 0, 1e-14);
  const vLeft = (zStar - cHat) * (leftF.val / fStarScaled) * Math.exp(leftF.shift - shiftStar);
  const vRight = z[nGrid] - cHat;

  const invDz2 = 1.0 / (dz * dz);
  const inv2Dz = 1.0 / (2.0 * dz);
  const sub = new Float64Array(nGrid + 1);
  const diag = new Float64Array(nGrid + 1);
  const sup = new Float64Array(nGrid + 1);

  // -V'' + z V' + kappa V = 0 => (-1/h^2 - z/(2h)) V_{i-1} + (2/h^2 + kappa) V_i + (-1/h^2 + z/(2h)) V_{i+1} = 0
  for (let i = 1; i < nGrid; i++) {
    const zi = z[i];
    sub[i] = -invDz2 - zi * inv2Dz;
    diag[i] = 2.0 * invDz2 + kappa;
    sup[i] = -invDz2 + zi * inv2Dz;
  }
  return { nGrid, z, payoff, sub, diag, sup, vLeft, vRight };
}

function extractZNum(z: Float64Array, payoff: Float64Array, u: Float64Array, nGrid: number, dz: number): { zRaw: number; zNum: number } {
  let iStop = nGrid;
  for (let i = 1; i <= nGrid; i++) {
    const scale = Math.max(1.0, Math.abs(payoff[i]), Math.abs(u[i]));
    if (u[i] - payoff[i] <= 1e-12 * scale) {
      iStop = i;
      break;
    }
  }
  const zRaw = z[iStop];
  let zNum = zRaw;
  if (iStop >= 3) {
    // Linear secant refinement of g(z) = u(z) - (z - cHat) across the last two continuation nodes
    const g2 = u[iStop - 2] - payoff[iStop - 2];
    const g1 = u[iStop - 1] - payoff[iStop - 1];
    const denom = g2 - g1;
    if (denom > 1e-15 && g1 > 0.0) {
      const frac = Math.min(1.0, Math.max(0.0, g1 / denom));
      zNum = z[iStop - 1] + dz * frac;
    }
  }
  return { zRaw, zNum };
}

function computeLcpResidual(
  nGrid: number,
  sub: Float64Array,
  diag: Float64Array,
  sup: Float64Array,
  u: Float64Array,
  payoff: Float64Array
): number {
  let maxRes = 0.0;
  for (let i = 1; i < nGrid; i++) {
    const lu = sub[i] * u[i - 1] + diag[i] * u[i] + sup[i] * u[i + 1];
    const gap = u[i] - payoff[i];
    // Complementarity: lu >= 0, gap >= 0, min(lu, gap) = 0
    const comp = Math.abs(Math.min(lu, gap));
    const negLu = lu < 0.0 ? -lu : 0.0;
    const negGap = gap < 0.0 ? -gap : 0.0;
    const r = Math.max(comp, negLu, negGap);
    if (r > maxRes) maxRes = r;
  }
  return maxRes;
}

// Independent PSOR solver (tolerance 1e-14) for selftest cross-verification & fallback.
export function solveThresholdLCPPSOR(
  cls: ClassRecord,
  dz: number,
  tol = 1e-14,
  maxIter = 250000
): ThresholdLcpResult {
  const sys = buildLcpSystem(cls.kappa, cls.cHat, cls.zStar, cls.fStarScaled, cls.shiftStar, dz);
  const { nGrid, z, payoff, sub, diag, sup, vLeft, vRight } = sys;
  const u = new Float64Array(nGrid + 1);
  u[0] = vLeft;
  u[nGrid] = vRight;
  for (let i = 1; i < nGrid; i++) {
    u[i] = Math.max(payoff[i], vLeft);
  }
  const omega = 1.65;
  for (let it = 0; it < maxIter; it++) {
    let maxDiff = 0.0;
    for (let i = 1; i < nGrid; i++) {
      const rhs = -(sub[i] * u[i - 1] + sup[i] * u[i + 1]);
      let cand = (1.0 - omega) * u[i] + omega * (rhs / diag[i]);
      if (cand < payoff[i]) cand = payoff[i];
      const d = Math.abs(cand - u[i]);
      if (d > maxDiff) maxDiff = d;
      u[i] = cand;
    }
    if (maxDiff < tol) break;
  }
  const { zRaw, zNum } = extractZNum(z, payoff, u, nGrid, dz);
  const lcpResidual = computeLcpResidual(nGrid, sub, diag, sup, u, payoff);
  const absErr = Math.abs(zNum - cls.zStar);
  const idx0 = Math.min(nGrid, Math.max(0, Math.round((0.0 - z[0]) / dz)));
  return {
    classId: cls.classId,
    dz,
    nGrid,
    zMin: z[0],
    zMax: z[nGrid],
    zStar: cls.zStar,
    zNum,
    zRaw,
    absErr,
    gridCellErr: absErr / dz,
    lcpResidual,
    leftBcValue: vLeft,
    vAtOrigin: u[idx0],
  };
}

// Exact O(N) Brennan-Schwartz direct tridiagonal LCP solver (stopping region on the upper side [iStop, N]).
export function solveThresholdLCP(cls: ClassRecord, dz: number): ThresholdLcpResult {
  const sys = buildLcpSystem(cls.kappa, cls.cHat, cls.zStar, cls.fStarScaled, cls.shiftStar, dz);
  const { nGrid, z, payoff, sub, diag, sup, vLeft, vRight } = sys;

  // Forward elimination from i = 1 to nGrid - 1 eliminating lower diagonal sub[i]
  const cMod = new Float64Array(nGrid);
  const dMod = new Float64Array(nGrid);
  // i = 1: diag[1] u[1] + sup[1] u[2] = -sub[1] * vLeft
  cMod[1] = sup[1] / diag[1];
  dMod[1] = (-sub[1] * vLeft) / diag[1];
  for (let i = 2; i < nGrid; i++) {
    const denom = diag[i] - sub[i] * cMod[i - 1];
    cMod[i] = sup[i] / denom;
    dMod[i] = (-sub[i] * dMod[i - 1]) / denom;
  }

  // Backward substitution from nGrid - 1 down to 1 with projection onto payoff obstacle
  const u = new Float64Array(nGrid + 1);
  u[0] = vLeft;
  u[nGrid] = vRight;
  for (let i = nGrid - 1; i >= 1; i--) {
    const val = dMod[i] - cMod[i] * u[i + 1];
    u[i] = val > payoff[i] ? val : payoff[i];
  }

  const lcpResidual = computeLcpResidual(nGrid, sub, diag, sup, u, payoff);
  if (lcpResidual > 1e-8) {
    return solveThresholdLCPPSOR(cls, dz, 1e-14, 250000);
  }

  const { zRaw, zNum } = extractZNum(z, payoff, u, nGrid, dz);
  const absErr = Math.abs(zNum - cls.zStar);
  const idx0 = Math.min(nGrid, Math.max(0, Math.round((0.0 - z[0]) / dz)));
  return {
    classId: cls.classId,
    dz,
    nGrid,
    zMin: z[0],
    zMax: z[nGrid],
    zStar: cls.zStar,
    zNum,
    zRaw,
    absErr,
    gridCellErr: absErr / dz,
    lcpResidual,
    leftBcValue: vLeft,
    vAtOrigin: u[idx0],
  };
}

export function olsSlope(xs: number[], ys: number[]): number {
  const n = xs.length;
  let mx = 0.0;
  let my = 0.0;
  for (let i = 0; i < n; i++) {
    mx += xs[i];
    my += ys[i];
  }
  mx /= n;
  my /= n;
  let num = 0.0;
  let den = 0.0;
  for (let i = 0; i < n; i++) {
    const dx = xs[i] - mx;
    num += dx * (ys[i] - my);
    den += dx * dx;
  }
  return den > 0 ? num / den : 0.0;
}

export function runLayerBLcp(s12Classes: ClassRecord[]): LayerBResult {
  const rows: ThresholdLcpResult[] = [];
  const h5Slopes: number[] = [];
  let maxA5GridErr = 0.0;
  let h5PassCount = 0;

  for (let ci = 0; ci < s12Classes.length; ci++) {
    const cls = s12Classes[ci];
    const logDz: number[] = [];
    const logErr: number[] = [];
    for (let di = 0; di < LCP_DZS.length; di++) {
      const dz = LCP_DZS[di];
      const res = solveThresholdLCP(cls, dz);
      rows.push(res);
      logDz.push(Math.log(dz));
      logErr.push(Math.log(Math.max(res.absErr, 1e-16)));
      if (di === LCP_DZS.length - 1 && res.gridCellErr > maxA5GridErr) {
        maxA5GridErr = res.gridCellErr;
      }
    }
    const slope = olsSlope(logDz, logErr);
    h5Slopes.push(slope);
    if (slope >= 0.8 && slope <= 2.2) h5PassCount++;
  }

  return { rows, maxA5GridErr, h5PassCount, h5Slopes };
}
