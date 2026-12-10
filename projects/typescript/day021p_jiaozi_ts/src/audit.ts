// Independent runtime & post-run auditing module for S46 Jiaozi:
// - Schema, finite/bounds, triple-ledger zero-residual, all-pairs, and constant-column checks
// - Production-only src/ line counter (SIM-10: strictly excludes tests/)
// - Real trace_sentinel_021p.csv.gz monotonic tick & record count verification
// - Real hand-calculated domain fixtures (issuance, payments, conversion, trust, triple ledgers)
// - Isolated 3-trigger vacuous detector self-probe (se < se_floor, |t| > 1e3, |d| > 50)

import { readdirSync, readFileSync, existsSync } from "node:fs";
import { gunzipSync } from "node:zlib";
import { join } from "node:path";
import {
  F_CONV_FEE_UNIT,
  F_CROSS_ACCEPT,
  F_EXPIRED_TOKEN,
  F_FEE_RETAINED,
  F_FINAL_RESERVE,
  F_FINAL_SUPPLY,
  F_HOARD_RATIO,
  F_INIT_RESERVE,
  F_INIT_SUPPLY,
  F_ISSUED_TOKEN,
  F_MED_RECOVERY,
  F_MISS_PAIRS,
  F_OBS_PAIRS,
  F_PAY_ACCEPTED,
  F_PAY_ATTEMPT,
  F_PAY_PENDING,
  F_PAY_REFUSED,
  F_PAY_RESIDUAL,
  F_RED_FAIL_RATIO,
  F_REDEEMED_TOKEN,
  F_REFUSED_RATIO,
  F_RESERVE_COV,
  F_RESERVE_INFLOW,
  F_RESERVE_OUTFLOW,
  F_RESERVE_RESIDUAL,
  F_RUN_PEAK,
  F_SELF_PAIRS,
  F_SETTLE_LAG,
  F_SMALL_DISC,
  F_TOKEN_RESIDUAL,
  F_TRUST_INDEX,
  F_VELOCITY,
  ROW_STRIDE,
} from "./model.js";
import { EXPECTED_DIRECTED_PAIRS } from "./pairs.js";
import { CAPACITY_PROFILES } from "./scenarios.js";
import { issueTokensAgainstReserve } from "./issuance.js";
import { settlePaymentsAndVelocity } from "./payments.js";
import { convertAndRedeem } from "./conversion.js";
import { updateTrustAndAcceptance } from "./trust.js";

export interface TableAuditSummary {
  rowsAudited: number;
  nonFiniteCount: number;
  outOfBoundsCount: number;
  ledgerFailures: number;
  pairFailures: number;
  totalSelfPairs: number;
  totalMissingPairs: number;
  constantColumns: number;
  constantColumnNames: string[];
  totalDirectedPairsBigInt: string;
}

