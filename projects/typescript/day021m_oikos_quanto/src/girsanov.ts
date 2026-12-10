import { Xoshiro256PP } from "./rng.js";
import { QuantoParams } from "./types.js";

export interface GirsanovRep {
  lambdaMean: number;
  quantoCall: number;
}

/**
 * Independent Girsanov measure-change Monte Carlo under foreign risk-neutral measure Q_f.
 * Under Q_f:
 *   dS/S = (r_f - q) dt + sigma_S dW_S^{Q_f}   (NO quanto drift adjustment!)
 *   dX/X = (r_d - r_f + sigma_X^2) dt + sigma_X dW_X^{Q_f}
 * Wait: under Q_f (numeraire = foreign money market B_f * X_t in domestic currency),
 * the Radon-Nikodym derivative dQ_d/dQ_f = (X_T / X_0) * exp(-(r_d - r_f) T).
 * Equivalently, 1/X_t is a Q_d-martingale? No: B_d / (X_t B_f) is a Q_f-martingale!
 * Under Q_d: d(1/X)/ (1/X) = (r_f - r_d + sigma_X^2) dt - sigma_X dW_X^{Q_d},
 * so under Q_f (where B_f * X_t is numeraire, i.e., dQ_f/dQ_d = (X_T/X_0) e^{-(r_d-r_f)T}?):
 * Wait! Let's check carefully:
 * Under Q_d, X_t e^{-(r_d - r_f)t} IS a Q_d-martingale!
 * Therefore dQ_f / dQ_d = (X_T / X_0) * exp(-(r_d - r_f) T) = M_T!
 * And therefore dQ_d / dQ_f = (X_0 / X_T) * exp(+(r_d - r_f) T)!!
 * Let's verify: under Q_f, the Girsanov shift for dW_X^{Q_f} = dW_X^{Q_d} - sigma_X dt,
 * so dW_S^{Q_f} = dW_S^{Q_d} - rho * sigma_X dt.
 * Thus under Q_f:
 *   dS/S = (r_f - q - rho*sigma_S*sigma_X + rho*sigma_S*sigma_X) dt + sigma_S dW_S^{Q_f} = (r_f - q) dt + sigma_S dW_S^{Q_f}!
 *   dX/X = (r_d - r_f + sigma_X^2) dt + sigma_X dW_X^{Q_f}!
 * And then d(1/X)/(1/X) = (r_f - r_d) dt - sigma_X dW_X^{Q_f}, so (X_0 / X_T) * exp((r_d - r_f)T) has E^{Q_f} = 1!
 */
export function simulateGirsanovQfRep(
  p: QuantoParams,
  mcPairs: number,
  rng: Xoshiro256PP
): GirsanovRep {
  const sqrtT = Math.sqrt(p.T);
  const discRd = Math.exp(-p.rd * p.T);
  const driftS_Qf = (p.rf - p.q - 0.5 * p.sigmaS * p.sigmaS) * p.T;
  const driftX_Qf = (p.rd - p.rf + 0.5 * p.sigmaX * p.sigmaX) * p.T;
  const volS = p.sigmaS * sqrtT;
  const volX = p.sigmaX * sqrtT;
  const rhoBar = Math.sqrt(Math.max(0.0, 1.0 - p.rho * p.rho));
  const rnScale = Math.exp((p.rd - p.rf) * p.T);

  let sumLam = 0.0;
  let sumQ = 0.0;

  for (let i = 0; i < mcPairs; i++) {
    const z1 = rng.nextNormal();
    const z2 = rng.nextNormal();

    const wS_p = z1;
    const wX_p = p.rho * z1 + rhoBar * z2;
    const wS_n = -z1;
    const wX_n = -(p.rho * z1 + rhoBar * z2);

    const ST_p = p.S0 * Math.exp(driftS_Qf + volS * wS_p);
    const XT_p = p.X0 * Math.exp(driftX_Qf + volX * wX_p);
    const ST_n = p.S0 * Math.exp(driftS_Qf + volS * wS_n);
    const XT_n = p.X0 * Math.exp(driftX_Qf + volX * wX_n);

    // Exact Radon-Nikodym derivative dQ_d / dQ_f
    const lam_p = (p.X0 / XT_p) * rnScale;
    const lam_n = (p.X0 / XT_n) * rnScale;

    const q_p = lam_p * p.Xfix * discRd * Math.max(ST_p - p.Kf, 0.0);
    const q_n = lam_n * p.Xfix * discRd * Math.max(ST_n - p.Kf, 0.0);

    sumLam += 0.5 * (lam_p + lam_n);
    sumQ += 0.5 * (q_p + q_n);
  }

  return {
    lambdaMean: sumLam / mcPairs,
    quantoCall: sumQ / mcPairs,
  };
}
