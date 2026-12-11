import { ParamSet } from "./params.js";
import { LundbergRoots } from "./roots.js";

// Overflow-safe closed-form value V(x; b) for Cramér-Lundberg with Exp(beta) claims.
export function evalClosedValue(p: ParamSet, rt: LundbergRoots, x: number, b: number): number {
  if (b <= 0) {
    return x + p.c / (p.lambda + p.delta);
  }
  if (x > b) {
    return x - b + evalClosedValue(p, rt, b, b);
  }
  const ratio = rt.k1 / rt.k2;
  const denom = rt.r1 - ratio * rt.r2 * Math.exp((rt.r2 - rt.r1) * b);
  const num = Math.exp(rt.r1 * (x - b)) - ratio * Math.exp(rt.r2 * x - rt.r1 * b);
  return num / denom;
}

export function evalClosedDeriv1(p: ParamSet, rt: LundbergRoots, x: number, b: number): number {
  if (b <= 0 || x > b) {
    return 1.0;
  }
  const ratio = rt.k1 / rt.k2;
  const denom = rt.r1 - ratio * rt.r2 * Math.exp((rt.r2 - rt.r1) * b);
  const num = rt.r1 * Math.exp(rt.r1 * (x - b)) - ratio * rt.r2 * Math.exp(rt.r2 * x - rt.r1 * b);
  return num / denom;
}

export function evalClosedDeriv2(p: ParamSet, rt: LundbergRoots, x: number, b: number): number {
  if (b <= 0 || x > b) {
    return 0.0;
  }
  const ratio = rt.k1 / rt.k2;
  const denom = rt.r1 - ratio * rt.r2 * Math.exp((rt.r2 - rt.r1) * b);
  const num = rt.r1 * rt.r1 * Math.exp(rt.r1 * (x - b)) - ratio * rt.r2 * rt.r2 * Math.exp(rt.r2 * x - rt.r1 * b);
  return num / denom;
}

// Checks boundary conditions at x=0 and x=b (A3):
// V'(b) = 1, c V'(0) = (lambda+delta) V(0), and sum A_i/(r_i+beta) = 0.
export function maxBCResidual(p: ParamSet, rt: LundbergRoots, b: number): number {
  if (b <= 0) {
    const v0 = p.c / (p.lambda + p.delta);
    return Math.abs(v0 - evalClosedValue(p, rt, 0, 0));
  }
  const v0 = evalClosedValue(p, rt, 0, b);
  const vp0 = evalClosedDeriv1(p, rt, 0, b);
  const vpb = evalClosedDeriv1(p, rt, b, b);
  const r1 = Math.abs(vpb - 1.0);
  const r2 = Math.abs(p.c * vp0 - (p.lambda + p.delta) * v0) / Math.max(1.0, (p.lambda + p.delta) * v0);
  const ratio = rt.k1 / rt.k2;
  const denom = rt.r1 - ratio * rt.r2 * Math.exp((rt.r2 - rt.r1) * b);
  const r3 = Math.abs(1.0 / (rt.r1 + p.beta) - ratio / (rt.r2 + p.beta)) * Math.exp(-rt.r1 * b) / denom;
  return Math.max(r1, r2, r3);
}

// Evaluates the integro-differential equation residual at x in (0, b] via 2000-interval Simpson quadrature (A4).
export function ideResidualSimpson(p: ParamSet, rt: LundbergRoots, x: number, b: number): number {
  if (x <= 0 || b <= 0) {
    return 0.0;
  }
  const vx = evalClosedValue(p, rt, x, b);
  const vpx = evalClosedDeriv1(p, rt, x, b);
  const nInt = 2000;
  const hy = x / nInt;
  let sum = evalClosedValue(p, rt, x, b) * p.beta * Math.exp(0) + evalClosedValue(p, rt, 0, b) * p.beta * Math.exp(-p.beta * x);
  for (let k = 1; k < nInt; k++) {
    const y = k * hy;
    const w = k % 2 === 1 ? 4.0 : 2.0;
    sum += w * evalClosedValue(p, rt, x - y, b) * p.beta * Math.exp(-p.beta * y);
  }
  const integral = (hy / 3.0) * sum;
  const resid = p.c * vpx - (p.lambda + p.delta) * vx + p.lambda * integral;
  return Math.abs(resid) / Math.max(1.0, p.c * vpx);
}
