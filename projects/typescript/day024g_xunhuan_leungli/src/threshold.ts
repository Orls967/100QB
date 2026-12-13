// Grid integer coordinate helpers, Brent & golden-section solvers for z*, class evaluator (A1-A4, H6), and S12 selector.
import {
  evalFTildeByOdeRK45,
  evalFTildePairScaled,
  evalFTildeScaled,
  evalFTildeTripleScaled,
} from './ou_fundamental.js';

export const FULL_NK = 150;
export const FULL_NC = 150;
export const FULL_NT = 1500;
export const FULL_NS = 900;
export const FULL_CLASSES = FULL_NK * FULL_NC; // 22,500
export const FULL_BLOCKS = FULL_CLASSES * FULL_NT; // 33,750,000
export const FULL_ROWS_PER_BLOCK = FULL_NS; // 900
export const FULL_ROWS = FULL_BLOCKS * FULL_ROWS_PER_BLOCK; // 30,375,000,000

export function kappaAt(ik: number): number { return (ik + 1) / 100.0; }
export function cHatAt(ic: number): number { return (ic - 75) / 25.0; }
export function thetaAt(it: number): number { return (it - 750) / 1500.0; }
export function sAt(is: number): number { return (is + 1) / 2.0; }

export function encodeClassId(ik: number, ic: number): number {
  return ik * FULL_NC + ic;
}

export function decodeClassId(classId: number): { ik: number; ic: number } {
  const ik = Math.floor(classId / FULL_NC);
  const ic = classId - ik * FULL_NC;
  return { ik, ic };
}

export function encodeBlockId(ik: number, ic: number, it: number): number {
  return (ik * FULL_NC + ic) * FULL_NT + it;
}

export function decodeBlockId(blockId: number): { ik: number; ic: number; it: number } {
  const classId = Math.floor(blockId / FULL_NT);
  const it = blockId - classId * FULL_NT;
  const { ik, ic } = decodeClassId(classId);
  return { ik, ic, it };
}

export function encodeRowId(ik: number, ic: number, it: number, is: number): number {
  return ((ik * FULL_NC + ic) * FULL_NT + it) * FULL_NS + is;
}

export function decodeRowId(rowId: number): { ik: number; ic: number; it: number; is: number } {
  const blockId = Math.floor(rowId / FULL_NS);
  const is = rowId - blockId * FULL_NS;
  const { ik, ic, it } = decodeBlockId(blockId);
  return { ik, ic, it, is };
}

export interface ClassRecord {
  classId: number;
  ik: number;
  ic: number;
  kappa: number;
  cHat: number;
  zStar: number;
  fStarScaled: number;
  f1StarScaled: number;
  f2StarScaled: number;
  shiftStar: number;
  odeResidMax: number;
  a2Err: number;
  a3RelErr: number; // -1 if not checked for this class
  goldenDiff: number;
  h6Viol: number;
  vppRatio: number; // (z* - cHat) * F''(z*) / F(z*), so V''_ext(b*) = s * vppRatio
}

