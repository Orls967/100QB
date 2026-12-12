// SSVI time-structured surface parameters, exact integer grid axes, raw-SVI mapping,
// Durrleman & Gatheral denominators, wing limits, and closed-form survival D(k).

import { normCdf, normPdf } from './special.js';

export const ETA_C = [25, 50, 75, 100, 125, 150, 175, 200, 225] as const;
export const GAM_C = [0, 20, 40, 60, 80] as const;
export const V0_C = [100, 200, 400, 600, 900, 1600] as const;
export const VINF_C = [100, 200, 400, 600, 900] as const;
export const KAP_C = [50, 100, 200, 400] as const;
export const RHO_C = [-70, -60, -50, -40, -30, -20, -10, 0, 10, 20, 30, 40, 50, 60, 70] as const;

export const FULL_N_ETA = 9;
export const FULL_N_GAM = 5;
export const FULL_N_V0 = 6;
export const FULL_N_VINF = 5;
export const FULL_N_KAP = 4;
export const FULL_N_RHO = 15;
export const FULL_N_T = 1500;
export const FULL_N_K = 100_000_000;
export const FULL_SURFACES = 81_000;
export const FULL_ROWS = 121_500_000;
export const FULL_BF_STRIDE = 50_000;
export const FULL_A1_STRIDE = 500_000;
export const FULL_SAMPLE_STRIDE = 6_075;

export interface SurfaceParams {
  surfId: number;
  iEta: number;
  iGam: number;
  iV0: number;
  iVinf: number;
  iKap: number;
  iRho: number;
  eta: number;
  gamma: number;
  v0: number;
  vinf: number;
  kappa: number;
  rho: number;
}

export interface RawSVI {
  a: number;
  b: number;
  rho: number;
  m: number;
  sigma: number;
}

export function encodeSurfId(
  iEta: number, iGam: number, iV0: number, iVinf: number, iKap: number, iRho: number,
): number {
  return ((((iEta * 5 + iGam) * 6 + iV0) * 5 + iVinf) * 4 + iKap) * 15 + iRho;
}

export function decodeSurfId(surfId: number): SurfaceParams {
  let t = surfId;
  const iRho = t % 15; t = (t - iRho) / 15;
  const iKap = t % 4; t = (t - iKap) / 4;
  const iVinf = t % 5; t = (t - iVinf) / 5;
  const iV0 = t % 6; t = (t - iV0) / 6;
  const iGam = t % 5; t = (t - iGam) / 5;
  const iEta = t;
  return {
    surfId,
    iEta,
    iGam,
    iV0,
    iVinf,
    iKap,
    iRho,
    eta: ETA_C[iEta] / 100.0,
    gamma: GAM_C[iGam] / 100.0,
    v0: V0_C[iV0] / 10000.0,
    vinf: VINF_C[iVinf] / 10000.0,
    kappa: KAP_C[iKap] / 100.0,
    rho: RHO_C[iRho] / 100.0,
  };
}

export function encodeRowId(surfId: number, j1Based: number): number {
  return surfId * FULL_N_T + (j1Based - 1);
}

export function decodeRowId(rowId: number): { surfId: number; j: number } {
  const rem = rowId % FULL_N_T;
  return { surfId: (rowId - rem) / FULL_N_T, j: rem + 1 };
}

export function thetaOf(v0: number, vinf: number, kappa: number, T: number): number {
  return vinf * T + ((v0 - vinf) * (1.0 - Math.exp(-kappa * T))) / kappa;
}

export function thetaPrimeOf(v0: number, vinf: number, kappa: number, T: number): number {
  return vinf + (v0 - vinf) * Math.exp(-kappa * T);
}

export function phiOf(eta: number, gamma: number, theta: number): number {
  return gamma === 0.0 ? eta : eta * Math.pow(theta, -gamma);
}

export function ssviToRaw(theta: number, phi: number, rho: number): RawSVI {
  const oneMinusR2 = 1.0 - rho * rho;
  const invPhi = 1.0 / phi;
  return {
    a: 0.5 * theta * oneMinusR2,
    b: 0.5 * theta * phi,
    rho,
    m: -rho * invPhi,
    sigma: Math.sqrt(oneMinusR2) * invPhi,
  };
}

export function evalDurrlemanG(k: number, w: number, w1: number, w2: number): number {
  const invW = 1.0 / w;
  const t1 = 1.0 - 0.5 * k * w1 * invW;
  return t1 * t1 - 0.25 * w1 * w1 * (invW + 0.25) + 0.5 * w2;
}

