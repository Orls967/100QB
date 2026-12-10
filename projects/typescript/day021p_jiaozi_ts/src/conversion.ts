// Core mechanism #3 (SIM-14): convertAndRedeem
// Handles token-to-national-currency conversion, tiered fee schedules (POL_3, POL_8, RULE_4),
// harvest and low-trust redemption runs (D3, D9, D1), small-holder discount incidence,
// and exact independent transitions for both token ledger and reserve ledger:
//   reserve_outflow_unit + conversion_fee_retained_unit <= currentReserve (with zero residual)

import { CapacityProfile, DISRUPTION_WINDOWS } from "./scenarios.js";

export interface ConversionInput {
  tick: number;
  policy: number;
  issueRule: number;
  disruption: number;
  disruptionActive: boolean;
  cap: CapacityProfile;
  currentSupply: number; // after issuance & expiry this tick
  currentReserve: number; // after reserveInflow this tick
  trustIndex: number;
  redemptionQueueIn: number;
  payrollIssued: number;
  poissonRedeemFactor: number;
  categoricalSmallShare: number; // fraction of redemption demand from small holders in [0.2, 0.75]
  pol2Pol5Combo: boolean;
}

export interface ConversionStepResult {
  redemptionRequested: number;
  redeemedTokens: number;          // integer token-unit actually retired
  redemptionRefused: number;       // redemption requests unmet due to reserve or desk cap
  redemptionQueueOut: number;      // peak-tracked backlog queue
  reserveOutflow: number;          // net national currency paid out to redeemers (reserve-unit)
  conversionFeeRetained: number;   // fee retained in ReserveVaults / ConversionDesks (reserve-unit)
  smallHolderDiscountRatio: number; // effective discount borne by small-ticket redeemers
}

export function convertAndRedeem(inp: ConversionInput): ConversionStepResult {
  const dw = DISRUPTION_WINDOWS[inp.disruption];
  const usePol2 = inp.policy === 2 || inp.policy === 8 || inp.pol2Pol5Combo;
  const usePol3 = inp.policy === 3 || inp.policy === 8;
  const usePol6 = inp.policy === 6;

  // Redemption propensity rises sharply when trust drops or during D3/D9 harvest cash crunches
  const trustStress = Math.max(0, 0.90 - inp.trustIndex);
  const surgeMult = inp.disruptionActive ? dw.redemptionSurgeMult : 1.0;

  let baseRedeemRate = 0.0085 + 0.036 * trustStress * trustStress * 2.4 + 0.011 * trustStress;
  baseRedeemRate *= surgeMult * Math.max(0.55, Math.min(1.65, inp.poissonRedeemFactor));

  // POL_6: recipients of partial token wages convert a larger fraction back to national currency
  const payrollRedeemAdd = usePol6 ? Math.round(inp.payrollIssued * 0.52) : 0;

  // Raw demand split into bulk tickets and small-holder tickets
  const rawDemand = Math.max(0, Math.round(inp.currentSupply * baseRedeemRate) + payrollRedeemAdd);
  const smallDemand = Math.round(rawDemand * inp.categoricalSmallShare);
  const bulkDemand = Math.max(0, rawDemand - smallDemand);

  // Fee schedule (in basis points):
  // Baseline flat fee ~200 bps (2%).
  // Under POL_3 / POL_8 (tiered fee): steep fee on bulk redemptions deters mass runs (-28% bulk demand),
  // while minimum ticket fixed-tier floor pushes effective small-holder discount UP.
  let smallFeeBps = 190;
  let bulkFeeBps = 205;

  if (inp.issueRule === 4) {
    smallFeeBps += 35;
    bulkFeeBps += 110;
  }
  if (usePol3) {
    const budgetAdj = inp.policy === 8 ? 0.90 : 1.0;
    smallFeeBps = Math.round((smallFeeBps + 125) * budgetAdj + 55); // fixed minimum fee hits small tickets harder
    bulkFeeBps = Math.round(bulkFeeBps + 420 * budgetAdj);         // punitive top tier deters bulk runs
  }
  if (inp.disruptionActive && dw.feeSpikeAddBps > 0) {
    smallFeeBps += dw.feeSpikeAddBps;
    bulkFeeBps += Math.round(dw.feeSpikeAddBps * 1.15);
  }

  // Behavioral deterrence: steep bulk tier fee discourages speculative mass redemption runs
  // and causes bulk orders to withdraw from backlog queues rather than snowballing during D3/D9.
  const bulkDeterrence = usePol3
    ? Math.max(0.42, 1.0 - (bulkFeeBps - 205) / 820.0)
    : Math.max(0.82, 1.0 - (bulkFeeBps - 205) / 2800.0);
  const effectiveBulkDemand = Math.round(bulkDemand * bulkDeterrence);
  const effectiveDemand = smallDemand + effectiveBulkDemand;

  // Combine incoming demand with carried queue (tiered bulk exit fees reduce speculative queue carryover)
  const queueCarryRate = usePol3 ? 0.44 : 0.65;
  const carriedQueue = Math.round(inp.redemptionQueueIn * queueCarryRate);
  const totalRequested = carriedQueue + effectiveDemand;

  // Available reserve subject to D2_ReserveFreeze
  const freezeFrac = inp.disruptionActive ? dw.reserveFreezeFrac : 0.0;
  const usableReserve = Math.max(0, Math.floor(inp.currentReserve * (1.0 - freezeFrac)));

  // Desk processing capacity (slightly expanded under POL_2 full-reserve confidence)
  const deskCap = Math.round(inp.cap.redemptionDeskCap * (usePol2 ? 1.12 : 1.0) * (usePol6 ? 0.90 : 1.0));

  // Maximum tokens redeemable without violating supply or usable reserve
  const maxRedeemable = Math.min(totalRequested, deskCap, inp.currentSupply, usableReserve);
  const redeemedTokens = Math.max(0, maxRedeemable);
  const redemptionRefused = Math.max(0, totalRequested - redeemedTokens);

  // Queue carried to next tick (capped so runaway queue stays finite and realistic)
  const redemptionQueueOut = Math.min(inp.cap.initialSupply, redemptionRefused);

  // Weighted fee rate across settled small and bulk tickets
  const effSmallWeight = effectiveDemand > 0 ? smallDemand / effectiveDemand : inp.categoricalSmallShare;
  const blendedFeeRate = (effSmallWeight * smallFeeBps + (1.0 - effSmallWeight) * bulkFeeBps) / 10000.0;

  // Exact integer partition of redeemedTokens (1:1 par gross value) into fee retained and net reserve outflow:
  //   reserveOutflow + conversionFeeRetained === redeemedTokens <= usableReserve <= currentReserve
  // Note: conversionFeeRetained stays in the fee account (separate bucket in reserve ledger).
  const conversionFeeRetained = Math.min(redeemedTokens, Math.max(0, Math.round(redeemedTokens * blendedFeeRate)));
  const reserveOutflow = redeemedTokens - conversionFeeRetained;

  // Effective small-holder discount ratio (fee + queue liquidity discount)
  const queueDiscount = Math.min(0.18, (redemptionRefused / Math.max(1, inp.cap.redemptionDeskCap)) * 0.025);
  const smallHolderDiscountRatio = Math.min(0.45, smallFeeBps / 10000.0 + queueDiscount);

  return {
    redemptionRequested: totalRequested,
    redeemedTokens,
    redemptionRefused,
    redemptionQueueOut,
    reserveOutflow,
    conversionFeeRetained,
    smallHolderDiscountRatio,
  };
}
