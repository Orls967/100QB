import { normCdf } from "./math_util.js";
import { QuantoParams } from "./types.js";

export function quantoDriftAdjustment(p: QuantoParams): number {
  return -p.rho * p.sigmaS * p.sigmaX;
}

export function forwardQuanto(p: QuantoParams): number {
  const drift = p.rf - p.q + quantoDriftAdjustment(p);
  return p.S0 * Math.exp(drift * p.T);
}

export function forwardQuantoValue(p: QuantoParams): number {
  const disc = Math.exp(-p.rd * p.T);
  return p.Xfix * disc * (forwardQuanto(p) - p.Kf);
}

export function quantoD1D2(p: QuantoParams): { d1: number; d2: number; fq: number } {
  const fq = forwardQuanto(p);
  const volSqrtT = p.sigmaS * Math.sqrt(p.T);
  const d1 = (Math.log(fq / p.Kf) + 0.5 * p.sigmaS * p.sigmaS * p.T) / volSqrtT;
  const d2 = d1 - volSqrtT;
  return { d1, d2, fq };
}

export function quantoCallPrice(p: QuantoParams): number {
  if (p.T <= 0.0) {
    return p.Xfix * Math.max(p.S0 - p.Kf, 0.0);
  }
  const disc = Math.exp(-p.rd * p.T);
  const { d1, d2, fq } = quantoD1D2(p);
  return p.Xfix * disc * (fq * normCdf(d1) - p.Kf * normCdf(d2));
}

export function quantoPutPrice(p: QuantoParams): number {
  if (p.T <= 0.0) {
    return p.Xfix * Math.max(p.Kf - p.S0, 0.0);
  }
  const disc = Math.exp(-p.rd * p.T);
  const { d1, d2, fq } = quantoD1D2(p);
  return p.Xfix * disc * (p.Kf * normCdf(-d2) - fq * normCdf(-d1));
}

export function digitalQuantoCallPrice(p: QuantoParams): number {
  if (p.T <= 0.0) {
    return p.S0 > p.Kf ? p.Xfix : 0.0;
  }
  const disc = Math.exp(-p.rd * p.T);
  const { d2 } = quantoD1D2(p);
  return p.Xfix * disc * normCdf(d2);
}

export function digitalQuantoPutPrice(p: QuantoParams): number {
  if (p.T <= 0.0) {
    return p.S0 < p.Kf ? p.Xfix : 0.0;
  }
  const disc = Math.exp(-p.rd * p.T);
  const { d2 } = quantoD1D2(p);
  return p.Xfix * disc * normCdf(-d2);
}

export function quantoParityError(p: QuantoParams): number {
  const c = quantoCallPrice(p);
  const put = quantoPutPrice(p);
  const fwdVal = forwardQuantoValue(p);
  return Math.abs(c - put - fwdVal);
}

export function bsVanillaCallDom(
  S0: number,
  K: number,
  r: number,
  q: number,
  sigma: number,
  T: number
): number {
  const fwd = S0 * Math.exp((r - q) * T);
  const disc = Math.exp(-r * T);
  const volSqrtT = sigma * Math.sqrt(T);
  const d1 = (Math.log(fwd / K) + 0.5 * sigma * sigma * T) / volSqrtT;
  const d2 = d1 - volSqrtT;
  return disc * (fwd * normCdf(d1) - K * normCdf(d2));
}
