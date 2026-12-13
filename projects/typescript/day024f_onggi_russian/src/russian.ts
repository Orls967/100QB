// Shepp-Shiryaev perpetual Russian option closed-form kernel, grid indexing,
// Brent independent boundary verifier (A4), and locked S12 selection.

import { ulpDouble } from './special.js';

export const FULL_NR = 75;
export const FULL_ND = 36;
export const FULL_NS = 150;
export const FULL_NL = 300;
export const FULL_BLOCKS = FULL_NR * FULL_ND; // 2,700
export const FULL_ROWS_PER_BLOCK = FULL_NS * FULL_NL; // 45,000
export const FULL_ROWS = FULL_BLOCKS * FULL_ROWS_PER_BLOCK; // 121,500,000
export const Y_MAX = 5.0;
export const B_MAX_GRID = Math.exp(Y_MAX); // e^5 ~= 148.4131591

// Integer basis-point grids (no floating accumulation).
export function rBpAt(ir: number): number { return 20 * ir; }
export function deltaBpAt(id: number): number { return 25 * id; }
export function sigmaBpAt(is: number): number { return 40 * (is + 1); }
export function lambdaBpAt(il: number): number { return 5 * (il + 1); }

export function encodeBlockId(ir: number, id: number): number {
  return ir * FULL_ND + id;
}

export function decodeBlockId(blockId: number): { ir: number; id: number } {
  const ir = Math.floor(blockId / FULL_ND);
  const id = blockId - ir * FULL_ND;
  return { ir, id };
}

export function encodeRowId(ir: number, id: number, is: number, il: number): number {
  return ((ir * FULL_ND + id) * FULL_NS + is) * FULL_NL + il;
}

export function decodeRowId(rowId: number): { ir: number; id: number; is: number; il: number } {
  const il = rowId % FULL_NL;
  let t = (rowId - il) / FULL_NL;
  const is = t % FULL_NS;
  t = (t - is) / FULL_NS;
  const id = t % FULL_ND;
  const ir = (t - id) / FULL_ND;
  return { ir, id, is, il };
}

export interface RussianSolution {
  muBp: number;
  betaBp: number;
  sigBp: number;
  mu: number;
  beta: number;
  sig: number;
  gamma1: number;
  gamma2: number;
  u2: number; // exact gamma2 - 1 > 0
  yStar: number;
  bStar: number;
  v1: number; // u2 / (gamma2 - gamma1)
  v2: number; // (1 - gamma1) / (gamma2 - gamma1)
  w1: number; // gamma1 * v1
  w2: number; // gamma2 * v2
  hSecondAtBStar: number; // 2*(mu + beta) / (sig^2 * bStar)
  vAt1: number; // V(1) = V_{b*}(1)
  fuzzyPred: number; // 2 * sqrt(8 * ulp(b*) / h''(b*)) / (b* * dy)
}

// Compute all closed-form Shepp-Shiryaev quantities strictly from the integer triple (muBp, betaBp, sigBp).
// Guarantees PLB_REPARAM bit-identity across all (r, delta, lambda) yielding identical (muBp, betaBp).
export function solveRussianFromBp(muBp: number, betaBp: number, sigBp: number, dy: number): RussianSolution {
  const mu = muBp / 10000.0;
  const beta = betaBp / 10000.0;
  const sig = sigBp / 10000.0;
  const s2 = sig * sig;

  const p = mu / s2 + 0.5;
  const q = (2.0 * beta) / s2;
  const disc = Math.hypot(p, Math.sqrt(q));

  let gamma1: number;
  let gamma2: number;
  if (p >= 0.0) {
    gamma2 = p + disc;
    gamma1 = -q / gamma2;
  } else {
    gamma1 = p - disc;
    gamma2 = -q / gamma1;
  }

  // Cancellation-free u2 = gamma2 - 1 > 0 using muBp + betaBp = rBp + lambdaBp > 0.
  const p1 = 0.5 - mu / s2;
  const q1 = (2.0 * (muBp + betaBp)) / (10000.0 * s2);
  const disc1 = Math.hypot(p1, Math.sqrt(q1));
  const u2 = p1 <= 0.0 ? -p1 + disc1 : q1 / (p1 + disc1);

  const gDiff = gamma2 - gamma1;
  const yStar = (Math.log1p(1.0 / u2) + Math.log1p(1.0 / -gamma1)) / gDiff;
  const bStar = Math.exp(yStar);

  const v1 = u2 / gDiff;
  const v2 = (1.0 - gamma1) / gDiff;
  const w1 = gamma1 * v1;
  const w2 = gamma2 * v2;

  const hSecondAtBStar = ((1.0 - gamma1) * u2) / bStar;
  const vAt1 = evalPolicyValueAt1(gamma1, gamma2, u2, yStar);
  const ulpB = ulpDouble(bStar);
  const fuzzyPred = (2.0 * Math.sqrt((8.0 * ulpB) / hSecondAtBStar)) / (bStar * dy);

  return {
    muBp,
    betaBp,
    sigBp,
    mu,
    beta,
    sig,
    gamma1,
    gamma2,
    u2,
    yStar,
    bStar,
    v1,
    v2,
    w1,
    w2,
    hSecondAtBStar,
    vAt1,
    fuzzyPred,
  };
}

