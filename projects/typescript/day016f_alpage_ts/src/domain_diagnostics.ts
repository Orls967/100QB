/**
 * Domain diagnostics for Alpage (S12): glacier snowpack mass balance,
 * cluster lag profiles, spillway recovery efficiency, and priority tier fairness.
 */

import { EntityRegistry, NUM_CLUSTERS, getRegistry } from "./registry.js";
import { ScenarioResult } from "./model.js";
import { DISRUPTION_NAMES, MELT_REGIME_NAMES } from "./melt.js";

export interface ClusterTopologySummary {
  clusterId: number;
  rootEntity: string;
  tierCounts: [number, number, number, number];
  totalStorageCapM3: number;
  totalSnowpackCapM3: number;
  totalBaseDemandM3: number;
  meanLagTicks: number;
}

export function summarizeClusterTopologies(reg: EntityRegistry = getRegistry()): ClusterTopologySummary[] {
  const summaries: ClusterTopologySummary[] = [];
  for (let c = 0; c < NUM_CLUSTERS; c++) {
    const tierCounts: [number, number, number, number] = [0, 0, 0, 0];
    let capSum = 0;
    let snowSum = 0;
    let demSum = 0;
    let lagSum = 0;
    let entCount = 0;

    for (let i = 0; i < reg.count; i++) {
      if (reg.clusterId[i] !== c) continue;
      tierCounts[reg.tier[i]]++;
      capSum += reg.storageCapM3[i];
      snowSum += reg.snowpackCapM3[i];
      demSum += reg.baseDemandM3[i];
      lagSum += reg.transitLagTicks[i];
      entCount++;
    }

    summaries.push({
      clusterId: c,
      rootEntity: reg.entityCodes[reg.clusterRoots[c]],
      tierCounts,
      totalStorageCapM3: capSum,
      totalSnowpackCapM3: snowSum,
      totalBaseDemandM3: demSum,
      meanLagTicks: entCount > 0 ? lagSum / entCount : 0,
    });
  }
  return summaries;
}

export interface DisruptionImpactRow {
  disruption: number;
  name: string;
  count: number;
  meanDelivery: number;
  meanLateDelivery: number;
  meanCritRel: number;
  meanSpill: number;
  meanPairs: number;
}

export function summarizeByDisruption(results: readonly ScenarioResult[]): DisruptionImpactRow[] {
  const counts = new Int32Array(10);
  const del = new Float64Array(10);
  const late = new Float64Array(10);
  const crit = new Float64Array(10);
  const spill = new Float64Array(10);
  const pairs = new Float64Array(10);

  for (let i = 0; i < results.length; i++) {
    const r = results[i];
    const d = r.disruption;
    counts[d]++;
    del[d] += r.deliveryRatio;
    late[d] += r.lateSeasonDeliveryRatio;
    crit[d] += r.criticalReliability;
    spill[d] += r.spillRatio;
    pairs[d] += r.activePairs;
  }

  const out: DisruptionImpactRow[] = [];
  for (let d = 0; d < 10; d++) {
    const c = Math.max(1, counts[d]);
    out.push({
      disruption: d,
      name: DISRUPTION_NAMES[d],
      count: counts[d],
      meanDelivery: del[d] / c,
      meanLateDelivery: late[d] / c,
      meanCritRel: crit[d] / c,
      meanSpill: spill[d] / c,
      meanPairs: pairs[d] / c,
    });
  }
  return out;
}

export interface MeltRegimeImpactRow {
  meltRegime: number;
  name: string;
  count: number;
  meanDelivery: number;
  meanLateDelivery: number;
  meanSpill: number;
  meanGini: number;
}

export function summarizeByMeltRegime(results: readonly ScenarioResult[]): MeltRegimeImpactRow[] {
  const counts = new Int32Array(9);
  const del = new Float64Array(9);
  const late = new Float64Array(9);
  const spill = new Float64Array(9);
  const gini = new Float64Array(9);

  for (let i = 0; i < results.length; i++) {
    const r = results[i];
    const m = r.meltRegime;
    counts[m]++;
    del[m] += r.deliveryRatio;
    late[m] += r.lateSeasonDeliveryRatio;
    spill[m] += r.spillRatio;
    gini[m] += r.fairnessGini;
  }

  const out: MeltRegimeImpactRow[] = [];
  for (let m = 0; m < 9; m++) {
    const c = Math.max(1, counts[m]);
    out.push({
      meltRegime: m,
      name: MELT_REGIME_NAMES[m],
      count: counts[m],
      meanDelivery: del[m] / c,
      meanLateDelivery: late[m] / c,
      meanSpill: spill[m] / c,
      meanGini: gini[m] / c,
    });
  }
  return out;
}
