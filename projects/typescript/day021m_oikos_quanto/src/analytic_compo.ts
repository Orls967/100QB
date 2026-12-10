import { normCdf } from "./math_util.js";
import {
  digitalQuantoCallPrice,
  digitalQuantoPutPrice,
  forwardQuanto,
  forwardQuantoValue,
  quantoCallPrice,
  quantoDriftAdjustment,
  quantoParityError,
  quantoPutPrice,
} from "./analytic_quanto.js";
import { AnalyticalPrices, QuantoParams } from "./types.js";

export function compositeVolatility(p: QuantoParams): number {
  const v2 = p.sigmaS * p.sigmaS + p.sigmaX * p.sigmaX + 2.0 * p.rho * p.sigmaS * p.sigmaX;
  return Math.sqrt(Math.max(1e-18, v2));
}

export function forwardCompo(p: QuantoParams): number {
  return p.S0 * p.X0 * Math.exp((p.rd - p.q) * p.T);
}

export function forwardCompoValue(p: QuantoParams): number {
  const disc = Math.exp(-p.rd * p.T);
  const kd = p.Kf * p.X0;
  return disc * (forwardCompo(p) - kd);
}

export function compoD1D2(p: QuantoParams): {
  d1: number;
  d2: number;
  fc: number;
  kd: number;
  sigmaC: number;
} {
  const fc = forwardCompo(p);
  const kd = p.Kf * p.X0;
  const sigmaC = compositeVolatility(p);
  const volSqrtT = sigmaC * Math.sqrt(p.T);
  const d1 = (Math.log(fc / kd) + 0.5 * sigmaC * sigmaC * p.T) / volSqrtT;
  const d2 = d1 - volSqrtT;
  return { d1, d2, fc, kd, sigmaC };
}

export function compoCallPrice(p: QuantoParams): number {
  if (p.T <= 0.0) {
    return Math.max(p.S0 * p.X0 - p.Kf * p.X0, 0.0);
  }
  const disc = Math.exp(-p.rd * p.T);
  const { d1, d2, fc, kd } = compoD1D2(p);
  return disc * (fc * normCdf(d1) - kd * normCdf(d2));
}

export function compoPutPrice(p: QuantoParams): number {
  if (p.T <= 0.0) {
    return Math.max(p.Kf * p.X0 - p.S0 * p.X0, 0.0);
  }
  const disc = Math.exp(-p.rd * p.T);
  const { d1, d2, fc, kd } = compoD1D2(p);
  return disc * (kd * normCdf(-d2) - fc * normCdf(-d1));
}

export function digitalCompoCallPrice(p: QuantoParams): number {
  if (p.T <= 0.0) {
    return p.S0 * p.X0 > p.Kf * p.X0 ? 1.0 : 0.0;
  }
  const disc = Math.exp(-p.rd * p.T);
  const { d2 } = compoD1D2(p);
  return disc * normCdf(d2);
}

export function digitalCompoPutPrice(p: QuantoParams): number {
  if (p.T <= 0.0) {
    return p.S0 * p.X0 < p.Kf * p.X0 ? 1.0 : 0.0;
  }
  const disc = Math.exp(-p.rd * p.T);
  const { d2 } = compoD1D2(p);
  return disc * normCdf(-d2);
}

export function compoParityError(p: QuantoParams): number {
  const c = compoCallPrice(p);
  const put = compoPutPrice(p);
  const fwdVal = forwardCompoValue(p);
  return Math.abs(c - put - fwdVal);
}

export function computeAllAnalytical(p: QuantoParams): AnalyticalPrices {
  return {
    fwdQuanto: forwardQuanto(p),
    fwdQuantoValue: forwardQuantoValue(p),
    fwdCompo: forwardCompo(p),
    fwdCompoValue: forwardCompoValue(p),
    quantoCall: quantoCallPrice(p),
    quantoPut: quantoPutPrice(p),
    compoCall: compoCallPrice(p),
    compoPut: compoPutPrice(p),
    digitalQuantoCall: digitalQuantoCallPrice(p),
    digitalQuantoPut: digitalQuantoPutPrice(p),
    digitalCompoCall: digitalCompoCallPrice(p),
    digitalCompoPut: digitalCompoPutPrice(p),
    sigmaC: compositeVolatility(p),
    quantoDriftAdj: quantoDriftAdjustment(p),
    parityQuantoErr: quantoParityError(p),
    parityCompoErr: compoParityError(p),
  };
}
