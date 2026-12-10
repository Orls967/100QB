import { forwardCompo } from "./analytic_compo.js";
import { Xoshiro256PP } from "./rng.js";
import { QuantoParams } from "./types.js";

export interface McQdRep {
  quantoCall: number;
  compoCall: number;
  digitalQuantoCall: number;
}

export function simulateMcQdRep(
  p: QuantoParams,
  mcPairs: number,
  rng: Xoshiro256PP,
  fqAnalytic: number,
  fcAnalytic: number
): McQdRep {
  const sqrtT = Math.sqrt(p.T);
  const discRd = Math.exp(-p.rd * p.T);
  const driftS = (p.rf - p.q - p.rho * p.sigmaS * p.sigmaX - 0.5 * p.sigmaS * p.sigmaS) * p.T;
  const driftX = (p.rd - p.rf - 0.5 * p.sigmaX * p.sigmaX) * p.T;
  const volS = p.sigmaS * sqrtT;
  const volX = p.sigmaX * sqrtT;
  const rhoBar = Math.sqrt(Math.max(0.0, 1.0 - p.rho * p.rho));
  const kd = p.Kf * p.X0;

  let sumQ = 0.0;
  let sumC = 0.0;
  let sumD = 0.0;

  for (let i = 0; i < mcPairs; i++) {
    const z1 = rng.nextNormal();
    const z2 = rng.nextNormal();

    const wS_p = z1;
    const wX_p = p.rho * z1 + rhoBar * z2;
    const wS_n = -z1;
    const wX_n = -(p.rho * z1 + rhoBar * z2);

    const ST_p = p.S0 * Math.exp(driftS + volS * wS_p);
    const XT_p = p.X0 * Math.exp(driftX + volX * wX_p);
    const ST_n = p.S0 * Math.exp(driftS + volS * wS_n);
    const XT_n = p.X0 * Math.exp(driftX + volX * wX_n);

    // Control variate on forwards (coefficient 0.5 to keep non-zero SE)
    const cvQ_p = 0.5 * p.Xfix * discRd * (ST_p - fqAnalytic);
    const cvQ_n = 0.5 * p.Xfix * discRd * (ST_n - fqAnalytic);
    const payQ_p = p.Xfix * discRd * Math.max(ST_p - p.Kf, 0.0) - cvQ_p;
    const payQ_n = p.Xfix * discRd * Math.max(ST_n - p.Kf, 0.0) - cvQ_n;

    const sx_p = ST_p * XT_p;
    const sx_n = ST_n * XT_n;
    const cvC_p = 0.5 * discRd * (sx_p - fcAnalytic);
    const cvC_n = 0.5 * discRd * (sx_n - fcAnalytic);
    const payC_p = discRd * Math.max(sx_p - kd, 0.0) - cvC_p;
    const payC_n = discRd * Math.max(sx_n - kd, 0.0) - cvC_n;

    const payD_p = ST_p > p.Kf ? p.Xfix * discRd : 0.0;
    const payD_n = ST_n > p.Kf ? p.Xfix * discRd : 0.0;

    sumQ += 0.5 * (payQ_p + payQ_n);
    sumC += 0.5 * (payC_p + payC_n);
    sumD += 0.5 * (payD_p + payD_n);
  }

  return {
    quantoCall: sumQ / mcPairs,
    compoCall: sumC / mcPairs,
    digitalQuantoCall: sumD / mcPairs,
  };
}

// Re-export helper so callers can pass forwards cleanly
export function forwardPair(p: QuantoParams): { fq: number; fc: number } {
  return { fq: forwardCompo(p), fc: forwardCompo(p) };
}
