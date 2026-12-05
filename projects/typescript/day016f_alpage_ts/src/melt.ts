/**
 * Seasonal glacier melt pulse generator and disruption shock model (Alpage S12).
 * Implements GenerateSeasonalMeltPulse across 3 supply cycles (630 ticks).
 */

import { EntityRegistry } from "./registry.js";
import { Rng } from "./rng.js";

export const TICKS_PER_CYCLE = 210;
export const NUM_CYCLES = 3;
export const TOTAL_TICKS = TICKS_PER_CYCLE * NUM_CYCLES; // 630

export const DISRUPTION_NAMES: readonly string[] = [
  "D0_None",
  "D1_EarlyHeatwave",
  "D2_MoraineBreach",
  "D3_IntakeSilting",
  "D4_ColdSnapFreeze",
  "D5_CanalSeepage",
  "D6_WeirGateJam",
  "D7_PeakHeatDemand",
  "D8_CompoundMeltDrought",
  "D9_MultiBasinShock",
];

export const MELT_REGIME_NAMES: readonly string[] = [
  "MELT_0_Balanced",
  "MELT_1_EarlyOnset",
  "MELT_2_LateDelayed",
  "MELT_3_BimodalPulse",
  "MELT_4_FlashHeatwave",
  "MELT_5_LowSnowpack",
  "MELT_6_HeavySnowpack",
  "MELT_7_RainOnSnow",
  "MELT_8_ColdInterrupted",
];

export interface MeltTickOutput {
  totalSnowmeltM3: number;
  evapMultiplier: number;
  seepageMultiplier: number;
  sedimentInflux: number;
  gateThrottle: number;
  demandHeatMultiplier: number;
  forecastErrorNoise: number;
}

export interface MeltProfile {
  readonly peakPhase: number;
  readonly width: number;
  readonly snowScale: number;
  readonly bimodalWeight: number;
  readonly flashExponent: number;
  readonly rainOnSnowProb: number;
  readonly coldDipCenter: number;
}

export const MELT_PROFILES: readonly MeltProfile[] = [
  { peakPhase: 0.44, width: 0.17, snowScale: 1.00, bimodalWeight: 0.00, flashExponent: 1.0, rainOnSnowProb: 0.04, coldDipCenter: -1 },
  { peakPhase: 0.31, width: 0.15, snowScale: 0.96, bimodalWeight: 0.00, flashExponent: 1.15, rainOnSnowProb: 0.06, coldDipCenter: -1 },
  { peakPhase: 0.56, width: 0.16, snowScale: 1.02, bimodalWeight: 0.00, flashExponent: 1.10, rainOnSnowProb: 0.05, coldDipCenter: -1 },
  { peakPhase: 0.34, width: 0.12, snowScale: 1.00, bimodalWeight: 0.55, flashExponent: 1.05, rainOnSnowProb: 0.05, coldDipCenter: -1 },
  { peakPhase: 0.39, width: 0.10, snowScale: 0.98, bimodalWeight: 0.00, flashExponent: 1.45, rainOnSnowProb: 0.08, coldDipCenter: -1 },
  { peakPhase: 0.42, width: 0.16, snowScale: 0.68, bimodalWeight: 0.00, flashExponent: 1.05, rainOnSnowProb: 0.03, coldDipCenter: -1 },
  { peakPhase: 0.47, width: 0.19, snowScale: 1.36, bimodalWeight: 0.00, flashExponent: 0.95, rainOnSnowProb: 0.06, coldDipCenter: -1 },
  { peakPhase: 0.43, width: 0.16, snowScale: 1.05, bimodalWeight: 0.15, flashExponent: 1.15, rainOnSnowProb: 0.24, coldDipCenter: -1 },
  { peakPhase: 0.48, width: 0.17, snowScale: 0.95, bimodalWeight: 0.00, flashExponent: 1.00, rainOnSnowProb: 0.04, coldDipCenter: 0.41 },
];

export function isDisruptionActive(disruptionIdx: number, tick: number): boolean {
  if (disruptionIdx === 0) return false;
  const cycleTick = tick % TICKS_PER_CYCLE;
  const cycle = Math.floor(tick / TICKS_PER_CYCLE);
  switch (disruptionIdx) {
    case 1: // Early heatwave in cycles 0 & 1
      return cycle <= 1 && cycleTick >= 45 && cycleTick < 85;
    case 2: // Moraine breach surge
      return cycle === 1 && cycleTick >= 70 && cycleTick < 95;
    case 3: // Intake silting persistent mid-late
      return tick >= 140 && tick < 520;
    case 4: // Cold snap freeze-up
      return cycleTick >= 55 && cycleTick < 85;
    case 5: // Canal seepage
      return tick >= 100 && tick < 580;
    case 6: // Weir gate jam
      return cycle >= 1 && cycleTick >= 80 && cycleTick < 125;
    case 7: // Peak heat demand spike
      return cycleTick >= 115 && cycleTick < 165;
    case 8: // Compound melt-drought across cycle 1-2
      return cycle >= 1 && cycleTick >= 60 && cycleTick < 175;
    case 9: // Multi-basin shock
      return (cycle === 1 && cycleTick >= 50 && cycleTick < 120) || (cycle === 2 && cycleTick >= 90 && cycleTick < 140);
    default:
      return false;
  }
}

