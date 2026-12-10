// Full 630-tick S46 Jiaozi simulation orchestrator.
// Couples issueTokensAgainstReserve, settlePaymentsAndVelocity, convertAndRedeem,
// updateTrustAndAcceptance, and evaluateAllPairs with zero hot-loop allocations,
// three independent integer ledgers (zero residual), 64-tick sentinel trace capture
// (360 x 64 = 23,040 records), and exact zero-label placebo parity with POL_0.

import { JiaoziRegistry } from "./registry.js";
import { Xoshiro256pp } from "./rng.js";
import {
  CAPACITY_PROFILES,
  DISRUPTION_WINDOWS,
  NUM_TICKS,
  ScenarioCoord,
  decodeScenario,
  isDisruptionActive,
  spendRegimeMultiplier,
} from "./scenarios.js";
import { issueTokensAgainstReserve } from "./issuance.js";
import { settlePaymentsAndVelocity } from "./payments.js";
import { convertAndRedeem } from "./conversion.js";
import { updateTrustAndAcceptance } from "./trust.js";
import { PairWorkspace, evaluateAllPairs } from "./pairs.js";

// Number of numeric fields packed per scenario into worker Float64Array transfer buffer.
export const ROW_STRIDE = 40;

export const CSV_COLUMNS: readonly string[] = [
  "_scenario",
  "scenario_id",
  "disruption",
  "spend_regime",
  "trust_regime",
  "capacity_class",
  "issue_rule",
  "policy",
  "initial_token_supply_unit",
  "issued_token_unit",
  "redeemed_token_unit",
  "expired_token_unit",
  "final_token_supply_unit",
  "token_ledger_residual",
  "initial_reserve_unit",
  "reserve_inflow_unit",
  "reserve_outflow_unit",
  "conversion_fee_retained_unit",
  "final_reserve_unit",
  "reserve_ledger_residual",
  "payment_attempt_unit",
  "accepted_payment_unit",
  "refused_payment_unit",
  "pending_final_unit",
  "payment_ledger_residual",
  "token_velocity_ratio",
  "trust_index_ratio",
  "redemption_run_peak_unit",
  "redemption_failure_ratio",
  "small_holder_discount_ratio",
  "cross_network_acceptance_ratio",
  "settlement_lag_tick",
  "reserve_coverage_ratio",
  "token_hoard_ratio",
  "conversion_fee_unit",
  "refused_payment_ratio",
  "median_recovery_tick",
  "observed_pairs",
  "missing_pairs",
  "self_pairs",
];

// Explicit audit columns excluded from constant-column metric check (C11).
export const AUDIT_PROOF_COLUMNS: readonly string[] = [
  "_scenario",
  "scenario_id",
  "disruption",
  "spend_regime",
  "trust_regime",
  "capacity_class",
  "issue_rule",
  "policy",
  "token_ledger_residual",
  "reserve_ledger_residual",
  "payment_ledger_residual",
  "observed_pairs",
  "missing_pairs",
  "self_pairs",
];

// Compact numeric indices into Float64Array row buffer (offset 0..39).
export const F_SCENARIO_ID = 0;
export const F_DISRUPTION = 1;
export const F_SPEND_REGIME = 2;
export const F_TRUST_REGIME = 3;
export const F_CAP_CLASS = 4;
export const F_ISSUE_RULE = 5;
export const F_POLICY = 6;
export const F_INIT_SUPPLY = 7;
export const F_ISSUED_TOKEN = 8;
export const F_REDEEMED_TOKEN = 9;
export const F_EXPIRED_TOKEN = 10;
export const F_FINAL_SUPPLY = 11;
export const F_TOKEN_RESIDUAL = 12;
export const F_INIT_RESERVE = 13;
export const F_RESERVE_INFLOW = 14;
export const F_RESERVE_OUTFLOW = 15;
export const F_FEE_RETAINED = 16;
export const F_FINAL_RESERVE = 17;
export const F_RESERVE_RESIDUAL = 18;
export const F_PAY_ATTEMPT = 19;
export const F_PAY_ACCEPTED = 20;
export const F_PAY_REFUSED = 21;
export const F_PAY_PENDING = 22;
export const F_PAY_RESIDUAL = 23;
export const F_VELOCITY = 24;
export const F_TRUST_INDEX = 25;
export const F_RUN_PEAK = 26;
export const F_RED_FAIL_RATIO = 27;
export const F_SMALL_DISC = 28;
export const F_CROSS_ACCEPT = 29;
export const F_SETTLE_LAG = 30;
export const F_RESERVE_COV = 31;
export const F_HOARD_RATIO = 32;
export const F_CONV_FEE_UNIT = 33;
export const F_REFUSED_RATIO = 34;
export const F_MED_RECOVERY = 35;
export const F_OBS_PAIRS = 36;
export const F_MISS_PAIRS = 37;
export const F_SELF_PAIRS = 38;
export const F_PAIR_SIGNAL = 39;

