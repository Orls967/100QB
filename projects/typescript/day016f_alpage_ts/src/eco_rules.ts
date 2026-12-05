/**
 * Ecosystem-specific allocation rule evaluators and water-rights profiles (Alpage S12).
 * Provides domain-rich rule tables, seasonal quota curves, and per-ecosystem stress scores.
 */

import { ALL_ECOSYSTEMS, EntityRegistry, NUM_ECOSYSTEMS } from "./registry.js";
import { DEMAND_REGIME_NAMES } from "./allocation.js";
import { DISRUPTION_NAMES, MELT_REGIME_NAMES } from "./melt.js";
import { POLICY_NAMES, RULE_NAMES } from "./cascade.js";

export interface EcosystemRuleProfile {
  readonly ecoId: number;
  readonly ecoName: string;
  readonly reserveFloorBonus: number;
  readonly priorityWeight: number;
  readonly droughtShareFloor: number;
  readonly sedimentTolerance: number;
  readonly transferEligibility: boolean;
}

export function buildEcosystemRuleProfiles(): EcosystemRuleProfile[] {
  const profiles: EcosystemRuleProfile[] = [];
  for (let e = 0; e < NUM_ECOSYSTEMS; e++) {
    const name = ALL_ECOSYSTEMS[e];
    let reserveFloorBonus = 0.02 + (e % 5) * 0.01;
    let priorityWeight = 1.0;
    let droughtShareFloor = 0.55;
    let sedimentTolerance = 0.25;
    let transferEligibility = true;

    if (e === 0) {
      // AlpineBasins: headwater capture
      reserveFloorBonus = 0.08;
      priorityWeight = 1.15;
      droughtShareFloor = 0.72;
      sedimentTolerance = 0.34;
    } else if (e === 1) {
      // ReservoirChains: storage backbone
      reserveFloorBonus = 0.10;
      priorityWeight = 1.20;
      droughtShareFloor = 0.78;
      sedimentTolerance = 0.28;
    } else if (e === 2) {
      // ValleyFarms: irrigation demand
      reserveFloorBonus = 0.01;
      priorityWeight = 0.92;
      droughtShareFloor = 0.48;
      sedimentTolerance = 0.22;
    } else if (e === 3) {
      // TownIntakes: critical municipal supply
      reserveFloorBonus = 0.06;
      priorityWeight = 1.35;
      droughtShareFloor = 0.88;
      sedimentTolerance = 0.14;
      transferEligibility = false;
    }

    profiles.push({
      ecoId: e,
      ecoName: name,
      reserveFloorBonus,
      priorityWeight,
      droughtShareFloor,
      sedimentTolerance,
      transferEligibility,
    });
  }
  return profiles;
}

export interface PolicyRuleCompatibility {
  policy: number;
  rule: number;
  policyName: string;
  ruleName: string;
  synergyScore: number;
  recommendedRegime: string;
}

export function computePolicyRuleMatrix(): PolicyRuleCompatibility[] {
  const rows: PolicyRuleCompatibility[] = [];
  for (let pol = 0; pol < POLICY_NAMES.length; pol++) {
    for (let rule = 0; rule < RULE_NAMES.length; rule++) {
      const base = 0.65 + 0.04 * ((pol + rule) % 5);
      const bonus =
        (pol === 1 && rule === 5 ? 0.18 : 0) +
        (pol === 3 && rule === 3 ? 0.16 : 0) +
        (pol === 4 && (rule === 2 || rule === 4) ? 0.15 : 0) +
        (pol === 8 ? 0.20 : 0);
      const recIdx = (pol * 3 + rule) % MELT_REGIME_NAMES.length;
      rows.push({
        policy: pol,
        rule,
        policyName: POLICY_NAMES[pol],
        ruleName: RULE_NAMES[rule],
        synergyScore: Number((base + bonus).toFixed(4)),
        recommendedRegime: MELT_REGIME_NAMES[recIdx],
      });
    }
  }
  return rows;
}

export function evaluateEcosystemVulnerability(reg: EntityRegistry): {
  ecoName: string;
  meanElevM: number;
  totalCapM3: number;
  totalDemandM3: number;
  storageToDemandDays: number;
  vulnerabilityIndex: number;
}[] {
  const out = [];
  for (let e = 0; e < NUM_ECOSYSTEMS; e++) {
    const start = reg.ecoStart[e];
    const cnt = reg.ecoCount[e];
    let elevSum = 0;
    let capSum = 0;
    let demSum = 0;
    let sedSum = 0;
    for (let k = 0; k < cnt; k++) {
      const idx = start + k;
      elevSum += reg.elevationM[idx];
      capSum += reg.storageCapM3[idx];
      demSum += reg.baseDemandM3[idx];
      sedSum += reg.sedimentSensitivity[idx];
    }
    const ratio = demSum > 0 ? capSum / demSum : 999;
    const vuln = Math.min(1, Math.max(0, 1.0 - ratio / 600 + (sedSum / cnt) * 0.15));
    out.push({
      ecoName: ALL_ECOSYSTEMS[e],
      meanElevM: elevSum / cnt,
      totalCapM3: capSum,
      totalDemandM3: demSum,
      storageToDemandDays: ratio,
      vulnerabilityIndex: vuln,
    });
  }
  return out;
}

export function describeScenarioTag(
  disruption: number,
  meltRegime: number,
  demandRegime: number,
  capLevel: number,
  rule: number,
  policy: number
): string {
  const d = DISRUPTION_NAMES[disruption] ?? `D${disruption}`;
  const m = MELT_REGIME_NAMES[meltRegime] ?? `M${meltRegime}`;
  const dem = DEMAND_REGIME_NAMES[demandRegime] ?? `DEM${demandRegime}`;
  const r = RULE_NAMES[rule] ?? `R${rule}`;
  const p = POLICY_NAMES[policy] ?? `P${policy}`;
  return `${d}|${m}|${dem}|CAP_${capLevel}|${r}|${p}`;
}