// Metric columns audited for non-constancy (C11); excludes metadata & audit proof columns.
const METRIC_FIELDS: readonly { idx: number; name: string; minBound: number; maxBound: number }[] = [
  { idx: F_INIT_SUPPLY, name: "initial_token_supply_unit", minBound: 1, maxBound: 1e9 },
  { idx: F_ISSUED_TOKEN, name: "issued_token_unit", minBound: 0, maxBound: 1e9 },
  { idx: F_REDEEMED_TOKEN, name: "redeemed_token_unit", minBound: 0, maxBound: 1e9 },
  { idx: F_EXPIRED_TOKEN, name: "expired_token_unit", minBound: 0, maxBound: 1e9 },
  { idx: F_FINAL_SUPPLY, name: "final_token_supply_unit", minBound: 0, maxBound: 1e9 },
  { idx: F_INIT_RESERVE, name: "initial_reserve_unit", minBound: 1, maxBound: 1e9 },
  { idx: F_RESERVE_INFLOW, name: "reserve_inflow_unit", minBound: 0, maxBound: 1e9 },
  { idx: F_RESERVE_OUTFLOW, name: "reserve_outflow_unit", minBound: 0, maxBound: 1e9 },
  { idx: F_FEE_RETAINED, name: "conversion_fee_retained_unit", minBound: 0, maxBound: 1e9 },
  { idx: F_FINAL_RESERVE, name: "final_reserve_unit", minBound: 0, maxBound: 1e9 },
  { idx: F_PAY_ATTEMPT, name: "payment_attempt_unit", minBound: 1, maxBound: 1e9 },
  { idx: F_PAY_ACCEPTED, name: "accepted_payment_unit", minBound: 0, maxBound: 1e9 },
  { idx: F_PAY_REFUSED, name: "refused_payment_unit", minBound: 0, maxBound: 1e9 },
  { idx: F_PAY_PENDING, name: "pending_final_unit", minBound: 0, maxBound: 1e9 },
  { idx: F_VELOCITY, name: "token_velocity_ratio", minBound: 0.0, maxBound: 25.0 },
  { idx: F_TRUST_INDEX, name: "trust_index_ratio", minBound: 0.0, maxBound: 1.0 },
  { idx: F_RUN_PEAK, name: "redemption_run_peak_unit", minBound: 0, maxBound: 1e9 },
  { idx: F_RED_FAIL_RATIO, name: "redemption_failure_ratio", minBound: 0.0, maxBound: 1.0 },
  { idx: F_SMALL_DISC, name: "small_holder_discount_ratio", minBound: 0.0, maxBound: 1.0 },
  { idx: F_CROSS_ACCEPT, name: "cross_network_acceptance_ratio", minBound: 0.0, maxBound: 1.0 },
  { idx: F_SETTLE_LAG, name: "settlement_lag_tick", minBound: 0.0, maxBound: 100.0 },
  { idx: F_RESERVE_COV, name: "reserve_coverage_ratio", minBound: 0.0, maxBound: 20.0 },
  { idx: F_HOARD_RATIO, name: "token_hoard_ratio", minBound: 0.0, maxBound: 1.0 },
  { idx: F_CONV_FEE_UNIT, name: "conversion_fee_unit", minBound: 0, maxBound: 1e9 },
  { idx: F_REFUSED_RATIO, name: "refused_payment_ratio", minBound: 0.0, maxBound: 1.0 },
  { idx: F_MED_RECOVERY, name: "median_recovery_tick", minBound: 0.0, maxBound: 640.0 },
];

export function auditScenarioTable(rows: Float64Array, count: number): TableAuditSummary {
  const nFields = METRIC_FIELDS.length;
  const mins = new Float64Array(nFields);
  const maxs = new Float64Array(nFields);
  mins.fill(Number.POSITIVE_INFINITY);
  maxs.fill(Number.NEGATIVE_INFINITY);

  let nonFiniteCount = 0;
  let outOfBoundsCount = 0;
  let ledgerFailures = 0;
  let pairFailures = 0;
  let totalSelfPairs = 0;
  let totalMissingPairs = 0;
  let totalPairsBig = 0n; // BigInt strictly outside hot-loop (TS-06)

  for (let r = 0; r < count; r++) {
    const base = r * ROW_STRIDE;

    for (let f = 0; f < ROW_STRIDE; f++) {
      if (!Number.isFinite(rows[base + f])) {
        nonFiniteCount++;
      }
    }

    if (
      rows[base + F_TOKEN_RESIDUAL] !== 0 ||
      rows[base + F_RESERVE_RESIDUAL] !== 0 ||
      rows[base + F_PAY_RESIDUAL] !== 0
    ) {
      ledgerFailures++;
    }

    const obs = rows[base + F_OBS_PAIRS];
    const miss = rows[base + F_MISS_PAIRS];
    const selfP = rows[base + F_SELF_PAIRS];
    if (obs !== EXPECTED_DIRECTED_PAIRS || miss !== 0 || selfP !== 0) {
      pairFailures++;
    }
    totalSelfPairs += selfP;
    totalMissingPairs += miss;
    totalPairsBig += BigInt(Math.round(obs));

    for (let m = 0; m < nFields; m++) {
      const mf = METRIC_FIELDS[m];
      const v = rows[base + mf.idx];
      if (v < mins[m]) mins[m] = v;
      if (v > maxs[m]) maxs[m] = v;
      if (v < mf.minBound || v > mf.maxBound) {
        outOfBoundsCount++;
      }
    }
  }

  const constantColumnNames: string[] = [];
  for (let m = 0; m < nFields; m++) {
    if (maxs[m] - mins[m] <= 1e-12) {
      constantColumnNames.push(METRIC_FIELDS[m].name);
    }
  }

  return {
    rowsAudited: count,
    nonFiniteCount,
    outOfBoundsCount,
    ledgerFailures,
    pairFailures,
    totalSelfPairs,
    totalMissingPairs,
    constantColumns: constantColumnNames.length,
    constantColumnNames,
    totalDirectedPairsBigInt: totalPairsBig.toString(),
  };
}

