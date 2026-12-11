import { CurveParams, nsSpotRate } from "./curve.js";

export type LiabilityKind = "L1" | "L2" | "L3" | "L4";

export interface CashflowProfile {
  times: Float64Array;
  weights: Float64Array;
  pv: number;
  duration: number;
  convexity: number;
  timeVariance: number;
}

export function buildLiabilityProfile(kind: LiabilityKind, curve: CurveParams): CashflowProfile {
  let rawTimes: number[] = [];
  let rawFlows: number[] = [];

  if (kind === "L1") {
    rawTimes = [10];
    rawFlows = [1.0];
  } else if (kind === "L2") {
    for (let s = 5; s <= 15; s++) {
      rawTimes.push(s);
      rawFlows.push(1.0);
    }
  } else if (kind === "L3") {
    for (let s = 1; s <= 30; s++) {
      rawTimes.push(s);
      rawFlows.push(s * Math.exp(-s / 12.0));
    }
  } else {
    rawTimes = [3, 20];
    rawFlows = [1.0, 1.0];
  }

  const n = rawTimes.length;
  const times = new Float64Array(n);
  const weights = new Float64Array(n);
  let pvRaw = 0.0;
  for (let i = 0; i < n; i++) {
    times[i] = rawTimes[i];
    const z = nsSpotRate(rawTimes[i], curve);
    const pv_i = rawFlows[i] * Math.exp(-z * rawTimes[i]);
    weights[i] = pv_i;
    pvRaw += pv_i;
  }

  let dur = 0.0;
  let conv = 0.0;
  for (let i = 0; i < n; i++) {
    weights[i] /= pvRaw;
    const t = times[i];
    dur += weights[i] * t;
    conv += weights[i] * t * t;
  }

  return {
    times,
    weights,
    pv: 100.0,
    duration: dur,
    convexity: conv,
    timeVariance: conv - dur * dur,
  };
}