export function solveRussianFromRowId(rowId: number, dy: number): RussianSolution {
  const { ir, id, is, il } = decodeRowId(rowId);
  const rBp = rBpAt(ir);
  const dBp = deltaBpAt(id);
  const sBp = sigmaBpAt(is);
  const lBp = lambdaBpAt(il);
  return solveRussianFromBp(rBp - dBp, lBp + dBp, sBp, dy);
}

// Shifted overflow-free evaluation of V_ext(e^y) / e^y and h'(e^y) = V'_ext(e^y) - 1.
export function evalHPrimeAtY(sol: RussianSolution, y: number): number {
  const dy = y - sol.yStar;
  return sol.w1 * Math.exp((sol.gamma1 - 1.0) * dy) + sol.w2 * Math.exp(sol.u2 * dy) - 1.0;
}

export function evalVExtOverPsiAtY(sol: RussianSolution, y: number): number {
  const dy = y - sol.yStar;
  return sol.v1 * Math.exp((sol.gamma1 - 1.0) * dy) + sol.v2 * Math.exp(sol.u2 * dy);
}

export function evalVExtAtPsi(sol: RussianSolution, psi: number): number {
  if (psi >= sol.bStar) return psi;
  const dy = Math.log(psi) - sol.yStar;
  return psi * (sol.v1 * Math.exp((sol.gamma1 - 1.0) * dy) + sol.v2 * Math.exp(sol.u2 * dy));
}

export function evalVExtAllAtY(sol: RussianSolution, y: number): { v: number; vp: number; vpp: number; psi: number } {
  const psi = Math.exp(y);
  const dy = y - sol.yStar;
  const e1 = Math.exp((sol.gamma1 - 1.0) * dy);
  const e2 = Math.exp(sol.u2 * dy);
  const v = psi * (sol.v1 * e1 + sol.v2 * e2);
  const vp = sol.w1 * e1 + sol.w2 * e2;
  const vpp = (sol.w1 * (sol.gamma1 - 1.0) * e1 + sol.w2 * sol.u2 * e2) / psi;
  return { v, vp, vpp, psi };
}

// Threshold stopping policy value V_b(1) for threshold b = e^{yB} (reflection + value matching only).
export function evalPolicyValueAt1(gamma1: number, gamma2: number, u2: number, yB: number): number {
  if (yB <= 0.0) return 1.0;
  const arg2 = u2 * yB;
  if (arg2 > 700.0) return 0.0;
  const arg1 = (gamma1 - 1.0) * yB;
  const denom = gamma2 * Math.exp(arg1) + (-gamma1) * Math.exp(arg2);
  return (gamma2 - gamma1) / denom;
}

// Anchor A1: max relative characteristic root residual & Vieta identities.
export function evalA1Error(sol: RussianSolution): number {
  const { mu, beta, sig, gamma1, gamma2 } = sol;
  const halfS2 = 0.5 * sig * sig;
  const scale = Math.max(1.0, beta);
  const r1 = Math.abs(halfS2 * gamma1 * (gamma1 - 1.0) - mu * gamma1 - beta) / Math.max(scale, halfS2 * gamma1 * gamma1);
  const r2 = Math.abs(halfS2 * gamma2 * (gamma2 - 1.0) - mu * gamma2 - beta) / Math.max(scale, halfS2 * gamma2 * gamma2);
  const prodExp = (-2.0 * beta) / (sig * sig);
  const sumExp = 1.0 + (2.0 * mu) / (sig * sig);
  const vProd = Math.abs(gamma1 * gamma2 - prodExp) / Math.max(1.0, Math.abs(prodExp));
  const vSum = Math.abs(gamma1 + gamma2 - sumExp) / Math.max(1.0, Math.abs(sumExp));
  return Math.max(r1, r2, vProd, vSum);
}

