// Core mechanism #2 (SIM-14): settlePaymentsAndVelocity
// Processes token payment attempts, merchant acceptance (including cross-network clearing),
// demurrage-driven spending acceleration and token expiry (POL_1 / RULE_2),
// inter-network clearing lag (POL_4 driven by genuine clearing congestion + Gamma batching,
// zero constant vacuous offset), QR/mobile access boost (POL_7),
// and exact independent payment ledger components:
//   payment_attempt_unit = accepted_payment_unit + refused_payment_unit + pending_final_unit

import { CapacityProfile, DISRUPTION_WINDOWS } from "./scenarios.js";

export interface PaymentInput {
  tick: number;
  policy: number;
  issueRule: number;
  disruption: number;
  disruptionActive: boolean;
  cap: CapacityProfile;
  currentSupply: number;
  trustIndex: number;
  merchantAcceptance: number; // from trust hysteresis state in [0.18, 0.99]
  spendDemandMult: number;
  pendingCarryIn: number;     // pending payments carried from previous tick
  poissonTxCount: number;     // stochastic Poisson transaction count
  lognormalTxSize: number;    // stochastic Lognormal mean ticket size
  gammaClearingDraw: number;  // stochastic Gamma clearing delay draw
  betaAcceptNoise: number;    // stochastic Beta acceptance noise in [0, 1]
  weibullHoardDraw: number;   // stochastic Weibull holding-time factor
}

export interface PaymentStepResult {
  newPaymentAttempts: number;       // new attempts arriving this tick (payment-unit)
  acceptedPayments: number;         // settled payments (payment-unit)
  refusedPayments: number;          // refused payments (payment-unit)
  pendingCarryOut: number;          // unsettled clearing backlog carried to next tick
  internalClearingTransfer: number; // cross-network clearing volume (internal, NOT issuance/redemption)
  expiredTokens: number;            // token-unit decayed/expired this tick (demurrage/expiry)
  tokenTurnoverUnit: number;        // realized token spend volume used to compute velocity
  crossNetworkAcceptRate: number;
  settlementLagTick: number;
  hoardFraction: number;
}

