// 6-axis factorial scenario grid for S46 Jiaozi (97,200 scenarios):
// 10 disruptions (D0..D9) x 9 spend regimes (SPD_0..SPD_8) x 5 trust regimes (TRU_0..TRU_4)
// x 4 capacity classes (CAP_0..CAP_3) x 6 issuance rules (RULE_0..RULE_5) x 9 policies (POL_0..POL_8).

export const NUM_DISRUPTIONS = 10;
export const NUM_SPEND_REGIMES = 9;
export const NUM_TRUST_REGIMES = 5;
export const NUM_CAP_CLASSES = 4;
export const NUM_ISSUE_RULES = 6;
export const NUM_POLICIES = 9;
export const TOTAL_SCENARIOS =
  NUM_DISRUPTIONS *
  NUM_SPEND_REGIMES *
  NUM_TRUST_REGIMES *
  NUM_CAP_CLASSES *
  NUM_ISSUE_RULES *
  NUM_POLICIES; // 97,200

export const NUM_TICKS = 630;
export const SEASON_TICKS = 210; // 3 synthetic trading seasons x 210 ticks = 630 ticks

export const DISRUPTION_CODES: readonly string[] = [
  "D0_Nominal",
  "D1_TrustShock",
  "D2_ReserveFreeze",
  "D3_HarvestCashCrunch",
  "D4_MerchantExit",
  "D5_FakeTokenWave",
  "D6_FloodCut",
  "D7_PayrollInjection",
  "D8_ConversionFeeSpike",
  "D9_CompoundTrustHarvest",
];

export const SPEND_REGIME_CODES: readonly string[] = [
  "SPD_0_LowStable",
  "SPD_1_MedStable",
  "SPD_2_WeeklyMarketPeak",
  "SPD_3_HarvestPeak",
  "SPD_4_SchoolYearSeason",
  "SPD_5_RightTailed",
  "SPD_6_SemesterPattern",
  "SPD_7_TrendShift",
  "SPD_8_ClusterCorrelated",
];

export const TRUST_REGIME_CODES: readonly string[] = [
  "TRU_0_HighStable",
  "TRU_1_SlowErosion",
  "TRU_2_Seasonal",
  "TRU_3_HeavyTailJump",
  "TRU_4_ClusterCorrelatedLoss",
];

export const CAPACITY_CODES: readonly string[] = [
  "CAP_0_Compact",
  "CAP_1_Standard",
  "CAP_2_Expanded",
  "CAP_3_DeepFederation",
];

export const ISSUE_RULE_CODES: readonly string[] = [
  "RULE_0_FullReserve",
  "RULE_1_FractionalReserve",
  "RULE_2_DemurrageDecay",
  "RULE_3_WorkBackedIssue",
  "RULE_4_TieredConversion",
  "RULE_5_TrustLinkedCap",
];

export const POLICY_CODES: readonly string[] = [
  "POL_0",
  "POL_1",
  "POL_2",
  "POL_3",
  "POL_4",
  "POL_5",
  "POL_6",
  "POL_7",
  "POL_8",
];

export interface CapacityProfile {
  initialSupply: number;      // token-unit
  initialReserve: number;     // reserve-unit
  maxIssuePerTick: number;    // token-unit / tick
  clearingCapacity: number;   // payment-unit / tick
  baseReachRatio: number;     // cross-network acceptance base
  redemptionDeskCap: number;  // token-unit / tick
}

export const CAPACITY_PROFILES: readonly CapacityProfile[] = [
  {
    initialSupply: 18000,
    initialReserve: 16200,
    maxIssuePerTick: 420,
    clearingCapacity: 520,
    baseReachRatio: 0.61,
    redemptionDeskCap: 340,
  },
  {
    initialSupply: 26000,
    initialReserve: 24700,
    maxIssuePerTick: 600,
    clearingCapacity: 740,
    baseReachRatio: 0.67,
    redemptionDeskCap: 490,
  },
  {
    initialSupply: 36000,
    initialReserve: 36000,
    maxIssuePerTick: 820,
    clearingCapacity: 980,
    baseReachRatio: 0.73,
    redemptionDeskCap: 660,
  },
  {
    initialSupply: 48000,
    initialReserve: 50400,
    maxIssuePerTick: 1080,
    clearingCapacity: 1280,
    baseReachRatio: 0.78,
    redemptionDeskCap: 880,
  },
];

