/**
 * Core Alpage (S12) 630-tick simulation runner and independent integer WaterLedger.
 */

import { EntityRegistry, NUM_ECOSYSTEMS, NUM_ENTITIES, getRegistry } from "./registry.js";
import { Rng, deriveScenarioSeed } from "./rng.js";
import {
  GenerateSeasonalMeltPulse,
  MeltTickOutput,
  TOTAL_TICKS,
  TICKS_PER_CYCLE,
} from "./melt.js";
import { CascadeTickStats, CAPACITY_LEVELS, RouteCascadeStorage } from "./cascade.js";
import { AllocateByPriorityAndQueue, AllocationTickStats } from "./allocation.js";

export interface ScenarioParams {
  scId: number;
  disruption: number;   // 0..9
  meltRegime: number;   // 0..8
  demandRegime: number; // 0..4
  capLevel: number;     // 0..3
  rule: number;         // 0..5
  policy: number;       // 0..8
  repIdx: number;       // 0..29
  placeboTag: number;   // 0 or 1 (must be bit-identical)
}

export interface ScenarioResult {
  scId: number;
  disruption: number;
  meltRegime: number;
  demandRegime: number;
  capLevel: number;
  rule: number;
  policy: number;
  repIdx: number;
  seed: number;
  deliveryRatio: number;
  lateSeasonDeliveryRatio: number;
  criticalReliability: number;
  spillRatio: number;
  evapSeepRatio: number;
  meanStorageUtil: number;
  meanSedimentLoad: number;
  queueBacklogRatio: number;
  fairnessGini: number;
  ledgerResidualFrac: number;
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
  netUtilityScore: number;
}

export class SimulationWorkspace {
  readonly reg: EntityRegistry;
  readonly snowpack: Float64Array;
  readonly storage: Float64Array;
  readonly sedimentLoad: Float64Array;
  readonly inflowBuf: Float64Array;
  readonly lagStride = 8;
  readonly lagPipe: Float64Array;
  readonly availableOut: Float64Array;
  readonly queueBacklog: Float64Array;

  readonly ecoDeliveredTotal: Float64Array;
  readonly ecoDemandTotal: Float64Array;

  readonly meltOut: MeltTickOutput;
  readonly cascadeStats: CascadeTickStats;
  readonly allocStats: AllocationTickStats;

  // Pair evaluation pre-allocated buffers (zero alloc in pair loop)
  readonly pairBitmap: Uint8Array;
  readonly entCluster: Uint8Array;
  readonly entTier: Uint8Array;
  readonly entEco: Uint8Array;
  readonly entPrio: Uint8Array;
  readonly entDeficitQ: Uint16Array;
  readonly entStorageQ: Uint16Array;
  readonly entSedQ: Uint16Array;
  readonly reasonCounts: Uint32Array;

  constructor() {
    this.reg = getRegistry();
    this.snowpack = new Float64Array(NUM_ENTITIES);
    this.storage = new Float64Array(NUM_ENTITIES);
    this.sedimentLoad = new Float64Array(NUM_ENTITIES);
    this.inflowBuf = new Float64Array(NUM_ENTITIES);
    this.lagPipe = new Float64Array(NUM_ENTITIES * this.lagStride);
    this.availableOut = new Float64Array(NUM_ENTITIES);
    this.queueBacklog = new Float64Array(NUM_ENTITIES);

    this.ecoDeliveredTotal = new Float64Array(NUM_ECOSYSTEMS);
    this.ecoDemandTotal = new Float64Array(NUM_ECOSYSTEMS);

    this.meltOut = {
      totalSnowmeltM3: 0,
      evapMultiplier: 1,
      seepageMultiplier: 1,
      sedimentInflux: 0,
      gateThrottle: 1,
      demandHeatMultiplier: 1,
      forecastErrorNoise: 0,
    };

    this.cascadeStats = {
      totalEvapM3: 0,
      totalSeepM3: 0,
      totalSpillM3: 0,
      totalTransferM3: 0,
      totalFlushM3: 0,
      meanStorageUtil: 0,
      meanSedimentLoad: 0,
    };

    this.allocStats = {
      totalDemandM3: 0,
      totalDeliveredM3: 0,
      totalShortfallM3: 0,
      totalQueueBacklogM3: 0,
      criticalShortfallM3: 0,
      lateSeasonDeliveredM3: 0,
      lateSeasonDemandM3: 0,
      ecoDeliveredSums: new Float64Array(NUM_ECOSYSTEMS),
      ecoDemandSums: new Float64Array(NUM_ECOSYSTEMS),
      priorityDelivered: new Float64Array(4),
      priorityDemand: new Float64Array(4),
    };

    this.pairBitmap = new Uint8Array(NUM_ENTITIES * NUM_ENTITIES);
    this.entCluster = new Uint8Array(this.reg.clusterId);
    this.entTier = new Uint8Array(this.reg.tier);
    this.entEco = new Uint8Array(this.reg.ecoId);
    this.entPrio = new Uint8Array(this.reg.priorityClass);
    this.entDeficitQ = new Uint16Array(NUM_ENTITIES);
    this.entStorageQ = new Uint16Array(NUM_ENTITIES);
    this.entSedQ = new Uint16Array(NUM_ENTITIES);
    this.reasonCounts = new Uint32Array(6);
  }
}

