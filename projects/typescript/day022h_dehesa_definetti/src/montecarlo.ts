import { ParamSet } from "./params.js";
import { Xoshiro256PP } from "./rng.js";

export function truncationHorizon(p: ParamSet): number {
  return (Math.log(p.c / (p.delta * 1e-6)) / p.delta) * (1.0 + 1e-12);
}

export function simulatePath(p: ParamSet, x0: number, b: number, horizonT: number, rng: Xoshiro256PP): number {
  let x = x0;
  let discDiv = 0.0;
  if (x > b) {
    discDiv += x - b;
    x = b;
  }
  let t = 0.0;
  const invDelta = 1.0 / p.delta;
  while (t < horizonT) {
    const tau = rng.exp(p.lambda);
    const tHit = x < b ? (b - x) / p.c : 0.0;
    const tNext = t + tau;
    if (tNext >= horizonT) {
      if (tHit < horizonT - t) {
        const tStart = t + tHit;
        discDiv += p.c * (Math.exp(-p.delta * tStart) - Math.exp(-p.delta * horizonT)) * invDelta;
      }
      break;
    }
    if (tHit < tau) {
      const tStart = t + tHit;
      discDiv += p.c * (Math.exp(-p.delta * tStart) - Math.exp(-p.delta * tNext)) * invDelta;
      x = b;
    } else {
      x += p.c * tau;
    }
    const claim = rng.exp(p.beta);
    x -= claim;
    t = tNext;
    if (x < 0) {
      break;
    }
  }
  return discDiv;
}

export interface MCResult {
  mean: number;
  se: number;
}

export function runMCSet(p: ParamSet, x0: number, b: number, reps: number, baseSeed: bigint, cellIdx: number): MCResult {
  const horizonT = truncationHorizon(p);
  let sum = 0.0;
  let sum2 = 0.0;
  for (let r = 0; r < reps; r++) {
    const rng = Xoshiro256PP.fromCell(baseSeed, cellIdx, r);
    const val = simulatePath(p, x0, b, horizonT, rng);
    sum += val;
    sum2 += val * val;
  }
  const mean = sum / reps;
  const varEst = (sum2 / reps - mean * mean) * (reps / (reps - 1));
  const se = Math.sqrt(Math.max(0.0, varEst) / reps);
  return { mean, se };
}