export interface DisruptionWindow {
  startTick: number;
  durationTicks: number;
  affectedClusterMask: number; // 10-bit mask over CLU_0..CLU_9
  trustDropMagnitude: number;
  reserveFreezeFrac: number;
  redemptionSurgeMult: number;
  merchantExitFrac: number;
  fakeRejectionAdd: number;
  clearingCutFrac: number;
  payrollBoostMult: number;
  feeSpikeAddBps: number;
}

export const DISRUPTION_WINDOWS: readonly DisruptionWindow[] = [
  // D0_Nominal
  {
    startTick: 0, durationTicks: 0, affectedClusterMask: 0,
    trustDropMagnitude: 0, reserveFreezeFrac: 0, redemptionSurgeMult: 1.0,
    merchantExitFrac: 0, fakeRejectionAdd: 0, clearingCutFrac: 0,
    payrollBoostMult: 1.0, feeSpikeAddBps: 0,
  },
  // D1_TrustShock (40 ticks per season cycle)
  {
    startTick: 70, durationTicks: 40, affectedClusterMask: 0b0011111111,
    trustDropMagnitude: 0.24, reserveFreezeFrac: 0, redemptionSurgeMult: 1.48,
    merchantExitFrac: 0.14, fakeRejectionAdd: 0.04, clearingCutFrac: 0.05,
    payrollBoostMult: 1.0, feeSpikeAddBps: 45,
  },
  // D2_ReserveFreeze (35 ticks)
  {
    startTick: 85, durationTicks: 35, affectedClusterMask: 0b0000111100,
    trustDropMagnitude: 0.11, reserveFreezeFrac: 0.34, redemptionSurgeMult: 1.32,
    merchantExitFrac: 0.06, fakeRejectionAdd: 0.0, clearingCutFrac: 0.12,
    payrollBoostMult: 1.0, feeSpikeAddBps: 30,
  },
  // D3_HarvestCashCrunch (one full 210-tick season: ticks 210..419)
  {
    startTick: 210, durationTicks: 210, affectedClusterMask: 0b0010101010,
    trustDropMagnitude: 0.08, reserveFreezeFrac: 0.06, redemptionSurgeMult: 2.35,
    merchantExitFrac: 0.05, fakeRejectionAdd: 0.0, clearingCutFrac: 0.08,
    payrollBoostMult: 1.0, feeSpikeAddBps: 60,
  },
  // D4_MerchantExit (40 ticks)
  {
    startTick: 110, durationTicks: 40, affectedClusterMask: 0b0101010000,
    trustDropMagnitude: 0.14, reserveFreezeFrac: 0, redemptionSurgeMult: 1.28,
    merchantExitFrac: 0.38, fakeRejectionAdd: 0.02, clearingCutFrac: 0.10,
    payrollBoostMult: 1.0, feeSpikeAddBps: 25,
  },
  // D5_FakeTokenWave (30 ticks)
  {
    startTick: 130, durationTicks: 30, affectedClusterMask: 0b1111000011,
    trustDropMagnitude: 0.18, reserveFreezeFrac: 0, redemptionSurgeMult: 1.35,
    merchantExitFrac: 0.16, fakeRejectionAdd: 0.22, clearingCutFrac: 0.06,
    payrollBoostMult: 1.0, feeSpikeAddBps: 35,
  },
  // D6_FloodCut (30 ticks)
  {
    startTick: 150, durationTicks: 30, affectedClusterMask: 0b0000000111,
    trustDropMagnitude: 0.09, reserveFreezeFrac: 0.08, redemptionSurgeMult: 1.18,
    merchantExitFrac: 0.08, fakeRejectionAdd: 0.0, clearingCutFrac: 0.45,
    payrollBoostMult: 1.0, feeSpikeAddBps: 20,
  },
  // D7_PayrollInjection (30 ticks)
  {
    startTick: 60, durationTicks: 30, affectedClusterMask: 0b0011110000,
    trustDropMagnitude: 0.03, reserveFreezeFrac: 0, redemptionSurgeMult: 1.24,
    merchantExitFrac: 0.0, fakeRejectionAdd: 0.0, clearingCutFrac: 0.04,
    payrollBoostMult: 1.75, feeSpikeAddBps: 15,
  },
  // D8_ConversionFeeSpike (one season: ticks 210..419)
  {
    startTick: 210, durationTicks: 210, affectedClusterMask: 0b1111111111,
    trustDropMagnitude: 0.07, reserveFreezeFrac: 0.04, redemptionSurgeMult: 0.88,
    merchantExitFrac: 0.04, fakeRejectionAdd: 0.0, clearingCutFrac: 0.05,
    payrollBoostMult: 1.0, feeSpikeAddBps: 240,
  },
  // D9_CompoundTrustHarvest (compound D1 + D3)
  {
    startTick: 210, durationTicks: 210, affectedClusterMask: 0b1111111111,
    trustDropMagnitude: 0.28, reserveFreezeFrac: 0.12, redemptionSurgeMult: 2.55,
    merchantExitFrac: 0.19, fakeRejectionAdd: 0.06, clearingCutFrac: 0.14,
    payrollBoostMult: 1.0, feeSpikeAddBps: 95,
  },
];

