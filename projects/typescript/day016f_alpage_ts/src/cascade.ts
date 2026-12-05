/**
 * Upstream-to-downstream reservoir cascade storage and routing engine (Alpage S12).
 * Implements RouteCascadeStorage over the 10-cluster parent-child topology.
 */

import { EntityRegistry } from "./registry.js";
import { MeltTickOutput, TICKS_PER_CYCLE } from "./melt.js";

export const CAPACITY_LEVELS: readonly number[] = [0.76, 1.00, 1.24, 1.48];
export const CAPACITY_NAMES: readonly string[] = [
  "CAP_0_Constrained",
  "CAP_1_Nominal",
  "CAP_2_Expanded",
  "CAP_3_Buffered",
];

export const RULE_NAMES: readonly string[] = [
  "RULE_0_Proportional",
  "RULE_1_StrictReserveFloor",
  "RULE_2_DynamicSpillCapture",
  "RULE_3_PriorityTieredQueue",
  "RULE_4_SedimentFlushFirst",
  "RULE_5_BalancedCarryover",
];

export const POLICY_NAMES: readonly string[] = [
  "POL_0_Baseline",
  "POL_1_LateCarryover",
  "POL_2_ForecastPreRelease",
  "POL_3_DownstreamPriority",
  "POL_4_SpillSedimentControl",
  "POL_5_InterBasinTransfer",
  "POL_6_AdaptiveRationing",
  "POL_7_AquiferConjunctive",
  "POL_8_IntegratedFederation",
];

export interface CascadeTickStats {
  totalEvapM3: number;
  totalSeepM3: number;
  totalSpillM3: number;
  totalTransferM3: number;
  totalFlushM3: number;
  meanStorageUtil: number;
  meanSedimentLoad: number;
}

