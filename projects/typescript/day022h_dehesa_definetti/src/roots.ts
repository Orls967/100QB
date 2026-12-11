import { ParamSet } from "./params.js";

export interface LundbergRoots {
  r1: number;
  r2: number;
  k1: number;
  k2: number;
  q: number;
  bStar: number;
  corner: boolean;
  vietaProdErr: number;
  vietaSumErr: number;
}

// Solves c r^2 + (c beta - lambda - delta) r - beta delta = 0 with r1 > 0 > r2.
export function solveRoots(p: ParamSet): LundbergRoots {
  const a = p.c;
  const b = p.c * p.beta - p.lambda - p.delta;
  const cc = -p.beta * p.delta;
  const disc = b * b - 4.0 * a * cc;
  const sd = Math.sqrt(disc);

  let r1: number;
  let r2: number;
  if (b >= 0) {
    r2 = (-b - sd) / (2.0 * a);
    r1 = cc / (a * r2);
  } else {
    r1 = (-b + sd) / (2.0 * a);
    r2 = cc / (a * r1);
  }

  const ld = p.lambda + p.delta;
  const k1 = p.c * r1 - ld;
  const k2 = p.c * r2 - ld;
  const q = (k1 * r2 * r2) / (k2 * r1 * r1);
  const corner = q <= 1.0;
  const bStar = corner ? 0.0 : Math.log(q) / (r1 - r2);

  const vietaProdErr = Math.abs(r1 * r2 - cc / a);
  const vietaSumErr = Math.abs(r1 + r2 + b / a);

  return { r1, r2, k1, k2, q, bStar, corner, vietaProdErr, vietaSumErr };
}