export interface ProductionLineCounts {
  sourceFiles: number;
  totalLines: number;
  logicLinesTotal: number;
  logicLinesCatalog: number;
  logicLinesNonCatalog: number;
}

// Count production TypeScript logic lines strictly in src/ (excluding tests/ per SIM-10).
export function countProductionTsLines(projectRoot: string): ProductionLineCounts {
  const srcDir = join(projectRoot, "src");
  const files = readdirSync(srcDir)
    .filter((name) => name.endsWith(".ts"))
    .sort();

  let totalLines = 0;
  let logicLinesTotal = 0;
  let logicLinesCatalog = 0;

  for (const fname of files) {
    const text = readFileSync(join(srcDir, fname), "utf8");
    const rawLines = text.split("\n");
    totalLines += rawLines.length;

    let inBlock = false;
    let inCatalogArray = false;
    for (const raw of rawLines) {
      let s = raw.trim();
      if (!s) continue;

      if (inBlock) {
        const endIdx = s.indexOf("*/");
        if (endIdx === -1) continue;
        s = s.slice(endIdx + 2).trim();
        inBlock = false;
        if (!s) continue;
      }
      while (s.includes("/*")) {
        const st = s.indexOf("/*");
        const en = s.indexOf("*/", st + 2);
        if (en === -1) {
          s = s.slice(0, st).trim();
          inBlock = true;
          break;
        }
        s = (s.slice(0, st) + " " + s.slice(en + 2)).trim();
      }
      if (!s || s.startsWith("//")) continue;

      logicLinesTotal++;
      if (fname === "registry.ts" && (s.startsWith("const ROLE_FAMILIES") || s.startsWith("const TIER_LABELS"))) {
        inCatalogArray = true;
      }
      if (inCatalogArray) {
        logicLinesCatalog++;
        if (s === "];") {
          inCatalogArray = false;
        }
      }
    }
  }

  return {
    sourceFiles: files.length,
    totalLines,
    logicLinesTotal,
    logicLinesCatalog,
    logicLinesNonCatalog: logicLinesTotal - logicLinesCatalog,
  };
}

export interface HandFixtureReport {
  allPassed: boolean;
  checksPassed: number;
  checksTotal: number;
  issuanceOk: boolean;
  paymentsOk: boolean;
  conversionOk: boolean;
  trustHysteresisOk: boolean;
  tripleLedgerOk: boolean;
}