// Anchor A2: max boundary condition residual |V(b*)/b* - 1|, |V'(b*) - 1|, |V'(1)|.
export function evalA2Error(sol: RussianSolution): number {
  if (!Number.isFinite(sol.bStar)) return 0.0;
  const eVal = Math.abs(sol.v1 + sol.v2 - 1.0);
  const eSf = Math.abs(sol.w1 + sol.w2 - 1.0);
  const vp1 = sol.w1 * Math.exp((1.0 - sol.gamma1) * sol.yStar) + sol.w2 * Math.exp(-sol.u2 * sol.yStar);
  const eRef = Math.abs(vp1);
  return Math.max(eVal, eSf, eRef);
}

// Anchor A3: max relative PDE residual at 9 evenly spaced psi in [1, b*].
export function evalA3PdeResidual(sol: RussianSolution): number {
  const { mu, beta, sig, bStar } = sol;
  const halfS2 = 0.5 * sig * sig;
  let maxErr = 0.0;
  for (let k = 1; k <= 9; k++) {
    const psi = 1.0 + ((bStar - 1.0) * k) / 10.0;
    const { v, vp, vpp } = evalVExtAllAtY(sol, Math.log(psi));
    const res = Math.abs(halfS2 * psi * psi * vpp - mu * psi * vp - beta * v) / Math.max(1.0, Math.abs(v));
    if (res > maxErr) maxErr = res;
  }
  return maxErr;
}

// Anchor A4: Independent Brent root of F(y) = V'(1; b = e^y) = 0 in log-boundary y > 0.
export function solveYStarBrent(sol: RussianSolution): number {
  const { gamma1, u2, w1, w2 } = sol;
  const f = (y: number): number => {
    // V'(1; b = e^y) = w1 * e^{(1 - g1) y} + w2 * e^{-u2 y}
    // Strictly decreasing in y: f(0) = w1 + w2 = 1 > 0, f(+inf) = -inf.
    return w1 * Math.exp((1.0 - gamma1) * y) + w2 * Math.exp(-u2 * y);
  };
  let a = 0.0;
  let b = Math.max(1e-6, sol.yStar * 2.0);
  while (f(b) > 0.0 && b < 500.0) b *= 2.0;
  let fa = f(a);
  let fb = f(b);
  if (fa === 0.0) return a;
  if (fb === 0.0) return b;

  let c = a;
  let fc = fa;
  let d = b - a;
  let e = d;
  const tol = 1e-15;
  for (let iter = 0; iter < 120; iter++) {
    if ((fb > 0.0 && fc > 0.0) || (fb < 0.0 && fc < 0.0)) {
      c = a; fc = fa; d = b - a; e = d;
    }
    if (Math.abs(fc) < Math.abs(fb)) {
      a = b; b = c; c = a;
      fa = fb; fb = fc; fc = fa;
    }
    const tol1 = 2.0 * 2.220446049250313e-16 * Math.abs(b) + 0.5 * tol;
    const xm = 0.5 * (c - b);
    if (Math.abs(xm) <= tol1 || fb === 0.0) return b;
    if (Math.abs(e) >= tol1 && Math.abs(fa) > Math.abs(fb)) {
      const s = fb / fa;
      let pVal: number;
      let qVal: number;
      if (a === c) {
        pVal = 2.0 * xm * s;
        qVal = 1.0 - s;
      } else {
        const q2 = fa / fc;
        const r2 = fb / fc;
        pVal = s * (2.0 * xm * q2 * (q2 - r2) - (b - a) * (r2 - 1.0));
        qVal = (q2 - 1.0) * (r2 - 1.0) * (s - 1.0);
      }
      if (pVal > 0.0) qVal = -qVal;
      pVal = Math.abs(pVal);
      if (2.0 * pVal < Math.min(3.0 * xm * qVal - Math.abs(tol1 * qVal), Math.abs(e * qVal))) {
        e = d;
        d = pVal / qVal;
      } else {
        d = xm; e = d;
      }
    } else {
      d = xm; e = d;
    }
    a = b; fa = fb;
    b += Math.abs(d) > tol1 ? d : xm > 0.0 ? tol1 : -tol1;
    fb = f(b);
  }
  return b;
}

// Helper: compute y* = ln(b*) for a single (muBp, betaBp, sig) triple.
function yStarFast(muBp: number, betaBp: number, s2: number, p: number, p1: number): number {
  const beta = betaBp / 10000.0;
  const q = (2.0 * beta) / s2;
  const disc = Math.sqrt(p * p + q);
  let g1: number;
  let g2: number;
  if (p >= 0.0) { g2 = p + disc; g1 = -q / g2; }
  else { g1 = p - disc; g2 = -q / g1; }
  const q1 = (2.0 * (muBp + betaBp)) / (10000.0 * s2);
  const disc1 = Math.sqrt(p1 * p1 + q1);
  const u2 = p1 <= 0.0 ? -p1 + disc1 : q1 / (p1 + disc1);
  return (Math.log1p(1.0 / u2) + Math.log1p(1.0 / -g1)) / (g2 - g1);
}