// Solves F_tilde(z*) - (z* - cHat) F_tilde'(z*) = 0 for z* > cHat via Brent's method.
export function solveZStarBrent(kappa: number, cHat: number, warmZ?: number): number {
  const gFn = (z: number): number => {
    const p = evalFTildePairScaled(kappa, z, 1e-14);
    return p.f0 - (z - cHat) * p.f1;
  };

  let a: number;
  let b: number;
  let fa: number;
  let fb: number;

  if (warmZ !== undefined && warmZ > cHat + 1e-6) {
    const fw = gFn(warmZ);
    if (fw > 0.0) {
      a = warmZ;
      fa = fw;
      let step = 0.08;
      b = a + step;
      fb = gFn(b);
      while (fb > 0.0) {
        a = b; fa = fb;
        step *= 2.0;
        b = a + step;
        fb = gFn(b);
      }
    } else {
      b = warmZ;
      fb = fw;
      let step = 0.08;
      a = Math.max(cHat, b - step);
      fa = gFn(a);
      while (fa < 0.0 && a > cHat) {
        b = a; fb = fa;
        step *= 2.0;
        a = Math.max(cHat, b - step);
        fa = gFn(a);
      }
    }
  } else {
    a = cHat;
    fa = gFn(a); // > 0
    let step = 0.5;
    b = Math.max(cHat + 0.5, 1.0);
    fb = gFn(b);
    while (fb > 0.0) {
      a = b; fa = fb;
      step *= 1.8;
      b = a + step;
      fb = gFn(b);
    }
  }

  let cPt = a; let fc = fa;
  let d = b - a; let e = d;
  for (let iter = 0; iter < 100; iter++) {
    if ((fb > 0 && fc > 0) || (fb < 0 && fc < 0)) {
      cPt = a; fc = fa; d = b - a; e = d;
    }
    if (Math.abs(fc) < Math.abs(fb)) {
      a = b; b = cPt; cPt = a;
      fa = fb; fb = fc; fc = fa;
    }
    const tol = 2.0 * 2.220446049250313e-16 * Math.abs(b) + 1e-15;
    const xm = 0.5 * (cPt - b);
    if (Math.abs(xm) <= tol || fb === 0.0) return b;
    if (Math.abs(e) >= tol && Math.abs(fa) > Math.abs(fb)) {
      const s = fb / fa;
      let p: number; let q: number;
      if (a === cPt) {
        p = 2.0 * xm * s;
        q = 1.0 - s;
      } else {
        const q0 = fa / fc;
        const r0 = fb / fc;
        p = s * (2.0 * xm * q0 * (q0 - r0) - (b - a) * (r0 - 1.0));
        q = (q0 - 1.0) * (r0 - 1.0) * (s - 1.0);
      }
      if (p > 0) q = -q;
      p = Math.abs(p);
      if (2.0 * p < Math.min(3.0 * xm * q - Math.abs(tol * q), Math.abs(e * q))) {
        e = d; d = p / q;
      } else {
        d = xm; e = d;
      }
    } else {
      d = xm; e = d;
    }
    a = b; fa = fb;
    b += Math.abs(d) > tol ? d : xm > 0 ? tol : -tol;
    fb = gFn(b);
  }
  return b;
}

// Independent golden-section maximization of J(z) = ln(z - cHat) - ln F_tilde(z) for A4.
export function solveZStarGolden(kappa: number, cHat: number, bracketHint?: number): number {
  const obj = (z: number): number => {
    const s = evalFTildeScaled(kappa, z, 0, 1e-13);
    return Math.log(z - cHat) - (Math.log(s.val) + s.shift);
  };
  let lo: number;
  let hi: number;
  if (bracketHint !== undefined && bracketHint > cHat + 1e-4) {
    lo = Math.max(cHat + 1e-6, bracketHint - 0.4);
    hi = bracketHint + 0.4;
  } else {
    lo = cHat + 1e-6;
    hi = Math.max(cHat + 2.0, 4.0);
    while (obj(hi) > obj(hi - 0.5)) hi += 2.0;
  }

  const phi = 0.5 * (Math.sqrt(5.0) - 1.0); // 0.6180339887498949
  let x1 = hi - phi * (hi - lo);
  let x2 = lo + phi * (hi - lo);
  let f1 = obj(x1);
  let f2 = obj(x2);

  for (let iter = 0; iter < 85; iter++) {
    if (f1 < f2) {
      lo = x1;
      x1 = x2;
      f1 = f2;
      x2 = lo + phi * (hi - lo);
      f2 = obj(x2);
    } else {
      hi = x2;
      x2 = x1;
      f2 = f1;
      x1 = hi - phi * (hi - lo);
      f1 = obj(x1);
    }
    if (hi - lo <= 1e-10 * Math.max(1.0, Math.abs(0.5 * (lo + hi)))) break;
  }
  return 0.5 * (lo + hi);
}

