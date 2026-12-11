import { CashflowProfile } from "./liabilities.js";

export type AssetKind = "A1" | "A2" | "A3" | "A4" | "A5";

export const LADDER_GRID = [1, 2, 3, 5, 7, 10, 15, 20, 30] as const;

function finalizeProfile(times: Float64Array, weights: Float64Array, pv: number): CashflowProfile {
  let dur = 0.0;
  let conv = 0.0;
  for (let i = 0; i < times.length; i++) {
    dur += weights[i] * times[i];
    conv += weights[i] * times[i] * times[i];
  }
  return {
    times,
    weights,
    pv,
    duration: dur,
    convexity: conv,
    timeVariance: conv - dur * dur,
  };
}

export function buildAssetProfile(kind: AssetKind, liab: CashflowProfile): CashflowProfile {
  const dL = liab.duration;
  if (kind === "A1") {
    return finalizeProfile(new Float64Array([dL]), new Float64Array([1.0]), liab.pv);
  }

  if (kind === "A2") {
    let tLo = 1;
    let tHi = 30;
    for (let i = 0; i < LADDER_GRID.length - 1; i++) {
      if (LADDER_GRID[i] <= dL && dL <= LADDER_GRID[i + 1]) {
        tLo = LADDER_GRID[i];
        tHi = LADDER_GRID[i + 1];
        break;
      }
    }
    if (tHi === tLo) {
      return finalizeProfile(new Float64Array([tLo]), new Float64Array([1.0]), liab.pv);
    }
    const wLo = (tHi - dL) / (tHi - tLo);
    const wHi = 1.0 - wLo;
    return finalizeProfile(new Float64Array([tLo, tHi]), new Float64Array([wLo, wHi]), liab.pv);
  }

  if (kind === "A3") {
    const tLo = 1.0;
    const tHi = 30.0;
    const wLo = (tHi - dL) / (tHi - tLo);
    const wHi = 1.0 - wLo;
    return finalizeProfile(new Float64Array([tLo, tHi]), new Float64Array([wLo, wHi]), liab.pv);
  }

  if (kind === "A4") {
    const m = LADDER_GRID.length;
    const times = new Float64Array(m);
    const weights = new Float64Array(m);
    for (let i = 0; i < m; i++) times[i] = LADDER_GRID[i];

    const durForTheta = (theta: number): number => {
      let maxArg = -1e300;
      for (let i = 0; i < m; i++) {
        const arg = theta * times[i];
        if (arg > maxArg) maxArg = arg;
      }
      let sumW = 0.0;
      let sumWT = 0.0;
      for (let i = 0; i < m; i++) {
        const w = Math.exp(theta * times[i] - maxArg);
        weights[i] = w;
        sumW += w;
        sumWT += w * times[i];
      }
      return sumWT / sumW;
    };

    let lo = -2.0;
    let hi = 2.0;
    for (let iter = 0; iter < 100; iter++) {
      const mid = 0.5 * (lo + hi);
      if (durForTheta(mid) < dL) lo = mid;
      else hi = mid;
    }
    const thetaOpt = 0.5 * (lo + hi);
    durForTheta(thetaOpt);
    let sumW = 0.0;
    for (let i = 0; i < m; i++) sumW += weights[i];
    for (let i = 0; i < m; i++) weights[i] /= sumW;
    return finalizeProfile(times, weights, liab.pv);
  }

  // A5: exact cashflow matching
  return finalizeProfile(new Float64Array(liab.times), new Float64Array(liab.weights), liab.pv);
}