export function computeGini(values: Float64Array, len: number): number {
  let sum = 0;
  for (let i = 0; i < len; i++) sum += values[i];
  if (sum <= 0) return 0;
  let diffSum = 0;
  for (let i = 0; i < len; i++) {
    const vi = values[i];
    for (let j = 0; j < len; j++) {
      diffSum += Math.abs(vi - values[j]);
    }
  }
  return diffSum / (2 * len * sum);
}

export function runScenarioModel(
  params: ScenarioParams,
  ws: SimulationWorkspace,
  baseSeed: number = 0x512a19a6
): Omit<
  ScenarioResult,
  | "activePairs"
  | "selfPairs"
  | "sameEcoPairs"
  | "crossEcoPairs"
  | "pairCouplingRate"
  | "pairScoreMean"
  | "reason0"
  | "reason1"
  | "reason2"
  | "reason3"
  | "reason4"
  | "reason5"
> & {
  seed: number;
  sumInflowM3: number;
  sumDeliveredM3: number;
  sumDemandM3: number;
} {
  // Note: placeboTag is intentionally ignored in RNG and state transitions so placebo runs are bit-identical
  const seed = deriveScenarioSeed(baseSeed, params.scId, params.repIdx);
  const rng = new Rng(seed);
  const reg = ws.reg;
  const capScale = CAPACITY_LEVELS[params.capLevel] ?? 1.0;

  ws.sedimentLoad.fill(0.03);
  ws.lagPipe.fill(0);
  ws.availableOut.fill(0);
  ws.queueBacklog.fill(0);
  ws.ecoDeliveredTotal.fill(0);
  ws.ecoDemandTotal.fill(0);

  let initialStorageM3 = 0;
  for (let i = 0; i < NUM_ENTITIES; i++) {
    ws.snowpack[i] = reg.snowpackCapM3[i] * 0.42;
    const initS = reg.storageCapM3[i] * capScale * 0.46;
    ws.storage[i] = initS;
    initialStorageM3 += initS;
  }

  // Independent integer ledger in thousandths of m3 (liters)
  let ledgerInitialLiters = Math.round(initialStorageM3 * 1000);
  let ledgerInflowLiters = 0;
  let ledgerOutflowLiters = 0;

  let sumMelt = 0;
  let sumEvap = 0;
  let sumSeep = 0;
  let sumSpill = 0;
  let sumDemand = 0;
  let sumDelivered = 0;
  let sumCritShortfall = 0;
  let sumCritDemand = 0;
  let sumLateDelivered = 0;
  let sumLateDemand = 0;
  let sumQueue = 0;
  let sumUtil = 0;
  let sumSed = 0;

  for (let tick = 0; tick < TOTAL_TICKS; tick++) {
    GenerateSeasonalMeltPulse(
      tick,
      params.meltRegime,
      params.disruption,
      params.policy,
      rng,
      reg,
      ws.snowpack,
      ws.inflowBuf,
      ws.meltOut
    );

    RouteCascadeStorage(
      tick,
      params.capLevel,
      params.rule,
      params.policy,
      ws.meltOut,
      reg,
      ws.storage,
      ws.sedimentLoad,
      ws.inflowBuf,
      ws.lagPipe,
      ws.lagStride,
      ws.availableOut,
      ws.cascadeStats
    );

    AllocateByPriorityAndQueue(
      tick,
      params.demandRegime,
      params.rule,
      params.policy,
      ws.meltOut,
      reg,
      rng,
      ws.storage,
      ws.availableOut,
      ws.queueBacklog,
      ws.allocStats
    );

    sumMelt += ws.meltOut.totalSnowmeltM3;
    sumEvap += ws.cascadeStats.totalEvapM3;
    sumSeep += ws.cascadeStats.totalSeepM3;
    sumSpill += ws.cascadeStats.totalSpillM3;
    sumDemand += ws.allocStats.totalDemandM3;
    sumDelivered += ws.allocStats.totalDeliveredM3;
    sumCritShortfall += ws.allocStats.criticalShortfallM3;
    sumCritDemand += ws.allocStats.priorityDemand[0];
    sumLateDelivered += ws.allocStats.lateSeasonDeliveredM3;
    sumLateDemand += ws.allocStats.lateSeasonDemandM3;
    sumQueue += ws.allocStats.totalQueueBacklogM3;
    sumUtil += ws.cascadeStats.meanStorageUtil;
    sumSed += ws.cascadeStats.meanSedimentLoad;

    for (let e = 0; e < NUM_ECOSYSTEMS; e++) {
      ws.ecoDeliveredTotal[e] += ws.allocStats.ecoDeliveredSums[e];
      ws.ecoDemandTotal[e] += ws.allocStats.ecoDemandSums[e];
    }

    ledgerInflowLiters += Math.round(ws.meltOut.totalSnowmeltM3 * 1000);
    ledgerOutflowLiters += Math.round(
      (ws.cascadeStats.totalEvapM3 +
        ws.cascadeStats.totalSeepM3 +
        ws.cascadeStats.totalSpillM3 +
        ws.cascadeStats.totalFlushM3 +
        ws.allocStats.totalDeliveredM3) *
        1000
    );
  }

  // Final stored + in-pipe water for conservation check
  let finalStorageM3 = 0;
  for (let i = 0; i < NUM_ENTITIES; i++) {
    finalStorageM3 += ws.storage[i];
    for (let k = 0; k < ws.lagStride; k++) {
      finalStorageM3 += ws.lagPipe[i * ws.lagStride + k];
    }
  }
  const ledgerFinalLiters = Math.round(finalStorageM3 * 1000);
  const expectedFinalLiters = ledgerInitialLiters + ledgerInflowLiters - ledgerOutflowLiters;
  const ledgerResidualFrac =
    Math.abs(expectedFinalLiters - ledgerFinalLiters) / Math.max(1, ledgerInitialLiters + ledgerInflowLiters);

  // Quantize entity states for EvaluateAllPairs
  for (let i = 0; i < NUM_ENTITIES; i++) {
    const cap = Math.max(1, reg.storageCapM3[i] * capScale);
    const fill = Math.min(1, Math.max(0, ws.storage[i] / cap));
    ws.entStorageQ[i] = Math.round(fill * 1000);
    const qRatio = reg.baseDemandM3[i] > 0 ? Math.min(1, ws.queueBacklog[i] / (reg.baseDemandM3[i] * 8)) : 0;
    ws.entDeficitQ[i] = Math.round(qRatio * 1000);
    ws.entSedQ[i] = Math.round(Math.min(1, ws.sedimentLoad[i]) * 1000);
  }

  const ecoFulfill = new Float64Array(NUM_ECOSYSTEMS);
  for (let e = 0; e < NUM_ECOSYSTEMS; e++) {
    ecoFulfill[e] = ws.ecoDemandTotal[e] > 0 ? ws.ecoDeliveredTotal[e] / ws.ecoDemandTotal[e] : 1.0;
  }

  const deliveryRatio = sumDemand > 0 ? sumDelivered / sumDemand : 1.0;
  const lateSeasonDeliveryRatio = sumLateDemand > 0 ? sumLateDelivered / sumLateDemand : 1.0;
  const criticalReliability = sumCritDemand > 0 ? Math.max(0, 1 - sumCritShortfall / sumCritDemand) : 1.0;
  const spillRatio = sumMelt > 0 ? sumSpill / sumMelt : 0;
  const evapSeepRatio = sumMelt > 0 ? (sumEvap + sumSeep) / sumMelt : 0;
  const meanStorageUtil = sumUtil / TOTAL_TICKS;
  const meanSedimentLoad = sumSed / TOTAL_TICKS;
  const queueBacklogRatio = sumDemand > 0 ? sumQueue / sumDemand : 0;
  const fairnessGini = computeGini(ecoFulfill, NUM_ECOSYSTEMS);

  const netUtilityScore =
    0.40 * deliveryRatio +
    0.25 * lateSeasonDeliveryRatio +
    0.25 * criticalReliability -
    0.15 * spillRatio -
    0.12 * fairnessGini -
    0.10 * Math.min(1, queueBacklogRatio * 0.25);

  return {
    scId: params.scId,
    disruption: params.disruption,
    meltRegime: params.meltRegime,
    demandRegime: params.demandRegime,
    capLevel: params.capLevel,
    rule: params.rule,
    policy: params.policy,
    repIdx: params.repIdx,
    seed,
    deliveryRatio,
    lateSeasonDeliveryRatio,
    criticalReliability,
    spillRatio,
    evapSeepRatio,
    meanStorageUtil,
    meanSedimentLoad,
    queueBacklogRatio,
    fairnessGini,
    ledgerResidualFrac,
    netUtilityScore,
    sumInflowM3: sumMelt,
    sumDeliveredM3: sumDelivered,
    sumDemandM3: sumDemand,
  };
}