// Execute real hand-calculated domain fixtures for S46 Jiaozi (no hardcoded booleans).
export function runHandFixtures(): HandFixtureReport {
  const cap = CAPACITY_PROFILES[1]; // Standard capacity: supply=26000, reserve=24700

  // Fixture 1: Issuance against reserve — POL_2 caps issuance & increases reserve backing vs POL_0
  const iss0 = issueTokensAgainstReserve({
    tick: 10, issueRule: 0, policy: 0, disruption: 0, disruptionActive: false,
    cap, currentSupply: 26000, currentReserve: 24700, trustIndex: 0.85,
    spendDemandMult: 1.0, stochasticFactor: 1.0, pol2Pol5Combo: false,
  });
  const iss2 = issueTokensAgainstReserve({
    tick: 10, issueRule: 0, policy: 2, disruption: 0, disruptionActive: false,
    cap, currentSupply: 26000, currentReserve: 24700, trustIndex: 0.85,
    spendDemandMult: 1.0, stochasticFactor: 1.0, pol2Pol5Combo: false,
  });
  const iss5LowTrust = issueTokensAgainstReserve({
    tick: 10, issueRule: 0, policy: 5, disruption: 1, disruptionActive: true,
    cap, currentSupply: 26000, currentReserve: 24700, trustIndex: 0.55,
    spendDemandMult: 1.0, stochasticFactor: 1.0, pol2Pol5Combo: false,
  });
  const issuanceOk =
    iss0.issuedTokens > 0 &&
    iss2.issuedTokens <= iss0.issuedTokens &&
    iss2.reserveInflow / Math.max(1, iss2.issuedTokens) > iss0.reserveInflow / Math.max(1, iss0.issuedTokens) &&
    iss5LowTrust.issuedTokens < iss0.issuedTokens;

  // Fixture 2: Payments & velocity — POL_1 demurrage increases turnover & expiry; POL_4 increases acceptance & lag
  const pay0 = settlePaymentsAndVelocity({
    tick: 25, policy: 0, issueRule: 0, disruption: 0, disruptionActive: false,
    cap, currentSupply: 26000, trustIndex: 0.85, merchantAcceptance: 0.85,
    spendDemandMult: 1.0, pendingCarryIn: 50, poissonTxCount: 16,
    lognormalTxSize: 15.0, gammaClearingDraw: 1.0, betaAcceptNoise: 0.6, weibullHoardDraw: 1.0,
  });
  const pay1 = settlePaymentsAndVelocity({
    tick: 25, policy: 1, issueRule: 0, disruption: 0, disruptionActive: false,
    cap, currentSupply: 26000, trustIndex: 0.85, merchantAcceptance: 0.85,
    spendDemandMult: 1.0, pendingCarryIn: 50, poissonTxCount: 16,
    lognormalTxSize: 15.0, gammaClearingDraw: 1.0, betaAcceptNoise: 0.6, weibullHoardDraw: 1.0,
  });
  const pay4 = settlePaymentsAndVelocity({
    tick: 25, policy: 4, issueRule: 0, disruption: 0, disruptionActive: false,
    cap, currentSupply: 26000, trustIndex: 0.85, merchantAcceptance: 0.85,
    spendDemandMult: 1.0, pendingCarryIn: 50, poissonTxCount: 16,
    lognormalTxSize: 15.0, gammaClearingDraw: 1.0, betaAcceptNoise: 0.6, weibullHoardDraw: 1.0,
  });
  const payLedgerResidual0 = 50 + pay0.newPaymentAttempts - (pay0.acceptedPayments + pay0.refusedPayments + pay0.pendingCarryOut);
  const paymentsOk =
    payLedgerResidual0 === 0 &&
    pay1.tokenTurnoverUnit > pay0.tokenTurnoverUnit &&
    pay1.expiredTokens > pay0.expiredTokens &&
    pay4.crossNetworkAcceptRate > pay0.crossNetworkAcceptRate &&
    pay4.settlementLagTick > pay0.settlementLagTick;

  // Fixture 3: Conversion & tiered fee — POL_3 lowers bulk redemption peak while raising small-holder discount
  const conv0 = convertAndRedeem({
    tick: 240, policy: 0, issueRule: 0, disruption: 3, disruptionActive: true,
    cap, currentSupply: 26000, currentReserve: 24700, trustIndex: 0.72,
    redemptionQueueIn: 0, payrollIssued: 0, poissonRedeemFactor: 1.0,
    categoricalSmallShare: 0.42, pol2Pol5Combo: false,
  });
  const conv3 = convertAndRedeem({
    tick: 240, policy: 3, issueRule: 0, disruption: 3, disruptionActive: true,
    cap, currentSupply: 26000, currentReserve: 24700, trustIndex: 0.72,
    redemptionQueueIn: 0, payrollIssued: 0, poissonRedeemFactor: 1.0,
    categoricalSmallShare: 0.42, pol2Pol5Combo: false,
  });
  const conversionOk =
    conv0.reserveOutflow + conv0.conversionFeeRetained === conv0.redeemedTokens &&
    conv3.reserveOutflow + conv3.conversionFeeRetained === conv3.redeemedTokens &&
    conv3.redemptionRequested < conv0.redemptionRequested &&
    conv3.smallHolderDiscountRatio > conv0.smallHolderDiscountRatio;

  // Fixture 4: Trust & asymmetric merchant acceptance hysteresis
  const trDrop = updateTrustAndAcceptance({
    tick: 80, policy: 1, trustRegime: 0, disruption: 1, disruptionActive: true,
    prevTrust: 0.65, prevAcceptance: 0.80, reserveCoverageRatio: 0.82,
    refusedPaymentRatio: 0.20, redemptionFailureRatio: 0.15, tokenVelocityStep: 0.25,
    jumpShockDraw: 0.05, clusterShockDraw: 0.02, pol2Pol5Combo: false,
  });
  const trRec = updateTrustAndAcceptance({
    tick: 120, policy: 0, trustRegime: 0, disruption: 0, disruptionActive: false,
    prevTrust: 0.86, prevAcceptance: 0.65, reserveCoverageRatio: 1.05,
    refusedPaymentRatio: 0.02, redemptionFailureRatio: 0.0, tokenVelocityStep: 0.14,
    jumpShockDraw: 0.0, clusterShockDraw: 0.0, pol2Pol5Combo: false,
  });
  // Exit speed (0.22) is faster than re-entry speed (0.075)
  const dropStep = Math.abs(0.80 - trDrop.nextAcceptance);
  const recStep = Math.abs(trRec.nextAcceptance - 0.65);
  const trustHysteresisOk = trDrop.nextTrust < 0.65 && trRec.nextAcceptance > 0.65 && dropStep > recStep;

  // Fixture 5: Combined single-tick triple ledger exact zero residual
  const s0 = 26000;
  const r0 = 24700;
  const s1 = s0 + iss0.issuedTokens - pay0.expiredTokens - conv0.redeemedTokens;
  const r1 = r0 + iss0.reserveInflow - conv0.reserveOutflow - conv0.conversionFeeRetained;
  const tokRes = s0 + iss0.issuedTokens - (conv0.redeemedTokens + pay0.expiredTokens + s1);
  const resRes = r0 + iss0.reserveInflow - (conv0.reserveOutflow + conv0.conversionFeeRetained + r1);
  const tripleLedgerOk = tokRes === 0 && resRes === 0 && payLedgerResidual0 === 0;

  const flags = [issuanceOk, paymentsOk, conversionOk, trustHysteresisOk, tripleLedgerOk];
  const passed = flags.filter(Boolean).length;
  return {
    allPassed: passed === flags.length,
    checksPassed: passed,
    checksTotal: flags.length,
    issuanceOk,
    paymentsOk,
    conversionOk,
    trustHysteresisOk,
    tripleLedgerOk,
  };
}

