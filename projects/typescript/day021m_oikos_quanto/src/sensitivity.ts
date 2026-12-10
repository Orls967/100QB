import { computeAllAnalytical } from "./analytic_compo.js";
import { compoCallGreeks, quantoCallGreeks } from "./greeks.js";
import { QuantoParams } from "./types.js";

export interface CorrelationSweepPoint {
  rho: number;
  fwdQuanto: number;
  fwdCompo: number;
  quantoCall: number;
  compoCall: number;
  cegaQuanto: number;
  cegaCompo: number;
  sigmaC: number;
  driftAdj: number;
}

export function runCorrelationSweep(base: QuantoParams, rhos: number[]): CorrelationSweepPoint[] {
  return rhos.map((rho) => {
    const p: QuantoParams = { ...base, rho };
    const a = computeAllAnalytical(p);
    const gq = quantoCallGreeks(p);
    const gc = compoCallGreeks(p);
    return {
      rho,
      fwdQuanto: a.fwdQuanto,
      fwdCompo: a.fwdCompo,
      quantoCall: a.quantoCall,
      compoCall: a.compoCall,
      cegaQuanto: gq.cegaRho,
      cegaCompo: gc.cegaRho,
      sigmaC: a.sigmaC,
      driftAdj: a.quantoDriftAdj,
    };
  });
}

export function verifyOppositeCorrelationSign(base: QuantoParams): {
  valid: boolean;
  cegaQuanto: number;
  cegaCompo: number;
  quantoDiff: number;
  compoDiff: number;
} {
  const pNeg: QuantoParams = { ...base, rho: -0.6 };
  const pPos: QuantoParams = { ...base, rho: 0.6 };
  const aNeg = computeAllAnalytical(pNeg);
  const aPos = computeAllAnalytical(pPos);
  const gq = quantoCallGreeks(base);
  const gc = compoCallGreeks(base);

  const valid =
    gq.cegaRho < 0.0 &&
    gc.cegaRho > 0.0 &&
    aNeg.quantoCall > aPos.quantoCall &&
    aPos.compoCall > aNeg.compoCall;

  return {
    valid,
    cegaQuanto: gq.cegaRho,
    cegaCompo: gc.cegaRho,
    quantoDiff: aNeg.quantoCall - aPos.quantoCall,
    compoDiff: aPos.compoCall - aNeg.compoCall,
  };
}
