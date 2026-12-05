/**
 * Scenario grid generator (97,200 full scenarios, 540 small calibration grid,
 * and 30 ecosystem benchmarks) for Alpage (S12).
 */

import { ScenarioParams, ScenarioResult, SimulationWorkspace, runScenarioModel } from "./model.js";
import { EvaluateAllPairs } from "./pairs.js";
import { ALL_ECOSYSTEMS, NUM_ECOSYSTEMS } from "./registry.js";

export const NUM_DISRUPTIONS = 10;
export const NUM_MELT_REGIMES = 9;
export const NUM_DEMAND_REGIMES = 5;
export const NUM_CAP_LEVELS = 4;
export const NUM_RULES = 6;
export const NUM_POLICIES = 9;

// 10 * 9 * 5 * 4 * 6 * 9 = 97,200
export const FULL_SCENARIO_COUNT =
  NUM_DISRUPTIONS *
  NUM_MELT_REGIMES *
  NUM_DEMAND_REGIMES *
  NUM_CAP_LEVELS *
  NUM_RULES *
  NUM_POLICIES;

export function decodeScenarioId(scId: number): ScenarioParams {
  let rem = scId;
  const policy = rem % NUM_POLICIES;
  rem = Math.floor(rem / NUM_POLICIES);
  const rule = rem % NUM_RULES;
  rem = Math.floor(rem / NUM_RULES);
  const capLevel = rem % NUM_CAP_LEVELS;
  rem = Math.floor(rem / NUM_CAP_LEVELS);
  const demandRegime = rem % NUM_DEMAND_REGIMES;
  rem = Math.floor(rem / NUM_DEMAND_REGIMES);
  const meltRegime = rem % NUM_MELT_REGIMES;
  rem = Math.floor(rem / NUM_MELT_REGIMES);
  const disruption = rem % NUM_DISRUPTIONS;

  return {
    scId,
    disruption,
    meltRegime,
    demandRegime,
    capLevel,
    rule,
    policy,
    repIdx: scId % 30,
    placeboTag: 0,
  };
}

export function buildSmallScenarioList(): ScenarioParams[] {
  // 540 scenarios covering all factor levels evenly: 10 * 9 * 6 = 540
  const list: ScenarioParams[] = [];
  let idx = 0;
  for (let d = 0; d < NUM_DISRUPTIONS; d++) {
    for (let m = 0; m < NUM_MELT_REGIMES; m++) {
      for (let r = 0; r < NUM_RULES; r++) {
        const dem = (d + m + r) % NUM_DEMAND_REGIMES;
        const cap = (d + r) % NUM_CAP_LEVELS;
        const pol = (m + r) % NUM_POLICIES;
        const scId =
          ((((d * NUM_MELT_REGIMES + m) * NUM_DEMAND_REGIMES + dem) * NUM_CAP_LEVELS + cap) *
            NUM_RULES +
            r) *
            NUM_POLICIES +
          pol;
        list.push({
          scId,
          disruption: d,
          meltRegime: m,
          demandRegime: dem,
          capLevel: cap,
          rule: r,
          policy: pol,
          repIdx: idx % 30,
          placeboTag: 0,
        });
        idx++;
      }
    }
  }
  return list;
}

export function evaluateFullScenario(
  params: ScenarioParams,
  ws: SimulationWorkspace,
  baseSeed: number = 0x512a19a6
): ScenarioResult {
  const mRes = runScenarioModel(params, ws, baseSeed);
  const pRes = EvaluateAllPairs(ws, mRes.seed, params.policy, params.disruption);
  return {
    scId: mRes.scId,
    disruption: mRes.disruption,
    meltRegime: mRes.meltRegime,
    demandRegime: mRes.demandRegime,
    capLevel: mRes.capLevel,
    rule: mRes.rule,
    policy: mRes.policy,
    repIdx: mRes.repIdx,
    seed: mRes.seed,
    deliveryRatio: mRes.deliveryRatio,
    lateSeasonDeliveryRatio: mRes.lateSeasonDeliveryRatio,
    criticalReliability: mRes.criticalReliability,
    spillRatio: mRes.spillRatio,
    evapSeepRatio: mRes.evapSeepRatio,
    meanStorageUtil: mRes.meanStorageUtil,
    meanSedimentLoad: mRes.meanSedimentLoad,
    queueBacklogRatio: mRes.queueBacklogRatio,
    fairnessGini: mRes.fairnessGini,
    ledgerResidualFrac: mRes.ledgerResidualFrac,
    activePairs: pRes.activePairs,
    selfPairs: pRes.selfPairs,
    sameEcoPairs: pRes.sameEcoPairs,
    crossEcoPairs: pRes.crossEcoPairs,
    pairCouplingRate: pRes.pairCouplingRate,
    pairScoreMean: pRes.pairScoreMean,
    reason0: pRes.reason0,
    reason1: pRes.reason1,
    reason2: pRes.reason2,
    reason3: pRes.reason3,
    reason4: pRes.reason4,
    reason5: pRes.reason5,
    netUtilityScore: mRes.netUtilityScore,
  };
}

export interface EcosystemBenchRow {
  ecoId: number;
  ecoName: string;
  meanDeliveryRatio: number;
  meanDemandM3: number;
  meanDeliveredM3: number;
}

export function runEcosystemBenchmarks(ws: SimulationWorkspace): EcosystemBenchRow[] {
  const ecoDeliv = new Float64Array(NUM_ECOSYSTEMS);
  const ecoDem = new Float64Array(NUM_ECOSYSTEMS);
  // Run 12 representative stress scenarios and aggregate ecosystem totals
  const sampleIds = [0, 1080, 5400, 12960, 21600, 32400, 43200, 54000, 64800, 75600, 86400, 95000];
  for (const scId of sampleIds) {
    const p = decodeScenarioId(scId);
    runScenarioModel(p, ws);
    for (let e = 0; e < NUM_ECOSYSTEMS; e++) {
      ecoDeliv[e] += ws.ecoDeliveredTotal[e];
      ecoDem[e] += ws.ecoDemandTotal[e];
    }
  }
  const rows: EcosystemBenchRow[] = [];
  for (let e = 0; e < NUM_ECOSYSTEMS; e++) {
    rows.push({
      ecoId: e,
      ecoName: ALL_ECOSYSTEMS[e],
      meanDeliveryRatio: ecoDem[e] > 0 ? ecoDeliv[e] / ecoDem[e] : 1.0,
      meanDemandM3: ecoDem[e] / sampleIds.length,
      meanDeliveredM3: ecoDeliv[e] / sampleIds.length,
    });
  }
  return rows;
}