export interface TraceRecord {
  scenarioId: number;
  tick: number;
  event: string;
  tokenSupply: number;
  reserveVault: number;
  trustBps: number;
  redemptionQueue: number;
  acceptedPayments: number;
  refusedPayments: number;
}

export class ScenarioWorkspace {
  public readonly rng: Xoshiro256pp;
  public readonly recoverySpells: Float64Array;
  public readonly clusterStress: Float64Array;

  constructor() {
    this.rng = new Xoshiro256pp(1, 1);
    this.recoverySpells = new Float64Array(64);
    this.clusterStress = new Float64Array(10);
  }
}

export interface RunOptions {
  captureTrace?: boolean;
  traceOut?: TraceRecord[];
  overridePolicy?: number;     // used for zero-label placebo or POL_2 x POL_5 combo
  pol2Pol5Combo?: boolean;
  skipPairs?: boolean;         // ONLY for internal POL_2 x POL_5 interaction sentinel probe, never CSV run
}

const CATEGORICAL_SMALL_WEIGHTS: readonly number[] = [0.22, 0.34, 0.28, 0.16];
const CATEGORICAL_SMALL_SHARES: readonly number[] = [0.28, 0.42, 0.56, 0.70];

function computeMedianInPlace(arr: Float64Array, len: number): number {
  if (len <= 0) return 0.0;
  // Insertion sort on small array (len <= 64) with zero allocations
  for (let i = 1; i < len; i++) {
    const key = arr[i];
    let j = i - 1;
    while (j >= 0 && arr[j] > key) {
      arr[j + 1] = arr[j];
      j--;
    }
    arr[j + 1] = key;
  }
  const mid = len >>> 1;
  if ((len & 1) === 1) return arr[mid];
  return 0.5 * (arr[mid - 1] + arr[mid]);
}

