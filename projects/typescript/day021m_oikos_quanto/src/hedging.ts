import { quantoCallPrice } from "./analytic_quanto.js";
import { quantoCallGreeks } from "./greeks.js";
import { cvarLower, mean, quantileSorted, stdDev } from "./math_util.js";
import { Xoshiro256PP } from "./rng.js";
import { HedgingStats, QuantoParams } from "./types.js";

/**
 * Discrete dynamic delta-FX hedging of a short Quanto Call under Q_d.
 * When rhoImp != rhoReal (e.g. FLIP: rhoReal = +0.6, rhoImp = -0.6),
 * the hedger charges the misspecified initial premium C_Q(rhoImp) and hedges
 * with delta_S(rhoImp), incurring a systematic drift & premium P&L deficit.
 */
export function simulateQuantoHedgingRep(
  pReal: QuantoParams,
  rhoImp: number,
  nPaths: number,
  nSteps: number,
  rng: Xoshiro256PP
): HedgingStats {
  const dt = pReal.T / nSteps;
  const sqrtDt = Math.sqrt(dt);
  const driftS = (pReal.rf - pReal.q - pReal.rho * pReal.sigmaS * pReal.sigmaX - 0.5 * pReal.sigmaS * pReal.sigmaS) * dt;
  const driftX = (pReal.rd - pReal.rf - 0.5 * pReal.sigmaX * pReal.sigmaX) * dt;
  const volS = pReal.sigmaS * sqrtDt;
  const volX = pReal.sigmaX * sqrtDt;
  const rhoBar = Math.sqrt(Math.max(0.0, 1.0 - pReal.rho * pReal.rho));

  const growthDom = Math.exp(pReal.rd * dt);
  const growthFor = Math.exp(pReal.rf * dt);
  const divFactor = Math.exp(pReal.q * dt) - 1.0;
  const discT = Math.exp(-pReal.rd * pReal.T);

  const pImp0: QuantoParams = { ...pReal, rho: rhoImp };
  const v0Imp = quantoCallPrice(pImp0);
  const v0Real = quantoCallPrice(pReal);

  const pnls = new Float64Array(nPaths);
  let driftGapSum = 0.0;

  for (let path = 0; path < nPaths; path++) {
    let S = pReal.S0;
    let X = pReal.X0;

    // Initial delta in domestic currency per unit of S:
    // Position holds deltaShares = deltaDom / X units of foreign asset S, financed in foreign cash,
    // plus domestic cash bankDom = v0Imp.
    const g0 = quantoCallGreeks(pImp0);
    let shares = g0.deltaS / X;
    let bankFor = -shares * S; // foreign cash loan to buy shares
    let bankDom = v0Imp;

    for (let step = 0; step < nSteps; step++) {
      const z1 = rng.nextNormal();
      const z2 = rng.nextNormal();
      const wS = z1;
      const wX = pReal.rho * z1 + rhoBar * z2;

      S = S * Math.exp(driftS + volS * wS);
      X = X * Math.exp(driftX + volX * wX);

      // Accrue interest and dividend on foreign stock
      bankDom *= growthDom;
      bankFor = bankFor * growthFor + shares * S * divFactor;

      const tRem = pReal.T - (step + 1) * dt;
      if (step < nSteps - 1 && tRem > 1e-9) {
        const pStep: QuantoParams = { ...pReal, S0: S, X0: X, T: tRem, rho: rhoImp };
        const gStep = quantoCallGreeks(pStep);
        const targetShares = gStep.deltaS / X;
        const dShares = targetShares - shares;
        // Rebalance shares in foreign currency, convert net foreign cash excess/shortfall to domestic
        bankFor -= dShares * S;
        shares = targetShares;
        // Sweep foreign cash mark-to-market into domestic bank to neutralize FX exposure of bankFor
        bankDom += bankFor * X;
        bankFor = 0.0;
        // Re-borrow shares*S in foreign currency
        bankFor = -shares * S;
        bankDom += shares * S * X;
      }
    }

    // Settle at maturity T: long Quanto Call hedged by short replicating portfolio at v0Imp
    const portDom = bankDom + (bankFor + shares * S) * X;
    const payoff = pReal.Xfix * Math.max(S - pReal.Kf, 0.0);
    const pnl = discT * (payoff - portDom);
    pnls[path] = pnl;
    driftGapSum += v0Real - v0Imp;
  }

  const sorted = new Float64Array(pnls);
  sorted.sort();

  return {
    meanPnl: mean(pnls),
    stdPnl: stdDev(pnls),
    p5Pnl: quantileSorted(sorted, 0.05),
    p50Pnl: quantileSorted(sorted, 0.50),
    p95Pnl: quantileSorted(sorted, 0.95),
    cvar5Pnl: cvarLower(pnls, 0.05),
    driftGapMean: driftGapSum / nPaths,
  };
}
