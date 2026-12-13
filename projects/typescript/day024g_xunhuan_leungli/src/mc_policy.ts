// Layer C: Exact-transition dimensionless OU Monte Carlo for threshold liquidation policy
// dZ_t = -Z_t dt + sqrt(2) dB_t with exact transition Z_{t+h} = Z_t e^{-h} + sqrt(1 - e^{-2h}) xi,
// Brownian-bridge upper-barrier crossing correction, and exact multi-tier macro-stepping far below z*.
import { deriveStreamSeed, Xoshiro256PP } from './rng.js';
import { evalFTildeScaled } from './ou_fundamental.js';
import { ClassRecord } from './threshold.js';

export const MC_DT_BASE = 1.0 / 2520.0;
export const MC_CONV_SIZES_FULL = [4096, 16384, 65536];
export const MC_CONV_SIZES_SMALL = [16, 64, 256];
export const MC_CONV_STREAMS = 16;
export const MC_ANCHOR_PATHS_FULL = 1_000_000;
export const MC_ANCHOR_PATHS_SMALL = 500;

export interface McRunStats {
  mcMean: number;
  mcSd: number;
  mcSe: number;
  trueValue: number;
  zScore: number;
  truncCount: number;
  truncBiasBound: number;
  bridgeHitFrac: number;
  discreteOnlyMean: number;
  discreteMonitoringBias: number;
  avgSteps: number;
  tMax: number;
}

export function deriveMcConvSeed(seed: number, s12Idx: number, sizeIdx: number, streamIdx: number): [number, number] {
  return deriveStreamSeed(seed, 0xc100, s12Idx * 100 + sizeIdx, streamIdx);
}

export function deriveMcAnchorSeed(seed: number, s12Idx: number, startIdx: number): [number, number] {
  return deriveStreamSeed(seed, 0xc200, s12Idx, startIdx);
}

export function evalTrueValueDimensionless(cls: ClassRecord, z0: number): number {
  if (z0 >= cls.zStar) return z0 - cls.cHat;
  const f0 = evalFTildeScaled(cls.kappa, z0, 0, 1e-14);
  return (cls.zStar - cls.cHat) * (f0.val / cls.fStarScaled) * Math.exp(f0.shift - cls.shiftStar);
}

