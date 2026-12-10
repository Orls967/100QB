import { compoD1D2 } from "./analytic_compo.js";
import {
  digitalCompoCallPrice,
  digitalCompoPutPrice,
} from "./analytic_compo.js";
import {
  digitalQuantoCallPrice,
  digitalQuantoPutPrice,
  quantoD1D2,
} from "./analytic_quanto.js";
import { normCdf, normPdf } from "./math_util.js";
import { GreeksResult, QuantoParams } from "./types.js";

export function digitalQuantoCallGreeks(p: QuantoParams): GreeksResult {
  const sqrtT = Math.sqrt(p.T);
  const volSqrtT = p.sigmaS * sqrtT;
  const disc = Math.exp(-p.rd * p.T);
  const { d2 } = quantoD1D2(p);
  const pd2 = normPdf(d2);
  const nd2 = normCdf(d2);

  const deltaS = (p.Xfix * disc * pd2) / (p.S0 * volSqrtT);
  const gammaS =
    -(p.Xfix * disc * pd2 * (1.0 + d2 / volSqrtT)) / (p.S0 * p.S0 * volSqrtT);
  const dd2_dsigmaS = -sqrtT - d2 / p.sigmaS - (p.rho * p.sigmaX * p.T) / volSqrtT;
  const vegaS = p.Xfix * disc * pd2 * dd2_dsigmaS;
  const vegaX = -p.Xfix * disc * pd2 * ((p.rho * p.sigmaS * p.T) / volSqrtT);
  const cegaRho = -p.Xfix * disc * pd2 * ((p.sigmaS * p.sigmaX * p.T) / volSqrtT);

  const driftAdj = p.rf - p.q - p.rho * p.sigmaS * p.sigmaX - 0.5 * p.sigmaS * p.sigmaS;
  const dd2_dT =
    driftAdj / volSqrtT -
    0.5 * d2 / p.T;
  const price = p.Xfix * disc * nd2;
  const theta = -p.rd * price + p.Xfix * disc * pd2 * dd2_dT;
  const rhoRd = -p.T * price;

  return { deltaS, gammaS, vegaS, vegaX, cegaRho, theta, rhoRd };
}

export function digitalQuantoPutGreeks(p: QuantoParams): GreeksResult {
  const cg = digitalQuantoCallGreeks(p);
  const disc = Math.exp(-p.rd * p.T);
  const price = p.Xfix * disc - digitalQuantoCallPrice(p);
  return {
    deltaS: -cg.deltaS,
    gammaS: -cg.gammaS,
    vegaS: -cg.vegaS,
    vegaX: -cg.vegaX,
    cegaRho: -cg.cegaRho,
    theta: -p.rd * price - (cg.theta + p.rd * (p.Xfix * disc - price)),
    rhoRd: -p.T * price,
  };
}

export function digitalCompoCallGreeks(p: QuantoParams): GreeksResult {
  const sqrtT = Math.sqrt(p.T);
  const disc = Math.exp(-p.rd * p.T);
  const { d2, sigmaC } = compoD1D2(p);
  const volSqrtT = sigmaC * sqrtT;
  const pd2 = normPdf(d2);
  const nd2 = normCdf(d2);

  const deltaS = (disc * pd2) / (p.S0 * volSqrtT);
  const gammaS = -(disc * pd2 * (1.0 + d2 / volSqrtT)) / (p.S0 * p.S0 * volSqrtT);

  const dd2_dsigmaC = -sqrtT - d2 / sigmaC;
  const dsigC_dsigS = (p.sigmaS + p.rho * p.sigmaX) / sigmaC;
  const dsigC_dsigX = (p.sigmaX + p.rho * p.sigmaS) / sigmaC;
  const dsigC_drho = (p.sigmaS * p.sigmaX) / sigmaC;

  const vegaS = disc * pd2 * dd2_dsigmaC * dsigC_dsigS;
  const vegaX = disc * pd2 * dd2_dsigmaC * dsigC_dsigX;
  const cegaRho = disc * pd2 * dd2_dsigmaC * dsigC_drho;

  const dd2_dT = (p.rd - p.q - 0.5 * sigmaC * sigmaC) / volSqrtT - 0.5 * d2 / p.T;
  const price = disc * nd2;
  const theta = -p.rd * price + disc * pd2 * dd2_dT;
  const rhoRd = -p.T * price + disc * pd2 * (sqrtT / sigmaC);

  return { deltaS, gammaS, vegaS, vegaX, cegaRho, theta, rhoRd };
}

export function digitalCompoPutGreeks(p: QuantoParams): GreeksResult {
  const cg = digitalCompoCallGreeks(p);
  const disc = Math.exp(-p.rd * p.T);
  const price = digitalCompoPutPrice(p);
  const callP = digitalCompoCallPrice(p);
  return {
    deltaS: -cg.deltaS,
    gammaS: -cg.gammaS,
    vegaS: -cg.vegaS,
    vegaX: -cg.vegaX,
    cegaRho: -cg.cegaRho,
    theta: -p.rd * (price + callP) - cg.theta,
    rhoRd: -p.T * disc - cg.rhoRd,
  };
}

export function verifyDigitalGreeksFd(
  p: QuantoParams,
  kind: "quanto" | "compo",
  isCall: boolean
): { maxRelErr: number; analytic: GreeksResult } {
  const pricer =
    kind === "quanto"
      ? isCall
        ? digitalQuantoCallPrice
        : digitalQuantoPutPrice
      : isCall
        ? digitalCompoCallPrice
        : digitalCompoPutPrice;
  const analytic =
    kind === "quanto"
      ? isCall
        ? digitalQuantoCallGreeks(p)
        : digitalQuantoPutGreeks(p)
      : isCall
        ? digitalCompoCallGreeks(p)
        : digitalCompoPutGreeks(p);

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
  const vegaS = (pricer({ ...p, sigmaS: p.sigmaS + hSig }) - pricer({ ...p, sigmaS: p.sigmaS - hSig })) / (2.0 * hSig);
  const vegaX = (pricer({ ...p, sigmaX: p.sigmaX + hSig }) - pricer({ ...p, sigmaX: p.sigmaX - hSig })) / (2.0 * hSig);
  const cegaRho = (pricer({ ...p, rho: p.rho + hRho }) - pricer({ ...p, rho: p.rho - hRho })) / (2.0 * hRho);
  const theta = (pricer({ ...p, T: p.T + hT }) - pricer({ ...p, T: p.T - hT })) / (2.0 * hT);
  const rhoRd = (pricer({ ...p, rd: p.rd + hR }) - pricer({ ...p, rd: p.rd - hR })) / (2.0 * hR);

  const rel = (a: number, b: number): number => Math.abs(a - b) / Math.max(1e-5, Math.abs(a), Math.abs(b));
  const maxRelErr = Math.max(
    rel(analytic.deltaS, deltaS),
    rel(analytic.gammaS, gammaS),
    rel(analytic.vegaS, vegaS),
    rel(analytic.vegaX, vegaX),
    rel(analytic.cegaRho, cegaRho),
    rel(analytic.theta, theta),
    rel(analytic.rhoRd, rhoRd)
  );
  return { maxRelErr, analytic };
}