export function solveSingleClass(
  ik: number,
  ic: number,
  warmZStar: number | undefined,
  checkA3: boolean,
  checkGolden: boolean
): ClassRecord {
  const classId = encodeClassId(ik, ic);
  const kappa = kappaAt(ik);
  const cHat = cHatAt(ic);
  const zStar = solveZStarBrent(kappa, cHat, warmZStar);
  const trip = evalFTildeTripleScaled(kappa, zStar, 1e-14);

  // A2: threshold & smooth fit identity
  const cond1 = Math.abs(trip.f0 - (zStar - cHat) * trip.f1) / trip.f0;
  const vpBStar = ((zStar - cHat) * trip.f1) / trip.f0;
  const cond2 = Math.abs(vpBStar - 1.0);
  const a2Err = Math.max(cond1, cond2);

  // A1: ODE residual at 9 points z in [cHat - 3; z* + 1]
  const zMinA1 = cHat - 3.0;
  const zMaxA1 = zStar + 1.0;
  const zPts = new Float64Array(9);
  const qVals = new Float64Array(9);
  let odeResidMax = 0.0;
  for (let m = 0; m < 9; m++) {
    const zm = zMinA1 + ((zMaxA1 - zMinA1) * m) / 8.0;
    zPts[m] = zm;
    const t = evalFTildeTripleScaled(kappa, zm, 1e-14);
    qVals[m] = t.f0;
    // |F'' - z F' - kappa F| / max(1, |F|) using unscaled denominator max(exp(-shift), |f0|)
    const denom = Math.max(Math.exp(-t.shift), Math.abs(t.f0));
    const resid = Math.abs(t.f2 - zm * t.f1 - kappa * t.f0) / denom;
    if (resid > odeResidMax) odeResidMax = resid;
  }

  // A3: independent RK45 ODE integration from left asymptotic on every 10th class
  let a3RelErr = -1.0;
  if (checkA3) {
    const rkVals = evalFTildeByOdeRK45(kappa, zPts);
    let maxRel = 0.0;
    for (let m = 0; m < 9; m++) {
      const rel = Math.abs(qVals[m] - rkVals[m]) / Math.max(1e-300, Math.abs(qVals[m]));
      if (rel > maxRel) maxRel = rel;
    }
    a3RelErr = maxRel;
  }

  // A4: independent golden-section check (no warm hint from Brent)
  const goldenDiff = checkGolden ? Math.abs(zStar - solveZStarGolden(kappa, cHat)) : 0.0;

  // H6: global optimality (b - c)/F(b) maximized at b* over 61 thresholds z = z* + 0.05*j, j=-30..30 (z > cHat)
  // Compare ln((z - cHat)/F(z)) <= ln((z* - cHat)/F(z*)) + 1e-13 (equivalent to ratio <= 1 + 1e-13)
  const logOpt = Math.log(zStar - cHat) - (Math.log(trip.f0) + trip.shift);
  let h6Viol = 0;
  for (let j = -30; j <= 30; j++) {
    if (j === 0) continue;
    const zCand = zStar + 0.05 * j;
    if (zCand <= cHat + 1e-12) continue;
    const sc = evalFTildeScaled(kappa, zCand, 0, 1e-14);
    const logCand = Math.log(zCand - cHat) - (Math.log(sc.val) + sc.shift);
    if (logCand - logOpt > 1e-13) {
      h6Viol++;
    }
  }

  const vppRatio = ((zStar - cHat) * trip.f2) / trip.f0;

  return {
    classId,
    ik,
    ic,
    kappa,
    cHat,
    zStar,
    fStarScaled: trip.f0,
    f1StarScaled: trip.f1,
    f2StarScaled: trip.f2,
    shiftStar: trip.shift,
    odeResidMax,
    a2Err,
    a3RelErr,
    goldenDiff,
    h6Viol,
    vppRatio,
  };
}

export function selectS12Classes(zStarTable: Float64Array): { sValidCount: number; s12ClassIds: number[] } {
  const valid: number[] = [];
  for (let ik = 4; ik < FULL_NK; ik++) {
    for (let ic = 0; ic < FULL_NC; ic++) {
      const cid = ik * FULL_NC + ic;
      const zs = zStarTable[cid];
      if (zs >= 0.2 && zs <= 3.0) {
        valid.push(cid);
      }
    }
  }
  const s12: number[] = [];
  const nv = valid.length;
  if (nv >= 12) {
    for (let i = 0; i < 12; i++) {
      s12.push(valid[Math.floor((i * (nv - 1)) / 11)]);
    }
  } else {
    for (let i = 0; i < nv; i++) s12.push(valid[i]);
  }
  return { sValidCount: nv, s12ClassIds: s12 };
}