// Find exact contiguous valid il interval [lo, hi] (inclusive, or lo > hi if empty)
// where ln(1.5) <= y*(il) <= ln(20), exploiting strict monotonicity of y* decreasing in lambda.
function validLambdaRange(
  muBp: number,
  dBp: number,
  s2: number,
  p: number,
  p1: number,
  yLo: number,
  yHi: number,
): [number, number] {
  const y0 = yStarFast(muBp, 5 + dBp, s2, p, p1);
  if (y0 < yLo) return [1, 0];
  const yLast = yStarFast(muBp, 5 * FULL_NL + dBp, s2, p, p1);
  if (yLast > yHi) return [1, 0];

  // Smallest il in [0, 299] with y*(il) <= yHi
  let lo = 0;
  if (y0 > yHi) {
    let a = 0;
    let b = FULL_NL - 1;
    while (a < b) {
      const mid = (a + b) >>> 1;
      if (yStarFast(muBp, 5 * (mid + 1) + dBp, s2, p, p1) <= yHi) b = mid;
      else a = mid + 1;
    }
    lo = a;
  }

  // Largest il in [0, 299] with y*(il) >= yLo
  let hi = FULL_NL - 1;
  if (yLast < yLo) {
    let a = lo;
    let b = FULL_NL - 1;
    while (a < b) {
      const mid = (a + b + 1) >>> 1;
      if (yStarFast(muBp, 5 * (mid + 1) + dBp, s2, p, p1) >= yLo) a = mid;
      else b = mid - 1;
    }
    hi = a;
  }
  return [lo, hi];
}

// Memoized locked S12 selection (SPEC Section 2.4):
// Exact scan over all 121,500,000 rows in ascending row_id for 1.5 <= b* <= 20.0 via lambda binary search.
let cachedS12: { sValidCount: number; s12RowIds: number[] } | null = null;

export function selectS12Rows(): { sValidCount: number; s12RowIds: number[] } {
  if (cachedS12 !== null) {
    return { sValidCount: cachedS12.sValidCount, s12RowIds: cachedS12.s12RowIds.slice() };
  }
  const yLo = Math.log(1.5);
  const yHi = Math.log(20.0);

  let count = 0;
  for (let ir = 0; ir < FULL_NR; ir++) {
    const rBp = 20 * ir;
    for (let id = 0; id < FULL_ND; id++) {
      const dBp = 25 * id;
      const muBp = rBp - dBp;
      const mu = muBp / 10000.0;
      for (let is = 0; is < FULL_NS; is++) {
        const sig = (40 * (is + 1)) / 10000.0;
        const s2 = sig * sig;
        const p = mu / s2 + 0.5;
        const p1 = 0.5 - mu / s2;
        const [lo, hi] = validLambdaRange(muBp, dBp, s2, p, p1, yLo, yHi);
        if (hi >= lo) count += hi - lo + 1;
      }
    }
  }

  const targets: number[] = [];
  for (let i = 0; i < 12; i++) {
    targets.push(Math.floor((i * (count - 1)) / 11));
  }
  const s12: number[] = [];
  let seen = 0;
  let ti = 0;
  for (let ir = 0; ir < FULL_NR && ti < 12; ir++) {
    const rBp = 20 * ir;
    for (let id = 0; id < FULL_ND && ti < 12; id++) {
      const dBp = 25 * id;
      const muBp = rBp - dBp;
      const mu = muBp / 10000.0;
      for (let is = 0; is < FULL_NS && ti < 12; is++) {
        const sig = (40 * (is + 1)) / 10000.0;
        const s2 = sig * sig;
        const p = mu / s2 + 0.5;
        const p1 = 0.5 - mu / s2;
        const [lo, hi] = validLambdaRange(muBp, dBp, s2, p, p1, yLo, yHi);
        if (hi >= lo) {
          const span = hi - lo + 1;
          while (ti < 12 && targets[ti] < seen + span) {
            const il = lo + (targets[ti] - seen);
            s12.push(encodeRowId(ir, id, is, il));
            ti++;
          }
          seen += span;
        }
      }
    }
  }

  cachedS12 = { sValidCount: count, s12RowIds: s12 };
  return { sValidCount: count, s12RowIds: s12.slice() };
}
