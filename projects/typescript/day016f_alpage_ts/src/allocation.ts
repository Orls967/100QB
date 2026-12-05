/**
 * Downstream intake allocation and queue-backlog engine (Alpage S12).
 * Implements AllocateByPriorityAndQueue across 5 demand regimes, 4 priority tiers,
 * 6 rules, and 9 policies.
 */

import { EntityRegistry } from "./registry.js";
import { Rng } from "./rng.js";
import { MeltTickOutput, TICKS_PER_CYCLE } from "./melt.js";

export const DEMAND_REGIME_NAMES: readonly string[] = [
  "DEMAND_0_Balanced",
  "DEMAND_1_AgriPeak",
  "DEMAND_2_UrbanSurge",
  "DEMAND_3_LateDryTail",
  "DEMAND_4_CompoundStress",
];

export interface AllocationTickStats {
  totalDemandM3: number;
  totalDeliveredM3: number;
  totalShortfallM3: number;
  totalQueueBacklogM3: number;
  criticalShortfallM3: number;
  lateSeasonDeliveredM3: number;
  lateSeasonDemandM3: number;
  ecoDeliveredSums: Float64Array;
  ecoDemandSums: Float64Array;
  priorityDelivered: Float64Array; // len 4
  priorityDemand: Float64Array;    // len 4
}

const ecoArrivalsBuf = new Float64Array(30);
const ecoEffBuf = new Float64Array(30);

export function AllocateByPriorityAndQueue(
  tick: number,
  demandRegime: number,
  rule: number,
  policy: number,
  meltOut: MeltTickOutput,
  reg: EntityRegistry,
  rng: Rng,
  storage: Float64Array,
  availableOut: Float64Array,
  queueBacklog: Float64Array,
  stats: AllocationTickStats
): void {
  const cycleTick = tick % TICKS_PER_CYCLE;
  const phase = cycleTick / TICKS_PER_CYCLE;
  const isLateSeason = phase >= 0.62;
  const n = reg.count;

  stats.totalDemandM3 = 0;
  stats.totalDeliveredM3 = 0;
  stats.totalShortfallM3 = 0;
  stats.totalQueueBacklogM3 = 0;
  stats.criticalShortfallM3 = 0;
  stats.lateSeasonDeliveredM3 = 0;
  stats.lateSeasonDemandM3 = 0;
  stats.ecoDeliveredSums.fill(0);
  stats.ecoDemandSums.fill(0);
  stats.priorityDelivered.fill(0);
  stats.priorityDemand.fill(0);

  // Demand regime multipliers
  let baseMult = 1.0;
  let agriMult = 1.0;
  let urbanMult = 1.0;
  if (demandRegime === 1) {
    agriMult = 1.38 + 0.25 * Math.sin(phase * Math.PI);
  } else if (demandRegime === 2) {
    urbanMult = 1.34;
  } else if (demandRegime === 3) {
    baseMult = phase >= 0.55 ? 1.48 : 0.88;
  } else if (demandRegime === 4) {
    baseMult = 1.28;
    agriMult = 1.25;
    urbanMult = 1.20;
  }

  // Policy 6 (Adaptive rationing) trims low-priority demand during late dry tail
  const rationingActive = (policy === 6 || policy === 8) && isLateSeason;
  // Policy 3 (Downstream priority) boosts priority 1 & 2 intake share
  const downstreamPriorityBoost = policy === 3 || rule === 3 || policy === 8;

  // Pre-sample stochastic Poisson arrival & Beta efficiency per ecosystem (30 calls/tick)
  for (let e = 0; e < 30; e++) {
    ecoArrivalsBuf[e] = rng.poisson(4.5) / 4.5;
    ecoEffBuf[e] = 0.82 + 0.36 * rng.beta(4.2, 1.8);
  }

  for (let i = 0; i < n; i++) {
    const baseD = reg.baseDemandM3[i];
    if (baseD <= 0) continue;

    const eco = reg.ecoId[i];
    const pClass = reg.priorityClass[i]; // 1..4
    let pMult = baseMult * meltOut.demandHeatMultiplier;
    if (pClass === 1) pMult *= urbanMult;
    else if (pClass === 3) pMult *= agriMult;

    if (rationingActive && pClass >= 3) {
      pMult *= 0.80;
    }

    // Ecosystem-level Poisson/Beta + lightweight per-entity jitter
    const jitter = 0.94 + 0.12 * rng.nextFloatFast();
    const tickDemand = baseD * pMult * (0.45 + 0.55 * ecoArrivalsBuf[eco]) * jitter;

    // Combine with carried-over queue backlog (decayed at 0.88 per tick)
    const carried = queueBacklog[i] * 0.88;
    const totalNeed = tickDemand + carried;

    // Available water from storage/outflow
    const avail = availableOut[i] * ecoEffBuf[eco];
    let priorityCap = 1.0;
    if (downstreamPriorityBoost) {
      if (pClass === 1) priorityCap = 1.0;
      else if (pClass === 2) priorityCap = 0.94;
      else if (pClass === 3) priorityCap = 0.82;
      else priorityCap = 0.65;
    } else if (rule === 0) {
      priorityCap = 0.88;
    }

    const canDeliver = Math.min(totalNeed, avail * priorityCap, storage[i]);
    storage[i] = Math.max(0, storage[i] - canDeliver);

    const unmet = Math.max(0, totalNeed - canDeliver);
    queueBacklog[i] = Math.min(baseD * 12, unmet * 0.65);

    stats.totalDemandM3 += tickDemand;
    stats.totalDeliveredM3 += canDeliver;
    stats.totalShortfallM3 += Math.max(0, tickDemand - canDeliver);
    stats.totalQueueBacklogM3 += queueBacklog[i];
    if (pClass === 1) {
      stats.criticalShortfallM3 += Math.max(0, tickDemand - canDeliver);
    }
    if (isLateSeason) {
      stats.lateSeasonDemandM3 += tickDemand;
      stats.lateSeasonDeliveredM3 += canDeliver;
    }
    stats.ecoDeliveredSums[eco] += canDeliver;
    stats.ecoDemandSums[eco] += tickDemand;
    stats.priorityDelivered[pClass - 1] += canDeliver;
    stats.priorityDemand[pClass - 1] += tickDemand;
  }
}