export function GenerateSeasonalMeltPulse(
  tick: number,
  meltRegime: number,
  disruption: number,
  policy: number,
  rng: Rng,
  reg: EntityRegistry,
  snowpack: Float64Array,
  inflowBuf: Float64Array,
  out: MeltTickOutput
): void {
  const cycleTick = tick % TICKS_PER_CYCLE;
  const phase = cycleTick / TICKS_PER_CYCLE; // 0..1 within cycle
  const prof = MELT_PROFILES[meltRegime] ?? MELT_PROFILES[0];

  // Winter snowpack accumulation during early phase [0..0.22)
  const isAccumulating = phase < 0.22;
  const activeDisruption = isDisruptionActive(disruption, tick);

  let evapMult = 1.0 + 0.45 * Math.sin(Math.max(0, phase - 0.25) * Math.PI);
  let seepMult = 1.0;
  let sedInflux = 0.0025;
  let gateThrottle = 1.0;
  let demandHeatMult = 1.0 + 0.35 * Math.max(0, Math.sin((phase - 0.32) * Math.PI));

  if (activeDisruption) {
    if (disruption === 1) {
      evapMult *= 1.45;
      demandHeatMult *= 1.18;
    } else if (disruption === 2) {
      sedInflux += 0.032;
    } else if (disruption === 3) {
      sedInflux += 0.018;
    } else if (disruption === 4) {
      gateThrottle *= 0.48;
      evapMult *= 0.65;
    } else if (disruption === 5) {
      seepMult *= 2.35;
    } else if (disruption === 6) {
      gateThrottle *= 0.56;
    } else if (disruption === 7) {
      demandHeatMult *= 1.42;
      evapMult *= 1.25;
    } else if (disruption === 8) {
      evapMult *= 1.55;
      seepMult *= 1.45;
      demandHeatMult *= 1.32;
    } else if (disruption === 9) {
      sedInflux += 0.025;
      gateThrottle *= 0.64;
      evapMult *= 1.22;
    }
  }

  // Seasonal melt kernel
  const d1 = (phase - prof.peakPhase) / prof.width;
  let meltRate = Math.exp(-0.5 * d1 * d1);
  if (prof.bimodalWeight > 0) {
    const d2 = (phase - (prof.peakPhase + 0.26)) / (prof.width * 0.9);
    meltRate = (1 - prof.bimodalWeight) * meltRate + prof.bimodalWeight * Math.exp(-0.5 * d2 * d2);
  }
  meltRate = Math.pow(Math.max(0, meltRate), prof.flashExponent);

  if (prof.coldDipCenter > 0) {
    const dCold = (phase - prof.coldDipCenter) / 0.06;
    meltRate *= 1 - 0.58 * Math.exp(-0.5 * dCold * dCold);
  }
  if (activeDisruption && disruption === 1) {
    meltRate *= 1.38;
  } else if (activeDisruption && disruption === 4) {
    meltRate *= 0.35;
  } else if (activeDisruption && disruption === 8) {
    meltRate *= 0.72;
  }

  // Stochastic gamma pulse & rain-on-snow burst
  const gammaNoise = rng.gamma(14, 1 / 14);
  let rainBurst = 0;
  if (phase > 0.20 && phase < 0.75 && rng.nextFloat() < prof.rainOnSnowProb) {
    rainBurst = rng.lognormal(0.45, 0.38);
    sedInflux += 0.008;
  }
  if (activeDisruption && disruption === 2) {
    rainBurst += 1.65;
  }

  // Policy 2 (Forecast pre-release) introduces forecast error sensitivity
  let forecastNoise = 0;
  if (policy === 2 || policy === 8) {
    const sigma = meltRegime === 7 || meltRegime === 4 ? 0.26 : 0.12;
    forecastNoise = rng.normal(0, sigma);
  }

  let totalMelt = 0;
  inflowBuf.fill(0);
  const accumFrac = (prof.snowScale / 46.0) * (activeDisruption && disruption === 8 ? 0.72 : 1.0);

  for (let t = 0; t < 3; t++) {
    const tList = reg.tierLists[t];
    for (let idx = 0; idx < tList.length; idx++) {
      const i = tList[idx];
      const capSnow = reg.snowpackCapM3[i];
      if (capSnow <= 0) continue;

      if (isAccumulating) {
        const add = capSnow * accumFrac * (0.90 + 0.20 * rng.nextFloatFast());
        snowpack[i] = Math.min(capSnow * 1.45, snowpack[i] + add);
      }

      // Basal glacier melt even when snowpack is low, plus snowpack ablation
      const elevFactor = 1.0 - (reg.elevationM[i] - 1200) / 5000;
      const meltFraction = Math.min(0.16, 0.024 * meltRate * gammaNoise * Math.max(0.55, elevFactor));
      const snowMelted = snowpack[i] * meltFraction;
      snowpack[i] -= snowMelted;

      // Permanent glacier ice contribution at tier 0
      const glacierBasal = t === 0 ? capSnow * 0.0032 * (0.45 + 0.9 * meltRate) : 0;
      const burstVol = t <= 1 ? capSnow * 0.0045 * rainBurst : 0;
      const vol = snowMelted + glacierBasal + burstVol;

      inflowBuf[i] = vol;
      totalMelt += vol;
    }
  }

  out.totalSnowmeltM3 = totalMelt;
  out.evapMultiplier = evapMult;
  out.seepageMultiplier = seepMult;
  out.sedimentInflux = sedInflux;
  out.gateThrottle = gateThrottle;
  out.demandHeatMultiplier = demandHeatMult;
  out.forecastErrorNoise = forecastNoise;
}
