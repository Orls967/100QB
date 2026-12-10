// Core mechanism #4 (SIM-14): updateTrustAndAcceptance
// Evolves community trust index based on reserve coverage, payment refusal rate,
// redemption failure pressure, demurrage perception drag (POL_1), and heavy-tail shocks (D1/D9/TRU_3).
// Merchant acceptance follows trust with asymmetric hysteresis (fast exit, slower re-entry),
// and tracks shock recovery ticks for median_recovery_tick.

import { DISRUPTION_WINDOWS, trustRegimeSignal } from "./scenarios.js";

export interface TrustInput {
  tick: number;
  policy: number;
  trustRegime: number;
  disruption: number;
  disruptionActive: boolean;
  prevTrust: number;
  prevAcceptance: number;
  reserveCoverageRatio: number;
  refusedPaymentRatio: number;
  redemptionFailureRatio: number;
  tokenVelocityStep: number;
  jumpShockDraw: number;
  clusterShockDraw: number;
  pol2Pol5Combo: boolean;
}

export interface TrustStepResult {
  nextTrust: number;
  nextAcceptance: number;
  inShockState: boolean;
}

export function updateTrustAndAcceptance(inp: TrustInput): TrustStepResult {
  const dw = DISRUPTION_WINDOWS[inp.disruption];
  const usePol1 = inp.policy === 1;
  const usePol2 = inp.policy === 2 || inp.policy === 8 || inp.pol2Pol5Combo;
  const usePol5 = inp.policy === 5 || inp.pol2Pol5Combo;

  // Reserve backing signal: coverage >= 1.0 supports trust; coverage < 0.90 erodes trust
  const reserveSignal = inp.reserveCoverageRatio >= 0.98
    ? 0.012 * Math.min(0.30, inp.reserveCoverageRatio - 0.95)
    : -0.042 * Math.min(0.60, 0.98 - inp.reserveCoverageRatio);

  // Refusal and redemption failure erode trust
  const refusalDrag = -0.045 * inp.refusedPaymentRatio - 0.042 * inp.redemptionFailureRatio;

  // Velocity trade-off: excessive hot-potato token velocity (> 0.042/tick) erodes store-of-value trust
  const excessVel = Math.max(0, inp.tokenVelocityStep - 0.042);
  let demurrageDrag = -0.10 * excessVel;
  if (usePol1) {
    // POL_1 demurrage decay directly erodes perceived store-of-value trust (amplified during D1/D9)
    demurrageDrag -= 0.0085;
    if (inp.disruptionActive && (inp.disruption === 1 || inp.disruption === 9)) {
      demurrageDrag -= 0.0135;
    }
  }

  // Trust regime baseline drift + heavy-tail jump shocks
  const regimeDelta = trustRegimeSignal(inp.trustRegime, inp.tick, inp.jumpShockDraw, inp.clusterShockDraw);

  // Active disruption trust shock
  const shockDrop = inp.disruptionActive ? -dw.trustDropMagnitude * 0.046 : 0.0;

  // Mean reversion toward equilibrium anchor (slower post-shock recovery under POL_5 trust-linked cap)
  const anchor = usePol2 ? 0.87 : 0.84;
  const reversionSpeed = usePol5 ? 0.032 : 0.068;
  const meanReversion = reversionSpeed * (anchor - inp.prevTrust);

  const rawTrust =
    inp.prevTrust +
    meanReversion +
    reserveSignal +
    refusalDrag +
    demurrageDrag +
    regimeDelta +
    shockDrop;

  const nextTrust = Math.min(0.99, Math.max(0.20, rawTrust));

  // Merchant acceptance follows trust with asymmetric hysteresis:
  // - Below exit threshold (0.68): merchants exit quickly (speed 0.22)
  // - Above re-entry threshold (0.76): merchants return slowly (speed 0.075)
  // - Inside hysteresis deadband [0.68, 0.76]: sticky adjustment (speed 0.035)
  let targetAcceptance = 0.24 + 0.74 * nextTrust;
  if (inp.disruptionActive && dw.merchantExitFrac > 0) {
    targetAcceptance = Math.max(0.22, targetAcceptance - dw.merchantExitFrac * 0.36);
  }
  let adjustSpeed: number;
  if (nextTrust < 0.68 && targetAcceptance < inp.prevAcceptance) {
    adjustSpeed = 0.22;
  } else if (nextTrust > 0.76 && targetAcceptance > inp.prevAcceptance) {
    adjustSpeed = 0.075;
  } else {
    adjustSpeed = 0.035;
  }

  const nextAcceptance = Math.min(
    0.99,
    Math.max(0.20, inp.prevAcceptance + adjustSpeed * (targetAcceptance - inp.prevAcceptance)),
  );

  const inShockState = nextTrust < 0.74 || inp.disruptionActive;

  return {
    nextTrust,
    nextAcceptance,
    inShockState,
  };
}
