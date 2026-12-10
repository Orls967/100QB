// Core mechanism #1 (SIM-14): issueTokensAgainstReserve
// Token issuance against reserve vaults with 6 genuinely distinct issuance rules (RULE_0..RULE_5),
// policy levers POL_2 (extra full reserve), POL_5 (trust-linked issuance cap),
// POL_6 (partial payroll disbursement in tokens), POL_8 (POL_2 + POL_3 shared budget),
// and disruption modifiers D2_ReserveFreeze and D7_PayrollInjection.

import { CapacityProfile, DISRUPTION_WINDOWS } from "./scenarios.js";

export interface IssuanceInput {
  tick: number;
  issueRule: number;
  policy: number;
  disruption: number;
  disruptionActive: boolean;
  cap: CapacityProfile;
  currentSupply: number;
  currentReserve: number;
  trustIndex: number;
  spendDemandMult: number;
  stochasticFactor: number; // positive lognormal draw from scenario PRNG
  pol2Pol5Combo: boolean;   // true only for dedicated POL_2 x POL_5 interaction probe
}

export interface IssuanceStepResult {
  issuedTokens: number;       // integer token-unit newly minted this tick
  reserveInflow: number;      // integer reserve-unit deposited to back newly minted tokens
  idleReserveUnit: number;    // reserve-unit held idle above operational float
  payrollIssued: number;      // portion of issuedTokens originating from payroll disbursement
  issuanceConstrained: boolean;
}

// Compute rule-specific raw target issuance (6 structurally distinct formulas).
export function computeRuleTargetIssuance(
  issueRule: number,
  maxIssue: number,
  currentSupply: number,
  availableReserve: number,
  trustIndex: number,
  spendDemandMult: number,
  tick: number,
): number {
  const safeSupply = Math.max(1, currentSupply);
  const reserveRatio = Math.min(1.5, availableReserve / safeSupply);
  switch (issueRule) {
    case 0: {
      // RULE_0_FullReserve: mint strictly bounded by reserve coverage around 1:1
      const coverScale = Math.min(1.05, Math.max(0.35, reserveRatio));
      return Math.min(maxIssue, 0.34 * maxIssue * spendDemandMult * coverScale);
    }
    case 1: {
      // RULE_1_FractionalReserve: permit moderate leverage up to 1.20x reserve backing
      const levScale = Math.min(1.22, Math.max(0.45, reserveRatio * 1.15));
      return Math.min(maxIssue * 1.15, 0.38 * maxIssue * spendDemandMult * levScale);
    }
    case 2: {
      // RULE_2_DemurrageDecay: counter-cyclical replenishment replacing decayed token stock
      const decayTarget = currentSupply * 0.0038;
      return Math.min(maxIssue, (0.28 * maxIssue + decayTarget) * spendDemandMult);
    }
    case 3: {
      // RULE_3_WorkBackedIssue: periodic work-credit tranches aligned with 15-tick pay cycles
      const workCycle = tick % 15 < 5 ? 1.32 : 0.78;
      return Math.min(maxIssue * 1.08, 0.34 * maxIssue * workCycle * spendDemandMult);
    }
    case 4: {
      // RULE_4_TieredConversion: adaptive issuance throttled quadratically when reserve ratio < 0.96
      const throttle = reserveRatio < 0.96 ? Math.max(0.30, reserveRatio * reserveRatio) : 1.0;
      return Math.min(maxIssue, 0.35 * maxIssue * spendDemandMult * throttle);
    }
    case 5:
    default: {
      // RULE_5_TrustLinkedCap: issuance scales with trust^1.8 above floor 0.30
      const trustGate = Math.max(0.30, Math.pow(Math.min(1.0, trustIndex), 1.8));
      return Math.min(maxIssue, 0.39 * maxIssue * spendDemandMult * trustGate);
    }
  }
}