export interface ScenarioCoord {
  scenarioId: number;
  disruption: number;   // 0..9
  spendRegime: number;  // 0..8
  trustRegime: number;  // 0..4
  capClass: number;     // 0..3
  issueRule: number;    // 0..5
  policy: number;       // 0..8
  // CRN base cell index (identical across all 9 policies POL_0..POL_8)
  crnCellId: number;
  seedHi: number;
  seedLo: number;
}

export function decodeScenario(scenarioId: number): ScenarioCoord {
  let rem = scenarioId;
  const policy = rem % NUM_POLICIES;
  rem = Math.floor(rem / NUM_POLICIES);
  const issueRule = rem % NUM_ISSUE_RULES;
  rem = Math.floor(rem / NUM_ISSUE_RULES);
  const capClass = rem % NUM_CAP_CLASSES;
  rem = Math.floor(rem / NUM_CAP_CLASSES);
  const trustRegime = rem % NUM_TRUST_REGIMES;
  rem = Math.floor(rem / NUM_TRUST_REGIMES);
  const spendRegime = rem % NUM_SPEND_REGIMES;
  rem = Math.floor(rem / NUM_SPEND_REGIMES);
  const disruption = rem % NUM_DISRUPTIONS;

  // CRN key ignores policy so POL_0..POL_8 receive identical stochastic shocks on the same cell.
  const crnCellId = Math.floor(scenarioId / NUM_POLICIES);
  const seedHi = (0x54616e6f ^ Math.imul(crnCellId + 1, 2654435761)) >>> 0;
  const seedLo = (0x4a69616f ^ Math.imul(crnCellId + 17, 2246822519)) >>> 0;

  return {
    scenarioId,
    disruption,
    spendRegime,
    trustRegime,
    capClass,
    issueRule,
    policy,
    crnCellId,
    seedHi,
    seedLo,
  };
}

export function isDisruptionActive(disruption: number, tick: number): boolean {
  if (disruption === 0) return false;
  const w = DISRUPTION_WINDOWS[disruption];
  if (w.durationTicks >= SEASON_TICKS) {
    return tick >= w.startTick && tick < w.startTick + w.durationTicks;
  }
  // Recurring shock window once per 210-tick synthetic trading season
  const seasonPos = tick % SEASON_TICKS;
  return seasonPos >= w.startTick && seasonPos < w.startTick + w.durationTicks;
}