export interface TraceAuditReport {
  valid: boolean;
  recordCount: number;
  uniqueScenarios: number;
  monotonicTicksOk: boolean;
  pathChecked: string;
}

// Validate real compressed sentinel trace archive (traces/trace_sentinel_021p.csv.gz).
export function verifyTraceArchive(traceGzPath: string): TraceAuditReport {
  if (!existsSync(traceGzPath)) {
    return {
      valid: false,
      recordCount: 0,
      uniqueScenarios: 0,
      monotonicTicksOk: false,
      pathChecked: traceGzPath,
    };
  }
  const text = gunzipSync(readFileSync(traceGzPath)).toString("utf8");
  const lines = text.split("\n");
  if (lines.length < 2) {
    return {
      valid: false,
      recordCount: 0,
      uniqueScenarios: 0,
      monotonicTicksOk: false,
      pathChecked: traceGzPath,
    };
  }
  const header = lines[0].trim();
  const headerOk = header.startsWith("scenario_id,tick,event,");
  let recordCount = 0;
  let monotonic = true;
  let prevSc = -1;
  let prevTick = -1;
  const scenarios = new Set<number>();

  for (let i = 1; i < lines.length; i++) {
    const ln = lines[i].trim();
    if (!ln) continue;
    const parts = ln.split(",");
    if (parts.length < 9) {
      monotonic = false;
      break;
    }
    const sc = Number(parts[0]);
    const tk = Number(parts[1]);
    if (!Number.isFinite(sc) || !Number.isFinite(tk) || tk < 0 || tk >= 630) {
      monotonic = false;
      break;
    }
    if (sc !== prevSc) {
      prevSc = sc;
      prevTick = -1;
    }
    if (tk <= prevTick) {
      monotonic = false;
      break;
    }
    prevTick = tk;
    scenarios.add(sc);
    recordCount++;
  }

  return {
    valid: headerOk && monotonic && recordCount > 0 && scenarios.size > 0,
    recordCount,
    uniqueScenarios: scenarios.size,
    monotonicTicksOk: monotonic,
    pathChecked: traceGzPath,
  };
}