export function evalGatheralG(k: number, w: number, w1: number, w2: number): number {
  const invW = 1.0 / w;
  return 1.0 - k * w1 * invW + 0.25 * (-0.25 - invW + k * k * invW * invW) * w1 * w1 + 0.5 * w2;
}

export function wingLimitG(b: number, rho: number, sign: 1 | -1): number {
  const beta = b * (1.0 + sign * rho);
  return (4.0 - beta * beta) * 0.0625;
}

export interface SSVIPointEval {
  w: number;
  w1: number;
  w2: number;
  dThetaW: number;
  gDurrleman: number;
  gGatheral: number;
}

export function evalSSVIPoint(
  theta: number,
  phi: number,
  rho: number,
  gamma: number,
  k: number,
): SSVIPointEval {
  const z = phi * k;
  const zp = z + rho;
  const oneMinusR2 = 1.0 - rho * rho;
  const R = Math.sqrt(zp * zp + oneMinusR2);
  const invR = 1.0 / R;
  const w = 0.5 * theta * (1.0 + rho * z + R);
  const ratio = rho + zp * invR;
  const w1 = 0.5 * theta * phi * ratio;
  const w2 = 0.5 * theta * phi * phi * oneMinusR2 * (invR * invR * invR);
  const dThetaW = w / theta - 0.5 * gamma * phi * k * ratio;
  const gDurrleman = evalDurrlemanG(k, w, w1, w2);
  const gGatheral = evalGatheralG(k, w, w1, w2);
  return { w, w1, w2, dThetaW, gDurrleman, gGatheral };
}

export function evalRawSVIW(raw: RawSVI, k: number): number {
  const x = k - raw.m;
  return raw.a + raw.b * (raw.rho * x + Math.sqrt(x * x + raw.sigma * raw.sigma));
}

export function ssviSurvivalD(
  theta: number,
  phi: number,
  rho: number,
  k: number,
): number {
  const z = phi * k;
  const zp = z + rho;
  const oneMinusR2 = 1.0 - rho * rho;
  const R = Math.sqrt(zp * zp + oneMinusR2);
  const w = 0.5 * theta * (1.0 + rho * z + R);
  const w1 = 0.5 * theta * phi * (rho + zp / R);
  const sw = Math.sqrt(w);
  const dm = -k / sw - 0.5 * sw;
  return normCdf(dm) - (normPdf(dm) * w1) / (2.0 * sw);
}

let cachedSFreeS12: { sFree: number[]; s12: number[] } | null = null;

// Locked S_free and S12 selection rule (SPEC Section 2.4):
// S_free = all surfaces with i_rho = 4 (rho = -0.3) where all 1,500 rows satisfy c1 < 4 and c2 <= 4.
export function selectSFreeAndS12(): { sFree: number[]; s12: number[] } {
  if (cachedSFreeS12 !== null) {
    return { sFree: cachedSFreeS12.sFree.slice(), s12: cachedSFreeS12.s12.slice() };
  }
  const sFree: number[] = [];
  const iRho = 4; // rho = -0.3
  const onePlusAbsRho = 1.3;
  for (let ie = 0; ie < FULL_N_ETA; ie++) {
    const eta = ETA_C[ie] / 100.0;
    for (let ig = 0; ig < FULL_N_GAM; ig++) {
      const gam = GAM_C[ig] / 100.0;
      for (let iv0 = 0; iv0 < FULL_N_V0; iv0++) {
        const v0 = V0_C[iv0] / 10000.0;
        for (let ivi = 0; ivi < FULL_N_VINF; ivi++) {
          const vinf = VINF_C[ivi] / 10000.0;
          for (let ik = 0; ik < FULL_N_KAP; ik++) {
            const kap = KAP_C[ik] / 100.0;
            let ok = true;
            for (let j = 1; j <= FULL_N_T; j++) {
              const T = j / 250.0;
              const th = thetaOf(v0, vinf, kap, T);
              const phi = phiOf(eta, gam, th);
              const c1 = th * phi * onePlusAbsRho;
              const c2 = c1 * phi;
              if (!(c1 < 4.0 && c2 <= 4.0)) {
                ok = false;
                break;
              }
            }
            if (ok) {
              sFree.push(encodeSurfId(ie, ig, iv0, ivi, ik, iRho));
            }
          }
        }
      }
    }
  }
  const s12: number[] = [];
  if (sFree.length <= 12) {
    for (const id of sFree) s12.push(id);
  } else {
    for (let i = 0; i < 12; i++) {
      s12.push(sFree[Math.floor((i * (sFree.length - 1)) / 11)]);
    }
  }
  cachedSFreeS12 = { sFree, s12 };
  return { sFree: sFree.slice(), s12: s12.slice() };
}
