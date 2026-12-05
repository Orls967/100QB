/**
 * All-pairs directed coupling evaluator for Alpage (S12).
 * Evaluates all 1,020 * 1,019 = 1,039,380 directed pairs (self_pairs = 0)
 * using pre-allocated typed arrays, zero heap allocations, and zero BigInt in the hot loop.
 */

import { NUM_ENTITIES } from "./registry.js";
import { SimulationWorkspace } from "./model.js";
import { pairHashU32 } from "./rng.js";

export interface PairEvalSummary {
  activePairs: number;
  selfPairs: number;
  sameEcoPairs: number;
  crossEcoPairs: number;
  pairCouplingRate: number;
  pairScoreMean: number;
  reason0: number;
  reason1: number;
  reason2: number;
  reason3: number;
  reason4: number;
  reason5: number;
}

export function EvaluateAllPairs(
  ws: SimulationWorkspace,
  scenarioSeed: number,
  policy: number,
  disruption: number
): PairEvalSummary {
  const n = NUM_ENTITIES;
  const bitmap = ws.pairBitmap;
  const cluster = ws.entCluster;
  const tier = ws.entTier;
  const eco = ws.entEco;
  const prio = ws.entPrio;
  const defQ = ws.entDeficitQ;
  const stoQ = ws.entStorageQ;
  const sedQ = ws.entSedQ;
  const reasons = ws.reasonCounts;
  reasons.fill(0);

  let activePairs = 0;
  let sameEcoPairs = 0;
  let crossEcoPairs = 0;
  let scoreSum = 0;
  const selfPairs = 0;

  // Thresholds modulated by scenario policy and disruption
  const policyMod = policy === 8 ? 110 : policy === 1 || policy === 3 ? 65 : 0;
  const disruptMod = disruption === 0 ? 0 : disruption * 18;
  const baseThresh = 740 + policyMod - disruptMod;

  const isThermalDisruption = disruption === 1 || disruption === 7 || disruption === 8;

  for (let i = 0; i < n; i++) {
    const rowOff = i * n;
    const ci = cluster[i];
    const ti = tier[i];
    const ei = eco[i];
    const pi = prio[i];
    const di = defQ[i];
    const si = stoQ[i];
    const sedi = sedQ[i];
    const rowHash = pairHashU32(i, 0, scenarioSeed);
    const sedBonus = sedi > 220 ? 95 : 0;
    const siLowBonus = si < 350 ? 90 : 0;

    // Explicitly guarantee zero self-pair
    bitmap[rowOff + i] = 0;

    for (let j = 0; j < n; j++) {
      if (i === j) continue;

      const cj = cluster[j];
      const tj = tier[j];
      const ej = eco[j];
      const pj = prio[j];
      const dj = defQ[j];
      const sj = stoQ[j];

      // Pure 32-bit hash mixing (zero BigInt, zero alloc)
      const h = Math.imul(rowHash ^ j, 0x85ebca6b) >>> 0;
      const jitter = (h ^ (h >>> 16)) & 255;

      // Coupling score combining hydrological topology, deficit, storage, sediment
      const sameClus = ci === cj;
      const upstreamLink = sameClus && ti < tj ? 140 : 0;
      const score =
        (sameClus ? 180 : 0) +
        upstreamLink +
        ((di + dj) >> 2) +
        siLowBonus +
        (sj < 350 ? 60 : 0) +
        (pi < pj && dj > 200 ? 110 : 0) +
        sedBonus +
        jitter;

      scoreSum += score;

      if (score >= baseThresh) {
        bitmap[rowOff + j] = 1;
        activePairs++;
        if (ei === ej) {
          sameEcoPairs++;
        } else {
          crossEcoPairs++;
        }

        // Classify dominant domain reason (0..5)
        if (upstreamLink > 0 && si < 400) {
          reasons[0]++; // Upstream-Downstream Cascade Bottleneck
        } else if (pi < pj && dj > 200) {
          reasons[1]++; // Priority Queue Preemption
        } else if (sedBonus > 0) {
          reasons[2]++; // Sediment & Spillway Propagation
        } else if (isThermalDisruption) {
          reasons[3]++; // Thermal / Evap Synchronized Stress
        } else if (ei !== ej) {
          reasons[4]++; // Inter-Basin Transfer Deficit
        } else {
          reasons[5]++; // Late-Season Carryover Shortfall
        }
      } else {
        bitmap[rowOff + j] = 0;
      }
    }
  }

  const totalDirected = n * (n - 1);
  return {
    activePairs,
    selfPairs,
    sameEcoPairs,
    crossEcoPairs,
    pairCouplingRate: activePairs / totalDirected,
    pairScoreMean: scoreSum / totalDirected,
    reason0: reasons[0],
    reason1: reasons[1],
    reason2: reasons[2],
    reason3: reasons[3],
    reason4: reasons[4],
    reason5: reasons[5],
  };
}