export function simulateOUPolicyMC(
  cls: ClassRecord,
  z0: number,
  nPaths: number,
  seedHi: number,
  seedLo: number
): McRunStats {
  const kappa = cls.kappa;
  const cHat = cls.cHat;
  const zStar = cls.zStar;
  const payoffStar = zStar - cHat;
  const trueValue = evalTrueValueDimensionless(cls, z0);

  // Horizon T_max such that e^{-kappa T_max} (z* - cHat) <= 1e-10
  const tMax = Math.max(1.0, Math.log(Math.max(1.0, payoffStar) * 1e10) / kappa);
  const dt0 = MC_DT_BASE;

  // Precompute exact OU transition factors for 5 step tiers K in {1, 4, 16, 64, 256}.
  // Tier K > 1 is only eligible when z* - Z >= 7.0 * sqrt(2 * K * dt0) (crossing prob < 3e-12);
  // because OU transition is analytically exact and no discounting occurs on non-stopping steps,
  // stepping with K > 1 far below z* introduces zero discretization bias while always using K = 1 near z*.
  const dt1 = 4.0 * dt0;
  const dt2 = 16.0 * dt0;
  const dt3 = 64.0 * dt0;
  const dt4 = 256.0 * dt0;

  const e0 = Math.exp(-dt0); const s0 = Math.sqrt(1.0 - e0 * e0); const invDt0 = 1.0 / dt0;
  const e1 = Math.exp(-dt1); const s1 = Math.sqrt(1.0 - e1 * e1); const invDt1 = 1.0 / dt1;
  const e2 = Math.exp(-dt2); const s2 = Math.sqrt(1.0 - e2 * e2); const invDt2 = 1.0 / dt2;
  const e3 = Math.exp(-dt3); const s3 = Math.sqrt(1.0 - e3 * e3); const invDt3 = 1.0 / dt3;
  const e4 = Math.exp(-dt4); const s4 = Math.sqrt(1.0 - e4 * e4); const invDt4 = 1.0 / dt4;

  const gap1 = 7.0 * Math.sqrt(2.0 * dt1);
  const gap2 = 7.0 * Math.sqrt(2.0 * dt2);
  const gap3 = 7.0 * Math.sqrt(2.0 * dt3);
  const gap4 = 7.0 * Math.sqrt(2.0 * dt4);

  const rng = new Xoshiro256PP(seedHi, seedLo);

  // Welford online mean/variance for bridge-corrected estimator + discrete-only tracking
  let mean = 0.0;
  let m2 = 0.0;
  let sumDisc = 0.0;
  let truncCount = 0;
  let bridgeHits = 0;
  let totalSteps = 0;

  for (let p = 0; p < nPaths; p++) {
    let z = z0;
    let t = 0.0;
    let payBridge = 0.0;
    let payDisc = 0.0;
    let stoppedBridge = false;
    let stoppedDisc = false;
    let steps = 0;

    if (z >= zStar) {
      payBridge = z - cHat;
      payDisc = payBridge;
      stoppedBridge = true;
      stoppedDisc = true;
    }

    while (!stoppedBridge && t < tMax) {
      const gap = zStar - z;
      let h: number;
      let ex: number;
      let sd: number;
      let invH: number;
      if (gap >= gap4 && t + dt4 <= tMax) {
        h = dt4; ex = e4; sd = s4; invH = invDt4;
      } else if (gap >= gap3 && t + dt3 <= tMax) {
        h = dt3; ex = e3; sd = s3; invH = invDt3;
      } else if (gap >= gap2 && t + dt2 <= tMax) {
        h = dt2; ex = e2; sd = s2; invH = invDt2;
      } else if (gap >= gap1 && t + dt1 <= tMax) {
        h = dt1; ex = e1; sd = s1; invH = invDt1;
      } else {
        h = dt0; ex = e0; sd = s0; invH = invDt0;
      }

      const zNext = z * ex + sd * rng.nextNormal();
      steps++;

      if (zNext >= zStar) {
        const tauMid = t + 0.5 * h;
        const discFactor = Math.exp(-kappa * tauMid);
        payBridge = discFactor * payoffStar;
        stoppedBridge = true;
        if (!stoppedDisc) {
          payDisc = Math.exp(-kappa * (t + h)) * (zNext - cHat);
          stoppedDisc = true;
        }
        break;
      }

      // Brownian bridge upper-barrier crossing probability:
      // exp(-2 * (z* - z) * (z* - zNext) / (sigma_Z^2 * h)) with sigma_Z^2 = 2
      const gapNext = zStar - zNext;
      const exponent = gap * gapNext * invH;
      if (exponent < 36.0) {
        const pHit = Math.exp(-exponent);
        if (rng.nextUniform53() < pHit) {
          const tauMid = t + 0.5 * h;
          payBridge = Math.exp(-kappa * tauMid) * payoffStar;
          stoppedBridge = true;
          bridgeHits++;
          // Continue path briefly to measure true discrete-only monitoring payoff without altering payBridge
          let zd = zNext;
          let td = t + h;
          while (td < tMax) {
            const gd = zStar - zd;
            let hd: number; let exd: number; let sdd: number;
            if (gd >= gap4 && td + dt4 <= tMax) { hd = dt4; exd = e4; sdd = s4; }
            else if (gd >= gap3 && td + dt3 <= tMax) { hd = dt3; exd = e3; sdd = s3; }
            else if (gd >= gap2 && td + dt2 <= tMax) { hd = dt2; exd = e2; sdd = s2; }
            else if (gd >= gap1 && td + dt1 <= tMax) { hd = dt1; exd = e1; sdd = s1; }
            else { hd = dt0; exd = e0; sdd = s0; }
            zd = zd * exd + sdd * rng.nextNormal();
            td += hd;
            if (zd >= zStar) {
              payDisc = Math.exp(-kappa * td) * (zd - cHat);
              stoppedDisc = true;
              break;
            }
          }
          if (!stoppedDisc) payDisc = 0.0;
          break;
        }
      }

      z = zNext;
      t += h;
    }

    if (!stoppedBridge) {
      truncCount++;
      payBridge = 0.0;
      payDisc = 0.0;
    }

    totalSteps += steps;
    sumDisc += payDisc;
    const delta = payBridge - mean;
    mean += delta / (p + 1);
    m2 += delta * (payBridge - mean);
  }

  const variance = nPaths > 1 ? m2 / (nPaths - 1) : 0.0;
  const mcSd = Math.sqrt(Math.max(0.0, variance));
  const mcSe = mcSd / Math.sqrt(nPaths);
  const zScore = mcSe > 0 ? (mean - trueValue) / mcSe : 0.0;
  const truncFrac = truncCount / nPaths;
  const truncBiasBound = truncFrac * Math.exp(-kappa * tMax) * payoffStar;
  const discreteOnlyMean = sumDisc / nPaths;

  return {
    mcMean: mean,
    mcSd,
    mcSe,
    trueValue,
    zScore,
    truncCount,
    truncBiasBound,
    bridgeHitFrac: bridgeHits / nPaths,
    discreteOnlyMean,
    discreteMonitoringBias: mean - discreteOnlyMean,
    avgSteps: totalSteps / nPaths,
    tMax,
  };
}