// Compute deterministic + seasonal spending demand multiplier for SPD_0..SPD_8.
export function spendRegimeMultiplier(spendRegime: number, tick: number, shockZ: number, clusterStress: number): number {
  const sPos = tick % SEASON_TICKS;
  const phase = (2.0 * Math.PI * sPos) / SEASON_TICKS;
  switch (spendRegime) {
    case 0: // LowStable
      return Math.max(0.45, 0.78 + 0.05 * shockZ);
    case 1: // MedStable
      return Math.max(0.55, 1.00 + 0.07 * shockZ);
    case 2: // WeeklyMarketPeak (period 7 ticks)
      return Math.max(0.60, 1.04 + (tick % 7 === 5 || tick % 7 === 6 ? 0.36 : -0.08) + 0.08 * shockZ);
    case 3: // HarvestPeak (peaks in middle third of each season)
      return Math.max(0.55, 0.96 + 0.42 * Math.max(0, Math.sin(phase - 0.6)) + 0.09 * shockZ);
    case 4: // SchoolYearSeason (peaks at start of each 210-tick season)
      return Math.max(0.55, 0.94 + (sPos < 35 ? 0.44 : -0.05) + 0.08 * shockZ);
    case 5: // RightTailed (exp shock)
      return Math.max(0.60, 0.92 * Math.exp(Math.min(0.85, 0.24 * shockZ)));
    case 6: // SemesterPattern (two humps per season)
      return Math.max(0.55, 1.00 + 0.26 * Math.cos(2.0 * phase) + 0.08 * shockZ);
    case 7: // TrendShift (upward drift across 630 ticks)
      return Math.max(0.60, 0.85 + 0.34 * (tick / NUM_TICKS) + 0.08 * shockZ);
    case 8: // ClusterCorrelated
    default:
      return Math.max(0.50, 0.98 + 0.32 * clusterStress + 0.09 * shockZ);
  }
}

// Compute trust regime drift & heavy-tail jump intensity for TRU_0..TRU_4.
export function trustRegimeSignal(trustRegime: number, tick: number, jumpDraw: number, clusterShock: number): number {
  const sPos = tick % SEASON_TICKS;
  switch (trustRegime) {
    case 0: // HighStable
      return 0.002 - 0.15 * jumpDraw;
    case 1: // SlowErosion
      return -0.00055 * (1.0 + tick / NUM_TICKS) - 0.20 * jumpDraw;
    case 2: // Seasonal
      return -0.004 * Math.sin((2.0 * Math.PI * sPos) / SEASON_TICKS) - 0.18 * jumpDraw;
    case 3: // HeavyTailJump
      return -0.0003 - 0.95 * jumpDraw;
    case 4: // ClusterCorrelatedLoss
    default:
      return -0.0004 - 0.45 * clusterShock - 0.35 * jumpDraw;
  }
}

// Deterministic 180-scenario small grid covering all 10 disruptions, 9 policies, and key regimes.
export function selectSmallScenarioIds(): number[] {
  const ids: number[] = [];
  for (let d = 0; d < NUM_DISRUPTIONS; d++) {
    for (let idx = 0; idx < 2; idx++) {
      const spd = (d + idx * 3) % NUM_SPEND_REGIMES;
      const tru = (d + idx * 2) % NUM_TRUST_REGIMES;
      const cap = (d + idx) % NUM_CAP_CLASSES;
      const rule = (d + idx * 2) % NUM_ISSUE_RULES;
      for (let pol = 0; pol < NUM_POLICIES; pol++) {
        const scId =
          ((((d * NUM_SPEND_REGIMES + spd) * NUM_TRUST_REGIMES + tru) * NUM_CAP_CLASSES + cap) *
            NUM_ISSUE_RULES +
            rule) *
            NUM_POLICIES +
          pol;
        ids.push(scId);
      }
    }
  }
  return ids; // 10 * 2 * 9 = 180 scenarios
}

// Deterministic 360-scenario sentinel subset (40 CRN cells x 9 policies) -> 360 * 64 = 23,040 trace records.
export function selectSentinelScenarioSet(): Set<number> {
  const set = new Set<number>();
  for (let d = 0; d < NUM_DISRUPTIONS; d++) {
    for (let rep = 0; rep < 4; rep++) {
      const spd = (d * 2 + rep * 2) % NUM_SPEND_REGIMES;
      const tru = (d + rep) % NUM_TRUST_REGIMES;
      const cap = rep % NUM_CAP_CLASSES;
      const rule = (d + rep) % NUM_ISSUE_RULES;
      for (let pol = 0; pol < NUM_POLICIES; pol++) {
        const scId =
          ((((d * NUM_SPEND_REGIMES + spd) * NUM_TRUST_REGIMES + tru) * NUM_CAP_CLASSES + cap) *
            NUM_ISSUE_RULES +
            rule) *
            NUM_POLICIES +
          pol;
        set.add(scId);
      }
    }
  }
  return set;
}