export function settlePaymentsAndVelocity(inp: PaymentInput): PaymentStepResult {
  const dw = DISRUPTION_WINDOWS[inp.disruption];
  const usePol1 = inp.policy === 1;
  const usePol4 = inp.policy === 4;
  const usePol6 = inp.policy === 6;
  const usePol7 = inp.policy === 7;

  // Demurrage (POL_1 or RULE_2) motivates holders to spend tokens faster and retires a small fraction of idle stock
  let velocityPush = 1.0;
  let expiryRate = 0.0007;
  if (usePol1) {
    velocityPush = 1.24;
    expiryRate = 0.0022;
  } else if (inp.issueRule === 2) {
    velocityPush = 1.09;
    expiryRate = 0.0016;
  }
  if (usePol6) {
    velocityPush *= 1.13;
  }

  // Hoarding decreases under POL_1 demurrage and varies with Weibull holding time
  const baseHoard = Math.min(
    0.70,
    Math.max(0.08, 0.25 + 0.16 * (inp.weibullHoardDraw / (1.0 + inp.weibullHoardDraw)) - (usePol1 ? 0.11 : 0.0)),
  );
  const activeFloat = Math.max(0, inp.currentSupply * (1.0 - baseHoard));

  // Payment attempts scale with active token float, stochastic Poisson x Lognormal activity, and spend regime
  const stochScale = Math.max(0.45, Math.min(1.85, (inp.poissonTxCount * inp.lognormalTxSize) / (15.0 * 14.0)));
  const rawDemand = activeFloat * 0.048 * stochScale * inp.spendDemandMult * velocityPush;
  const newPaymentAttempts = Math.max(
    1,
    Math.round(Math.min(activeFloat * 0.35 + inp.cap.clearingCapacity * 0.30, rawDemand)),
  );

  const totalQueue = inp.pendingCarryIn + newPaymentAttempts;

  // Compute effective cross-network acceptance rate
  let acceptProb = inp.merchantAcceptance * (0.85 + 0.24 * inp.betaAcceptNoise);
  let crossNetAccept = inp.cap.baseReachRatio * (0.64 + 0.44 * inp.merchantAcceptance);

  if (usePol4) {
    // POL_4: inter-network clearing lifts cross-network acceptance scaled by stochastic clearing reach
    crossNetAccept = Math.min(0.985, crossNetAccept + 0.085 + 0.065 * inp.betaAcceptNoise);
    acceptProb = Math.min(0.985, acceptProb + 0.045 * inp.betaAcceptNoise);
  }
  if (usePol7) {
    // POL_7: QR terminals & mobile wallets lift acceptance unevenly across access quantiles
    const accessLift = 0.095 * (0.45 + 0.65 * inp.betaAcceptNoise);
    crossNetAccept = Math.min(0.98, crossNetAccept + accessLift);
    acceptProb = Math.min(0.985, acceptProb + accessLift * 0.75);
  }
  if (inp.disruptionActive) {
    acceptProb = Math.max(0.18, acceptProb - dw.merchantExitFrac * 0.50 - dw.fakeRejectionAdd * 0.80);
    crossNetAccept = Math.max(0.16, crossNetAccept - dw.merchantExitFrac * 0.42 - dw.clearingCutFrac * 0.32);
  }

  // Effective clearing throughput this tick
  const clearingCut = inp.disruptionActive ? dw.clearingCutFrac : 0.0;
  let clearCap = Math.max(20, Math.round(inp.cap.clearingCapacity * (1.0 - clearingCut)));
  if (usePol4) {
    // Inter-network batch clearing nets across networks in wider windows, lowering instant throughput share
    clearCap = Math.round(clearCap * 0.86);
  } else if (usePol7) {
    clearCap = Math.round(clearCap * 1.08);
  }

  // Exact independent partition of totalQueue into processed (accepted + refused) and pendingCarryOut
  const instantShare = usePol4 ? Math.max(0.58, 0.78 - 0.06 * inp.gammaClearingDraw) : 0.90;
  const processedThisTick = Math.min(totalQueue, Math.max(Math.round(clearCap * 0.45), Math.round(totalQueue * instantShare)));
  const pendingCarryOut = totalQueue - processedThisTick;

  const effAccept = Math.max(0.14, Math.min(0.992, 0.60 * acceptProb + 0.40 * crossNetAccept));
  const acceptedPayments = Math.min(processedThisTick, Math.max(0, Math.round(processedThisTick * effAccept)));
  const refusedPayments = processedThisTick - acceptedPayments;

  // Internal cross-network clearing transfers (tracked explicitly, never double-counted as mint/redeem)
  const internalClearingTransfer = Math.round(acceptedPayments * crossNetAccept * (usePol4 ? 0.56 : 0.32));

  // Settlement lag in ticks driven strictly by queue congestion ratio + Gamma clearing batching (NO constant policy offset!)
  const backlogRatio = pendingCarryOut / Math.max(1, clearCap);
  const crossLoadFactor = internalClearingTransfer / Math.max(1, clearCap);
  let settlementLagTick = 0.75 + 0.58 * inp.gammaClearingDraw + 1.55 * backlogRatio + 0.55 * crossLoadFactor;
  if (usePol4) {
    // Extra lag scales with actual cross-network clearing load and stochastic Gamma clearing draw
    settlementLagTick += (0.28 + 0.48 * crossLoadFactor) * inp.gammaClearingDraw + 0.70 * backlogRatio;
  }
  if (usePol7) {
    settlementLagTick = Math.max(0.35, settlementLagTick * 0.88);
  }
  if (inp.disruptionActive && clearingCut > 0) {
    settlementLagTick += 2.1 * clearingCut * (0.7 + 0.3 * inp.gammaClearingDraw);
  }

  // Token expiry / demurrage decay computed independently from currentSupply
  const rawExpired = Math.floor(inp.currentSupply * expiryRate * (0.75 + 0.5 * baseHoard));
  const expiredTokens = Math.min(Math.max(0, inp.currentSupply), rawExpired);

  return {
    newPaymentAttempts,
    acceptedPayments,
    refusedPayments,
    pendingCarryOut,
    internalClearingTransfer,
    expiredTokens,
    tokenTurnoverUnit: acceptedPayments,
    crossNetworkAcceptRate: Math.max(0.05, Math.min(0.995, crossNetAccept)),
    settlementLagTick,
    hoardFraction: baseHoard,
  };
}