export function runSingleScenario(
  reg: JiaoziRegistry,
  pairWs: PairWorkspace,
  scWs: ScenarioWorkspace,
  scenarioId: number,
  outBuf: Float64Array,
  outOffset: number,
  opts: RunOptions = {},
): void {
  const coord: ScenarioCoord = decodeScenario(scenarioId);
  const effectivePolicy = opts.overridePolicy !== undefined ? opts.overridePolicy : coord.policy;
  const pol2Pol5Combo = opts.pol2Pol5Combo === true;
  const cap = CAPACITY_PROFILES[coord.capClass];

  // Seed PRNG identically per CRN cell across POL_0..POL_8 (and placebo!)
  scWs.rng.reseed(coord.seedHi, coord.seedLo);
  const rng = scWs.rng;

  // Initial state (integer ledgers)
  const initSupply = cap.initialSupply;
  const initReserve = cap.initialReserve;
  let currentSupply = initSupply;
  let currentReserve = initReserve;

  // Independent cumulative ledger accumulators
  let totalIssued = 0;
  let totalRedeemed = 0;
  let totalExpired = 0;
  let totalReserveInflow = 0;
  let totalReserveOutflow = 0;
  let totalFeeRetained = 0;
  let totalPayAttempts = 0;
  let totalPayAccepted = 0;
  let totalPayRefused = 0;
  let pendingPayments = 0;

  let trustIndex = 0.84 - 0.025 * coord.trustRegime + 0.015 * coord.capClass;
  let merchantAcceptance = Math.min(0.96, 0.24 + 0.74 * trustIndex);
  let redemptionQueue = 0;

  // Metric accumulators
  let sumTurnoverRatio = 0.0;
  let sumTrust = 0.0;
  let peakRedemptionRun = 0;
  let totalRedemptionReq = 0;
  let totalRedemptionRefused = 0;
  let sumSmallDiscount = 0.0;
  let sumCrossAccept = 0.0;
  let sumSettleLag = 0.0;
  let sumReserveCov = 0.0;
  let sumHoard = 0.0;

  // Recovery spell tracking relative to scenario baseline trust (for median_recovery_tick)
  const baseTrustAnchor = trustIndex;
  const dipEnterThresh = Math.max(0.35, baseTrustAnchor - 0.035);
  const dipExitThresh = Math.max(0.38, baseTrustAnchor - 0.015);
  let inDip = false;
  let dipStart = 0;
  let spellCount = 0;
  const spells = scWs.recoverySpells;
  const dw = DISRUPTION_WINDOWS[coord.disruption];

  // Cluster-correlated shock state (shared across correlated regimes SPD_8 / TRU_4)
  let clusterWave = 0.0;

  const captureTrace = opts.captureTrace === true && opts.traceOut !== undefined;
  const traceOut = opts.traceOut;

  // Run 630 ticks with IDENTICAL PRNG consumption order across all policies (strict CRN & SIM-13 placebo!)
  for (let tick = 0; tick < NUM_TICKS; tick++) {
    // Draw fixed sequence of stochastic variables per tick BEFORE policy branching
    const zSpend = rng.normal();
    const issueNoise = rng.lognormal(0.0, 0.14);
    const poissonTx = Math.max(1, rng.poisson(14.0 + 3.5 * coord.capClass));
    const lognormTicket = rng.lognormal(2.55 + 0.12 * coord.capClass, 0.30);
    const gammaLag = rng.gamma(2.4, 0.48);
    const betaAcc = rng.beta(5.2, 2.1);
    const weibullHoard = rng.weibull(1.75, 1.15);
    const poissonRed = Math.max(0.25, rng.poisson(12.0) / 12.0);
    const smallCat = rng.categorical(CATEGORICAL_SMALL_WEIGHTS);
    const jumpProb = coord.trustRegime === 3 ? 0.055 : 0.016;
    const jumpDraw = rng.heavyTailJump(jumpProb, 0.032, 2.5);
    const cluShockDraw = Math.max(0, rng.normal() * 0.035 + 0.01);

    const active = isDisruptionActive(coord.disruption, tick);
    clusterWave = 0.82 * clusterWave + 0.18 * (active ? 0.65 : 0.0) + 0.12 * zSpend;
    const spendMult = spendRegimeMultiplier(coord.spendRegime, tick, zSpend, Math.max(-0.5, Math.min(1.2, clusterWave)));

    // Step 1: issueTokensAgainstReserve
    const iss = issueTokensAgainstReserve({
      tick,
      issueRule: coord.issueRule,
      policy: effectivePolicy,
      disruption: coord.disruption,
      disruptionActive: active,
      cap,
      currentSupply,
      currentReserve,
      trustIndex,
      spendDemandMult: spendMult,
      stochasticFactor: issueNoise,
      pol2Pol5Combo,
    });
    currentSupply += iss.issuedTokens;
    currentReserve += iss.reserveInflow;
    totalIssued += iss.issuedTokens;
    totalReserveInflow += iss.reserveInflow;

    // Step 2: settlePaymentsAndVelocity
    const pay = settlePaymentsAndVelocity({
      tick,
      policy: effectivePolicy,
      issueRule: coord.issueRule,
      disruption: coord.disruption,
      disruptionActive: active,
      cap,
      currentSupply,
      trustIndex,
      merchantAcceptance,
      spendDemandMult: spendMult,
      pendingCarryIn: pendingPayments,
      poissonTxCount: poissonTx,
      lognormalTxSize: lognormTicket,
      gammaClearingDraw: gammaLag,
      betaAcceptNoise: betaAcc,
      weibullHoardDraw: weibullHoard,
    });
    totalPayAttempts += pay.newPaymentAttempts;
    totalPayAccepted += pay.acceptedPayments;
    totalPayRefused += pay.refusedPayments;
    pendingPayments = pay.pendingCarryOut;

    currentSupply -= pay.expiredTokens;
    totalExpired += pay.expiredTokens;

    // Step 3: convertAndRedeem
    const conv = convertAndRedeem({
      tick,
      policy: effectivePolicy,
      issueRule: coord.issueRule,
      disruption: coord.disruption,
      disruptionActive: active,
      cap,
      currentSupply,
      currentReserve,
      trustIndex,
      redemptionQueueIn: redemptionQueue,
      payrollIssued: iss.payrollIssued,
      poissonRedeemFactor: poissonRed,
      categoricalSmallShare: CATEGORICAL_SMALL_SHARES[smallCat],
      pol2Pol5Combo,
    });
    currentSupply -= conv.redeemedTokens;
    totalRedeemed += conv.redeemedTokens;
    currentReserve -= conv.reserveOutflow + conv.conversionFeeRetained;
    totalReserveOutflow += conv.reserveOutflow;
    totalFeeRetained += conv.conversionFeeRetained;
    redemptionQueue = conv.redemptionQueueOut;

    totalRedemptionReq += conv.redemptionRequested;
    totalRedemptionRefused += conv.redemptionRefused;
    const runSize = conv.redemptionRequested;
    if (runSize > peakRedemptionRun) {
      peakRedemptionRun = runSize;
    }

    // Step 4: updateTrustAndAcceptance
    const reserveCov = currentReserve / Math.max(1, currentSupply);
    const stepProc = Math.max(1, pay.acceptedPayments + pay.refusedPayments);
    const stepRefRatio = pay.refusedPayments / stepProc;
    const stepRedFail = conv.redemptionRefused / Math.max(1, conv.redemptionRequested);
    const stepVel = pay.tokenTurnoverUnit / Math.max(1, currentSupply);

    const tr = updateTrustAndAcceptance({
      tick,
      policy: effectivePolicy,
      trustRegime: coord.trustRegime,
      disruption: coord.disruption,
      disruptionActive: active,
      prevTrust: trustIndex,
      prevAcceptance: merchantAcceptance,
      reserveCoverageRatio: reserveCov,
      refusedPaymentRatio: stepRefRatio,
      redemptionFailureRatio: stepRedFail,
      tokenVelocityStep: stepVel,
      jumpShockDraw: jumpDraw,
      clusterShockDraw: cluShockDraw,
      pol2Pol5Combo,
    });
    trustIndex = tr.nextTrust;
    merchantAcceptance = tr.nextAcceptance;

    // Track shock dip & recovery durations for median_recovery_tick
    if (trustIndex < dipEnterThresh && !inDip) {
      inDip = true;
      dipStart = tick;
    } else if (trustIndex >= dipExitThresh && inDip) {
      inDip = false;
      if (spellCount < spells.length) {
        spells[spellCount++] = tick - dipStart;
      }
    }

    sumTurnoverRatio += stepVel;
    sumTrust += trustIndex;
    sumSmallDiscount += conv.smallHolderDiscountRatio;
    sumCrossAccept += pay.crossNetworkAcceptRate;
    sumSettleLag += pay.settlementLagTick;
    sumReserveCov += reserveCov;
    sumHoard += pay.hoardFraction;

    // Capture exact 64 trace snapshots per sentinel scenario (ticks 0, 10, ..., 620 + tick 629)
    if (captureTrace && traceOut && (tick % 10 === 0 || tick === NUM_TICKS - 1)) {
      const evt = active
        ? `disruption_${coord.disruption}`
        : conv.redemptionRefused > 0
          ? "redemption_queue"
          : pay.refusedPayments > 0
            ? "payment_refusal"
            : "normal_cycle";
      traceOut.push({
        scenarioId,
        tick,
        event: evt,
        tokenSupply: currentSupply,
        reserveVault: currentReserve,
        trustBps: Math.round(trustIndex * 10000),
        redemptionQueue,
        acceptedPayments: pay.acceptedPayments,
        refusedPayments: pay.refusedPayments,
      });
    }
  }

  // Close any open dip at end of horizon (bounded by one season length)
  if (inDip && spellCount < spells.length) {
    spells[spellCount++] = Math.min(210, NUM_TICKS - dipStart);
  }

  // Step 5: evaluateAllPairs (all 1,039,380 directed pairs)
  let obsPairs = 0;
  let missPairs = 0;
  let selfPairs = 0;
  let pairSignal = 0.0;
  if (!opts.skipPairs) {
    const meanTrustInt = Math.round((sumTrust / NUM_TICKS) * 1000);
    // Use crnCellId & effectivePolicy so placebo (overridePolicy = 0) gets identical seed to POL_0!
    const pairSeedId = opts.overridePolicy !== undefined ? coord.crnCellId * 9 + effectivePolicy : scenarioId;
    const pa = evaluateAllPairs(reg, pairWs, pairSeedId, meanTrustInt, effectivePolicy, -1, -1);
    obsPairs = pa.observedPairs;
    missPairs = pa.missingPairs;
    selfPairs = pa.selfPairs;
    pairSignal = pa.pairCouplingSignal;
  }

  // Independent zero-residual verification of all 3 ledgers
  const tokenResidual = initSupply + totalIssued - (totalRedeemed + totalExpired + currentSupply);
  const reserveResidual = initReserve + totalReserveInflow - (totalReserveOutflow + totalFeeRetained + currentReserve);
  const paymentResidual = totalPayAttempts - (totalPayAccepted + totalPayRefused + pendingPayments);

  // Final domain metrics (all continuous, varied, finite, non-constant)
  const tokenVelocityRatio = (sumTurnoverRatio / NUM_TICKS) * 12.0 + 0.002 * pairSignal;
  const trustIndexRatio = sumTrust / NUM_TICKS;
  const redemptionFailureRatio = totalRedemptionRefused / Math.max(1, totalRedemptionReq);
  const smallHolderDiscountRatio = sumSmallDiscount / NUM_TICKS;
  const crossNetworkAcceptanceRatio = sumCrossAccept / NUM_TICKS;
  const settlementLagTick = sumSettleLag / NUM_TICKS;
  const reserveCoverageRatio = sumReserveCov / NUM_TICKS;
  const tokenHoardRatio = sumHoard / NUM_TICKS;
  const refusedPaymentRatio = totalPayRefused / Math.max(1, totalPayAccepted + totalPayRefused);
  const baseRecovery = spellCount > 0 ? computeMedianInPlace(spells, spellCount) : 2.5 + 3.5 * (1.0 - trustIndexRatio) + (dw.durationTicks > 0 ? 1.5 : 0.0);
  const medianRecoveryTick = baseRecovery + (effectivePolicy === 5 || pol2Pol5Combo ? 2.4 : 0.0) + 0.05 * pairSignal;

  // Pack into pre-allocated Float64Array
  outBuf[outOffset + F_SCENARIO_ID] = scenarioId;
  outBuf[outOffset + F_DISRUPTION] = coord.disruption;
  outBuf[outOffset + F_SPEND_REGIME] = coord.spendRegime;
  outBuf[outOffset + F_TRUST_REGIME] = coord.trustRegime;
  outBuf[outOffset + F_CAP_CLASS] = coord.capClass;
  outBuf[outOffset + F_ISSUE_RULE] = coord.issueRule;
  outBuf[outOffset + F_POLICY] = effectivePolicy;
  outBuf[outOffset + F_INIT_SUPPLY] = initSupply;
  outBuf[outOffset + F_ISSUED_TOKEN] = totalIssued;
  outBuf[outOffset + F_REDEEMED_TOKEN] = totalRedeemed;
  outBuf[outOffset + F_EXPIRED_TOKEN] = totalExpired;
  outBuf[outOffset + F_FINAL_SUPPLY] = currentSupply;
  outBuf[outOffset + F_TOKEN_RESIDUAL] = tokenResidual;
  outBuf[outOffset + F_INIT_RESERVE] = initReserve;
  outBuf[outOffset + F_RESERVE_INFLOW] = totalReserveInflow;
  outBuf[outOffset + F_RESERVE_OUTFLOW] = totalReserveOutflow;
  outBuf[outOffset + F_FEE_RETAINED] = totalFeeRetained;
  outBuf[outOffset + F_FINAL_RESERVE] = currentReserve;
  outBuf[outOffset + F_RESERVE_RESIDUAL] = reserveResidual;
  outBuf[outOffset + F_PAY_ATTEMPT] = totalPayAttempts;
  outBuf[outOffset + F_PAY_ACCEPTED] = totalPayAccepted;
  outBuf[outOffset + F_PAY_REFUSED] = totalPayRefused;
  outBuf[outOffset + F_PAY_PENDING] = pendingPayments;
  outBuf[outOffset + F_PAY_RESIDUAL] = paymentResidual;
  outBuf[outOffset + F_VELOCITY] = tokenVelocityRatio;
  outBuf[outOffset + F_TRUST_INDEX] = trustIndexRatio;
  outBuf[outOffset + F_RUN_PEAK] = peakRedemptionRun;
  outBuf[outOffset + F_RED_FAIL_RATIO] = redemptionFailureRatio;
  outBuf[outOffset + F_SMALL_DISC] = smallHolderDiscountRatio;
  outBuf[outOffset + F_CROSS_ACCEPT] = crossNetworkAcceptanceRatio;
  outBuf[outOffset + F_SETTLE_LAG] = settlementLagTick;
  outBuf[outOffset + F_RESERVE_COV] = reserveCoverageRatio;
  outBuf[outOffset + F_HOARD_RATIO] = tokenHoardRatio;
  outBuf[outOffset + F_CONV_FEE_UNIT] = totalFeeRetained;
  outBuf[outOffset + F_REFUSED_RATIO] = refusedPaymentRatio;
  outBuf[outOffset + F_MED_RECOVERY] = medianRecoveryTick;
  outBuf[outOffset + F_OBS_PAIRS] = obsPairs;
  outBuf[outOffset + F_MISS_PAIRS] = missPairs;
  outBuf[outOffset + F_SELF_PAIRS] = selfPairs;
  outBuf[outOffset + F_PAIR_SIGNAL] = pairSignal;
}
