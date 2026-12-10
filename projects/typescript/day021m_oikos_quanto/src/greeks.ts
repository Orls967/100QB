import { normCdf, normPdf } from "./math_util.js";
import { compoCallPrice, compoD1D2, compoPutPrice } from "./analytic_compo.js";
import { quantoCallPrice, quantoD1D2, quantoPutPrice } from "./analytic_quanto.js";
import { GreeksResult, QuantoParams } from "./types.js";

export function quantoCallGreeks(p: QuantoParams): GreeksResult {
  const sqrtT = Math.sqrt(p.T);
  const disc = Math.exp(-p.rd * p.T);
  const { d1, d2, fq } = quantoD1D2(p);
  const nd1 = normCdf(d1);
  const nd2 = normCdf(d2);
  const pd1 = normPdf(d1);

  const deltaS = p.Xfix * disc * (fq / p.S0) * nd1;
  const gammaS = (p.Xfix * disc * fq * pd1) / (p.S0 * p.S0 * p.sigmaS * sqrtT);
  const vegaBlack = p.Xfix * disc * fq * pd1 * sqrtT;
  const vegaS = vegaBlack - p.rho * p.sigmaX * p.T * p.Xfix * disc * fq * nd1;
  const vegaX = -p.rho * p.sigmaS * p.T * p.Xfix * disc * fq * nd1;
  const cegaRho = -p.sigmaS * p.sigmaX * p.T * p.Xfix * disc * fq * nd1;

  const driftQ = p.rf - p.q - p.rho * p.sigmaS * p.sigmaX;
  const c = p.Xfix * disc * (fq * nd1 - p.Kf * nd2);
  const theta =
    -p.rd * c +
    p.Xfix * disc * fq * nd1 * driftQ +
    (p.Xfix * disc * fq * pd1 * p.sigmaS) / (2.0 * sqrtT);
  const rhoRd = -p.T * c;

  return { deltaS, gammaS, vegaS, vegaX, cegaRho, theta, rhoRd };
}

export function quantoPutGreeks(p: QuantoParams): GreeksResult {
  const sqrtT = Math.sqrt(p.T);
  const disc = Math.exp(-p.rd * p.T);
  const { d1, d2, fq } = quantoD1D2(p);
  const nmd1 = normCdf(-d1);
  const nmd2 = normCdf(-d2);
  const pd1 = normPdf(d1);

  const deltaS = -p.Xfix * disc * (fq / p.S0) * nmd1;
  const gammaS = (p.Xfix * disc * fq * pd1) / (p.S0 * p.S0 * p.sigmaS * sqrtT);
  const vegaBlack = p.Xfix * disc * fq * pd1 * sqrtT;
  const vegaS = vegaBlack + p.rho * p.sigmaX * p.T * p.Xfix * disc * fq * nmd1;
  const vegaX = p.rho * p.sigmaS * p.T * p.Xfix * disc * fq * nmd1;
  const cegaRho = p.sigmaS * p.sigmaX * p.T * p.Xfix * disc * fq * nmd1;

  const driftQ = p.rf - p.q - p.rho * p.sigmaS * p.sigmaX;
  const put = p.Xfix * disc * (p.Kf * nmd2 - fq * nmd1);
  const theta =
    -p.rd * put -
    p.Xfix * disc * fq * nmd1 * driftQ +
    (p.Xfix * disc * fq * pd1 * p.sigmaS) / (2.0 * sqrtT);
  const rhoRd = -p.T * put;

  return { deltaS, gammaS, vegaS, vegaX, cegaRho, theta, rhoRd };
}

export function compoCallGreeks(p: QuantoParams): GreeksResult {
  const sqrtT = Math.sqrt(p.T);
  const disc = Math.exp(-p.rd * p.T);
  const { d1, d2, fc, kd, sigmaC } = compoD1D2(p);
  const nd1 = normCdf(d1);
  const nd2 = normCdf(d2);
  const pd1 = normPdf(d1);

  const deltaS = disc * (fc / p.S0) * nd1;
  const gammaS = (disc * fc * pd1) / (p.S0 * p.S0 * sigmaC * sqrtT);
  const vegaC = disc * fc * pd1 * sqrtT;
  const vegaS = vegaC * ((p.sigmaS + p.rho * p.sigmaX) / sigmaC);
  const vegaX = vegaC * ((p.sigmaX + p.rho * p.sigmaS) / sigmaC);
  const cegaRho = vegaC * ((p.sigmaS * p.sigmaX) / sigmaC);

  const c = disc * (fc * nd1 - kd * nd2);
  const theta =
    -p.rd * c +
    disc * fc * nd1 * (p.rd - p.q) +
    (disc * fc * pd1 * sigmaC) / (2.0 * sqrtT);
  const rhoRd = p.T * kd * disc * nd2;

  return { deltaS, gammaS, vegaS, vegaX, cegaRho, theta, rhoRd };
}