export function RouteCascadeStorage(
  tick: number,
  capLevel: number,
  rule: number,
  policy: number,
  meltOut: MeltTickOutput,
  reg: EntityRegistry,
  storage: Float64Array,
  sedimentLoad: Float64Array,
  inflowBuf: Float64Array,
  lagPipe: Float64Array,
  lagStride: number,
  availableOut: Float64Array,
  stats: CascadeTickStats
): void {
  const capScale = CAPACITY_LEVELS[capLevel] ?? 1.0;
  const cycleTick = tick % TICKS_PER_CYCLE;
  const phase = cycleTick / TICKS_PER_CYCLE;
  const n = reg.count;

  // Policy & rule reserve floor and release targets
  let reserveFrac = 0.14;
  if (rule === 1 || rule === 5) reserveFrac += 0.08;
  if (policy === 1 || policy === 8) {
    // Late-season carryover: hold more during peak melt (phase 0.25..0.60), release later
    reserveFrac += phase < 0.62 ? 0.20 : -0.06;
  }
  if (policy === 2) {
    // Forecast pre-release lowers reserve before expected peak, modulated by forecast error
    const adj = Math.max(-0.10, Math.min(0.14, 0.08 + meltOut.forecastErrorNoise * 0.18));
    reserveFrac = Math.max(0.05, reserveFrac - adj);
  }
  if (policy === 3) {
    // Downstream priority pushes more water down early (lower upstream reserve)
    reserveFrac = Math.max(0.06, reserveFrac - 0.05);
  }
  if (policy === 7) {
    // Aquifer conjunctive stores extra subsurface buffer
    reserveFrac += 0.04;
  }
  reserveFrac = Math.max(0.04, Math.min(0.55, reserveFrac));

  const evapMult = meltOut.evapMultiplier * (policy === 7 ? 0.86 : 1.0);
  const seepMult = meltOut.seepageMultiplier * (policy === 7 ? 0.78 : 1.0);
  const flushEnabled = rule === 4 || policy === 4 || policy === 8;

  let totEvap = 0;
  let totSeep = 0;
  let totSpill = 0;
  let totFlush = 0;
  let totTransfer = 0;
  let utilSum = 0;
  let sedSum = 0;

  // Process tier 0 -> 1 -> 2 -> 3 using pre-indexed tierLists
  for (let passTier = 0; passTier < 4; passTier++) {
    const tList = reg.tierLists[passTier];
    for (let idx = 0; idx < tList.length; idx++) {
      const i = tList[idx];

      const lagSlot = tick % lagStride;
      const pipeArrival = lagPipe[i * lagStride + lagSlot];
      lagPipe[i * lagStride + lagSlot] = 0;

      // Effective storage capacity reduced by accumulated sediment
      const sed = sedimentLoad[i];
      const effCap = Math.max(200, reg.storageCapM3[i] * capScale * (1 - 0.35 * sed));

      let vol = storage[i] + inflowBuf[i] + pipeArrival;

      // Evaporation & seepage losses
      const evap = vol * reg.evapCoeff[i] * evapMult;
      const seep = vol * reg.seepageCoeff[i] * seepMult;
      vol = Math.max(0, vol - evap - seep);
      totEvap += evap;
      totSeep += seep;

      // Sediment accumulation & optional controlled flush
      let nextSed = Math.min(0.65, sed + meltOut.sedimentInflux * reg.sedimentSensitivity[i]);
      let flushVol = 0;
      if (flushEnabled && nextSed > 0.16 && vol > effCap * 0.45) {
        flushVol = vol * 0.06;
        vol -= flushVol;
        nextSed *= 0.62;
        totFlush += flushVol;
      } else {
        nextSed *= 0.992;
      }
      sedimentLoad[i] = nextSed;

      // Spillway overflow if above effective capacity
      let spill = 0;
      if (vol > effCap) {
        spill = vol - effCap;
        if (rule === 2 || policy === 4 || policy === 8) {
          // Spill capture / controlled routing retains 35% in emergency surcharge
          const captured = spill * 0.35;
          spill -= captured;
          vol = effCap + captured * 0.5;
          spill += captured * 0.5;
        } else {
          vol = effCap;
        }
        totSpill += spill;
      }

      // Compute releasable water above reserve floor
      const floor = effCap * reserveFrac;
      let releasable = Math.max(0, vol - floor) * meltOut.gateThrottle;

      // Tier 0..2 release downstream into children; Tier 3 holds for local intake allocation
      if (passTier < 3) {
        const releaseRate = policy === 1 && phase < 0.62 ? 0.34 : policy === 3 ? 0.58 : 0.46;
        const release = releasable * releaseRate;
        vol -= release;
        availableOut[i] = release;
      } else {
        availableOut[i] = Math.max(0, vol - floor * 0.4);
      }

      storage[i] = vol;
      utilSum += vol / effCap;
      sedSum += nextSed;
    }

    // Push releases from passTier down to children at passTier + 1 via lagPipe
    if (passTier < 3) {
      const nextList = reg.tierLists[passTier + 1];
      for (let idx = 0; idx < nextList.length; idx++) {
        const c = nextList[idx];
        const p = reg.parentIdx[c];
        if (p < 0) continue;
        const fanout = Math.max(1, reg.childCount[p]);
        const share = availableOut[p] / fanout;
        const arrivalSlot = (tick + reg.transitLagTicks[c]) % lagStride;
        lagPipe[c * lagStride + arrivalSlot] += share;
      }
    }
  }

  // Optional Inter-Reservoir Transfer (POL_5 or POL_8) between tier-1/tier-2 siblings
  if (policy === 5 || policy === 8) {
    for (let i = 0; i < n - 1; i++) {
      if (reg.tier[i] === 1 || reg.tier[i] === 2) {
        const j = (i + 10) % n;
        if (reg.tier[j] === reg.tier[i]) {
          const capI = reg.storageCapM3[i] * capScale;
          const capJ = reg.storageCapM3[j] * capScale;
          const fillI = storage[i] / capI;
          const fillJ = storage[j] / capJ;
          if (fillI - fillJ > 0.22) {
            const xfer = (storage[i] - capI * (fillI + fillJ) * 0.5) * 0.25;
            if (xfer > 0) {
              storage[i] -= xfer;
              storage[j] += xfer;
              totTransfer += xfer;
            }
          }
        }
      }
    }
  }

  stats.totalEvapM3 = totEvap;
  stats.totalSeepM3 = totSeep;
  stats.totalSpillM3 = totSpill;
  stats.totalTransferM3 = totTransfer;
  stats.totalFlushM3 = totFlush;
  stats.meanStorageUtil = utilSum / n;
  stats.meanSedimentLoad = sedSum / n;
}
