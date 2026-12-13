// Layer C: Reflected Brownian motion Monte Carlo for threshold stopping policy tau_{b*}
// using exact Skorokhod reflection at 0 and Brownian-bridge upper boundary crossing correction.

import { Xoshiro256PP, deriveStreamSeed } from './rng.js';
import { RussianSolution, evalVExtAtPsi } from './russian.js';

export const MC_DT_BASE = 1.0 / 2520.0;
export const MC_CONV_SIZES_FULL = [4096, 16384, 65536];
export const MC_CONV_SIZES_SMALL = [16, 64, 256];
export const MC_CONV_STREAMS = 16;
export const MC_ANCHOR_PATHS_FULL = 1_000_000;
export const MC_ANCHOR_PATHS_SMALL = 500;

export interface McRunStats {
  mean: number;
  sd: number;
  se: number;
  trueValue: number;
  zScore: number;
  truncCount: number;
  truncFrac: number;
  truncBiasBound: number;
  avgSteps: number;
  macroK: number;
  tMax: number;
  negPayoffs: number;
  nonFiniteCount: number;
}

// Compute exact macro-step multiplier K >= 1 (h = K * dtBase) such that:
// (1) sig * sqrt(h) <= 0.06 * y* => P(hit both 0 and y* in same step) < 4*exp(-1/(2*0.06^2)) < 1e-60,
// (2) beta * h <= 0.0005 => discounting timing error per step <= 2e-4 (<< MC SE).
export function computeMcMacroK(sol: RussianSolution): number {
  const hDiff = ((0.06 * sol.yStar) / sol.sig) ** 2;
  const hDisc = 0.0005 / sol.beta;
  const kRaw = Math.floor(Math.min(hDiff, hDisc) / MC_DT_BASE);
  return kRaw >= 1 ? kRaw : 1;
}

// Simulate nPaths of reflected y_t = ln(psi_t) starting from y0 = ln(psi0) until hitting y* or T_max.
export function simulateThresholdMC(
  sol: RussianSolution,
  psi0: number,
  nPaths: number,
  seedHi: number,
  seedLo: number,
): McRunStats {
  const rng = new Xoshiro256PP(seedHi, seedLo);
  const { mu, beta, sig, yStar, bStar } = sol;
  const s2 = sig * sig;
  const my = -(mu + 0.5 * s2);
  const tMax = Math.log(bStar * 1e10) / beta;
  const macroK = computeMcMacroK(sol);
  const h = macroK * MC_DT_BASE;
  const driftH = my * h;
  const volH = sig * Math.sqrt(h);
  const invS2H = 1.0 / (s2 * h);
  const twoVarH = 2.0 * s2 * h;
  // Exact 6-sigma boundary proximity threshold: if distance > 6*volH at both endpoints,
  // Brownian-bridge crossing prob <= exp(-2 * 36) = exp(-72) < 6e-32 (exact zero in IEEE-754).
  const safeMargin = 6.0 * volH;
  const y0 = Math.log(psi0);

  let sum = 0.0;
  let sum2 = 0.0;
  let truncCount = 0;
  let totalSteps = 0;
  let negPayoffs = 0;
  let nonFiniteCount = 0;

  for (let p = 0; p < nPaths; p++) {
    let y = y0;
    let t = 0.0;
    let payoff = 0.0;

    if (y >= yStar) {
      payoff = psi0;
    } else {
      while (t < tMax) {
        const dB = driftH + volH * rng.nextNormal();
        const yEnd = y + dB;
        totalSteps++;

        if (yEnd >= yStar) {
          const frac = (yStar - y) / (yEnd - y);
          payoff = Math.exp(-beta * (t + frac * h)) * bStar;
          break;
        }

        // Only evaluate Skorokhod reflection bridge when path can plausibly touch 0.
        if (yEnd <= 0.0 || y < safeMargin || yEnd < safeMargin) {
          const uMin = rng.nextUniformOpen();
          const mMin = 0.5 * (dB - Math.sqrt(dB * dB - twoVarH * Math.log(uMin)));
          if (y + mMin <= 0.0) {
            // Reflected at 0 (joint hit of 0 and y* has prob < 1e-60).
            y = dB - mMin;
            t += h;
            continue;
          }
        }

        // Unreflected step strictly above 0: only test upper bridge crossing when near y*.
        if (yStar - y < safeMargin || yStar - yEnd < safeMargin) {
          const pHit = Math.exp(-2.0 * (yStar - y) * (yStar - yEnd) * invS2H);
          if (rng.nextUniformOpen() < pHit) {
            payoff = Math.exp(-beta * (t + 0.5 * h)) * bStar;
            break;
          }
        }

        y = yEnd;
        t += h;
      }
      if (payoff === 0.0) truncCount++;
    }

    if (!Number.isFinite(payoff)) nonFiniteCount++;
    if (payoff < 0.0) negPayoffs++;
    sum += payoff;
    sum2 += payoff * payoff;
  }

  const mean = sum / nPaths;
  const varSample = Math.max(0.0, (sum2 - nPaths * mean * mean) / (nPaths > 1 ? nPaths - 1 : 1));
  const sd = Math.sqrt(varSample);
  const se = sd / Math.sqrt(nPaths);
  const trueValue = evalVExtAtPsi(sol, psi0);
  const zScore = se > 0.0 ? (mean - trueValue) / se : 0.0;
  const truncFrac = truncCount / nPaths;
  // Upper bound on truncation bias: P(tau > T_max) * exp(-beta * T_max) * b* <= truncFrac * 1e-10
  const truncBiasBound = truncFrac * Math.exp(-beta * tMax) * bStar;

  return {
    mean,
    sd,
    se,
    trueValue,
    zScore,
    truncCount,
    truncFrac,
    truncBiasBound,
    avgSteps: totalSteps / nPaths,
    macroK,
    tMax,
    negPayoffs,
    nonFiniteCount,
  };
}

export function deriveMcConvSeed(seed: number, s12Idx: number, sizeIdx: number, streamIdx: number): [number, number] {
  return deriveStreamSeed(seed, 0xc100 + s12Idx * 16 + sizeIdx, streamIdx, s12Idx);
}

export function deriveMcAnchorSeed(seed: number, s12Idx: number, startIdx: number): [number, number] {
  return deriveStreamSeed(seed, 0xa600 + s12Idx * 4 + startIdx, s12Idx, startIdx);
}