export function issueTokensAgainstReserve(inp: IssuanceInput): IssuanceStepResult {
  const dw = DISRUPTION_WINDOWS[inp.disruption];
  const freezeFrac = inp.disruptionActive ? dw.reserveFreezeFrac : 0.0;
  const availableReserve = Math.max(0, Math.floor(inp.currentReserve * (1.0 - freezeFrac)));
  const covRatio = availableReserve / Math.max(1, inp.currentSupply);

  const usePol2 = inp.policy === 2 || inp.policy === 8 || inp.pol2Pol5Combo;
  const usePol5 = inp.policy === 5 || inp.pol2Pol5Combo;
  const usePol6 = inp.policy === 6;

  // Base target from the active issuance rule (RULE_0..RULE_5)
  let rawTarget = computeRuleTargetIssuance(
    inp.issueRule,
    inp.cap.maxIssuePerTick,
    inp.currentSupply,
    availableReserve,
    inp.trustIndex,
    inp.spendDemandMult,
    inp.tick,
  );

  // Stochastic arrival noise around demand
  rawTarget *= Math.max(0.55, Math.min(1.55, inp.stochasticFactor));

  let constrained = false;

  // POL_2 / POL_8: strict extra full-reserve rule throttles new token issuance to hold a 112% reserve buffer
  if (usePol2) {
    const budgetFactor = inp.policy === 8 ? 0.90 : 1.0; // shared budget with POL_3 in POL_8
    const bufferGate = covRatio < 1.18 ? Math.max(0.45, covRatio / 1.18) : 0.88;
    const pol2Cap = rawTarget * (0.76 * budgetFactor * bufferGate);
    if (pol2Cap < rawTarget) {
      rawTarget = pol2Cap;
      constrained = true;
    }
  }

  // POL_5: trust-linked issuance cap tightens issuance whenever trustIndex drops below 0.90
  if (usePol5) {
    const trustScale = inp.trustIndex < 0.90
      ? Math.max(0.35, Math.pow(inp.trustIndex / 0.90, 1.9))
      : 0.92;
    // Notice: if POL_2 already constrained rawTarget (in POL_2 x POL_5 combo), applying the stricter cap
    // yields genuine sub-additive substitution rather than double-penalizing blindly.
    const pol5Cap = inp.pol2Pol5Combo
      ? Math.min(rawTarget, rawTarget * (0.65 + 0.35 * trustScale))
      : rawTarget * trustScale;
    if (pol5Cap < rawTarget) {
      rawTarget = pol5Cap;
      constrained = true;
    }
  }

  // POL_6 & D7_PayrollInjection: partial wage disbursement injects extra tokens into circulation
  let payrollExtra = 0.0;
  if (usePol6) {
    payrollExtra += inp.cap.maxIssuePerTick * 0.16 * (inp.tick % 10 < 4 ? 1.30 : 0.82);
  }
  if (inp.disruptionActive && dw.payrollBoostMult > 1.0) {
    payrollExtra += inp.cap.maxIssuePerTick * 0.22 * (dw.payrollBoostMult - 1.0);
  }

  const totalProposed = Math.max(0, Math.round(rawTarget + payrollExtra));
  const maxAllowed = Math.round(inp.cap.maxIssuePerTick * (usePol6 ? 1.32 : 1.12));
  const issuedTokens = Math.min(totalProposed, maxAllowed);
  if (issuedTokens < totalProposed) {
    constrained = true;
  }

  // Independent reserve inflow deposited to back new tokens (kept bounded near 1:1 par so coverage stays realistic).
  let backingMult = inp.issueRule === 1 ? 0.91 : 0.97;
  if (usePol2) {
    // Extra full-reserve top-up when coverage is below 1.25; tapers off once buffer is full
    backingMult = covRatio < 1.25 ? (inp.policy === 8 ? 1.05 : 1.09) : 1.00;
  } else if (usePol5) {
    backingMult = covRatio < 1.15 ? 1.02 : 0.98;
  } else if (usePol6) {
    backingMult = 0.92;
  }
  if (inp.disruptionActive && freezeFrac > 0) {
    backingMult *= 1.0 - 0.38 * freezeFrac;
  }

  const reserveInflow = Math.max(0, Math.round(issuedTokens * backingMult));
  const payrollIssued = Math.min(issuedTokens, Math.round(payrollExtra));

  // Idle reserve held above 90% operational float
  const operationalTarget = Math.round((inp.currentSupply + issuedTokens) * 0.90);
  const idleReserveUnit = Math.max(0, availableReserve + reserveInflow - operationalTarget);

  return {
    issuedTokens,
    reserveInflow,
    idleReserveUnit,
    payrollIssued,
    issuanceConstrained: constrained,
  };
}