export function compoPutGreeks(p: QuantoParams): GreeksResult {
  const sqrtT = Math.sqrt(p.T);
  const disc = Math.exp(-p.rd * p.T);
  const { d1, d2, fc, kd, sigmaC } = compoD1D2(p);
  const nmd1 = normCdf(-d1);
  const nmd2 = normCdf(-d2);
  const pd1 = normPdf(d1);

  const deltaS = -disc * (fc / p.S0) * nmd1;
  const gammaS = (disc * fc * pd1) / (p.S0 * p.S0 * sigmaC * sqrtT);
  const vegaC = disc * fc * pd1 * sqrtT;
  const vegaS = vegaC * ((p.sigmaS + p.rho * p.sigmaX) / sigmaC);
  const vegaX = vegaC * ((p.sigmaX + p.rho * p.sigmaS) / sigmaC);
  const cegaRho = vegaC * ((p.sigmaS * p.sigmaX) / sigmaC);

  const put = disc * (kd * nmd2 - fc * nmd1);
  const theta =
    -p.rd * put -
    disc * fc * nmd1 * (p.rd - p.q) +
    (disc * fc * pd1 * sigmaC) / (2.0 * sqrtT);
  const rhoRd = -p.T * kd * disc * nmd2;

  return { deltaS, gammaS, vegaS, vegaX, cegaRho, theta, rhoRd };
}

export function verifyGreeksFiniteDiff(
  p: QuantoParams,
  kind: "quanto" | "compo",
  isCall = true
): { maxRelErr: number; analytic: GreeksResult; fd: GreeksResult } {
  const pricer =
    kind === "quanto"
      ? isCall
        ? quantoCallPrice
        : quantoPutPrice
      : isCall
        ? compoCallPrice
        : compoPutPrice;
  const analytic =
    kind === "quanto"
      ? isCall
        ? quantoCallGreeks(p)
        : quantoPutGreeks(p)
      : isCall
        ? compoCallGreeks(p)
        : compoPutGreeks(p);

  const hS = 1e-4 * p.S0;
  const hSig = 1e-5;
  const hRho = 1e-5;
  const hT = 1e-5;
  const hR = 1e-5;

  const v0 = pricer(p);
  const vSp = pricer({ ...p, S0: p.S0 + hS });
  const vSm = pricer({ ...p, S0: p.S0 - hS });
  const deltaS = (vSp - vSm) / (2.0 * hS);
  const gammaS = (vSp - 2.0 * v0 + vSm) / (hS * hS);

  const vSgp = pricer({ ...p, sigmaS: p.sigmaS + hSig });
  const vSgm = pricer({ ...p, sigmaS: p.sigmaS - hSig });
  const vegaS = (vSgp - vSgm) / (2.0 * hSig);

  const vXgp = pricer({ ...p, sigmaX: p.sigmaX + hSig });
  const vXgm = pricer({ ...p, sigmaX: p.sigmaX - hSig });
  const vegaX = (vXgp - vXgm) / (2.0 * hSig);

  const vRp = pricer({ ...p, rho: p.rho + hRho });
  const vRm = pricer({ ...p, rho: p.rho - hRho });
  const cegaRho = (vRp - vRm) / (2.0 * hRho);

  const vTp = pricer({ ...p, T: p.T + hT });
  const vTm = pricer({ ...p, T: p.T - hT });
  const theta = (vTp - vTm) / (2.0 * hT);

  const vRdp = pricer({ ...p, rd: p.rd + hR });
  const vRdm = pricer({ ...p, rd: p.rd - hR });
  const rhoRd = (vRdp - vRdm) / (2.0 * hR);

  const fd: GreeksResult = { deltaS, gammaS, vegaS, vegaX, cegaRho, theta, rhoRd };

  const rel = (a: number, b: number): number => {
    const denom = Math.max(1e-6, Math.abs(a), Math.abs(b));
    return Math.abs(a - b) / denom;
  };
  const maxRelErr = Math.max(
    rel(analytic.deltaS, fd.deltaS),
    rel(analytic.gammaS, fd.gammaS),
    rel(analytic.vegaS, fd.vegaS),
    rel(analytic.vegaX, fd.vegaX),
    rel(analytic.cegaRho, fd.cegaRho),
    rel(analytic.theta, fd.theta),
    rel(analytic.rhoRd, fd.rhoRd)
  );

  return { maxRelErr, analytic, fd };
}
