// Monomorphic zero-allocation brute-force row evaluator (nunchi_row_bruteforce).
// Evaluates every strike k_i = (2*i - (nk - 1)) / (nk / 2) directly with SSVI formulas.

import { Fnv1a64 } from './treehash.js';

export interface BruteforceRowResult {
  rowId: number;
  nOk: number;
  nButterfly: number;
  nCalendar: number;
  gMinBf: number;
  butRuns: number;
  maxA1Err: number;
  nonFinite: number;
  boundsViol: number;
  digestHi: number;
  digestLo: number;
}

export function nunchiRowBruteforce(
  rowId: number,
  theta: number,
  phi: number,
  rho: number,
  gamma: number,
  nk: number,
  checkA1: boolean,
  hasher: Fnv1a64,
): BruteforceRowResult {
  const halfTheta = 0.5 * theta;
  const halfThetaPhi = halfTheta * phi;
  const oneMinusR2 = 1.0 - rho * rho;
  const halfThetaPhi2OneMinusR2 = halfThetaPhi * phi * oneMinusR2;
  const halfGammaPhi = 0.5 * gamma * phi;
  const invTheta = 1.0 / theta;
  const halfNk = 0.5 * nk;
  const nkMinus1 = nk - 1;

  let nOk = 0;
  let nBut = 0;
  let nCal = 0;
  let gMin = 1e300;
  let butRuns = 0;
  let inBut = 0;
  let maxA1Err = 0.0;
  let nonFinite = 0;
  let boundsViol = 0;

  if (checkA1) {
    for (let i = 0; i < nk; i++) {
      const k = (2 * i - nkMinus1) / halfNk;
      const z = phi * k;
      const zp = z + rho;
      const R = Math.sqrt(zp * zp + oneMinusR2);
      const invR = 1.0 / R;
      const w = halfTheta * (1.0 + rho * z + R);
      const ratio = rho + zp * invR;
      const w1 = halfThetaPhi * ratio;
      const w2 = halfThetaPhi2OneMinusR2 * (invR * invR * invR);
      const invW = 1.0 / w;
      const t1 = 1.0 - 0.5 * k * w1 * invW;
      const g = t1 * t1 - 0.25 * w1 * w1 * (invW + 0.25) + 0.5 * w2;
      const gGath = 1.0 - k * w1 * invW + 0.25 * (-0.25 - invW + k * k * invW * invW) * w1 * w1 + 0.5 * w2;
      const dth = w * invTheta - halfGammaPhi * k * ratio;

      const absG = g < 0.0 ? -g : g;
      const denomA1 = absG > 1.0 ? absG : 1.0;
      const diffA1 = gGath > g ? gGath - g : g - gGath;
      const relA1 = diffA1 / denomA1;
      if (relA1 > maxA1Err) maxA1Err = relA1;

      if (w <= 0.0) boundsViol++;
      if (g < gMin) gMin = g;
      if (dth <= 0.0) {
        nCal++;
        inBut = 0;
      } else if (g <= 0.0) {
        nBut++;
        if (inBut === 0) {
          butRuns++;
          inBut = 1;
        }
      } else {
        nOk++;
        inBut = 0;
      }
    }
  } else {
    for (let i = 0; i < nk; i++) {
      const k = (2 * i - nkMinus1) / halfNk;
      const z = phi * k;
      const zp = z + rho;
      const R = Math.sqrt(zp * zp + oneMinusR2);
      const invR = 1.0 / R;
      const w = halfTheta * (1.0 + rho * z + R);
      const ratio = rho + zp * invR;
      const w1 = halfThetaPhi * ratio;
      const w2 = halfThetaPhi2OneMinusR2 * (invR * invR * invR);
      const invW = 1.0 / w;
      const t1 = 1.0 - 0.5 * k * w1 * invW;
      const g = t1 * t1 - 0.25 * w1 * w1 * (invW + 0.25) + 0.5 * w2;
      const dth = w * invTheta - halfGammaPhi * k * ratio;

      if (w <= 0.0) boundsViol++;
      if (g < gMin) gMin = g;
      if (dth <= 0.0) {
        nCal++;
        inBut = 0;
      } else if (g <= 0.0) {
        nBut++;
        if (inBut === 0) {
          butRuns++;
          inBut = 1;
        }
      } else {
        nOk++;
        inBut = 0;
      }
    }
  }

  if (!Number.isFinite(gMin) || !Number.isFinite(maxA1Err)) nonFinite++;
  if (nOk + nBut + nCal !== nk) boundsViol++;

  hasher.reset();
  hasher.updateInt(rowId); hasher.updateByte(124);
  hasher.updateInt(nOk); hasher.updateByte(124);
  hasher.updateInt(nBut); hasher.updateByte(124);
  hasher.updateInt(nCal); hasher.updateByte(124);
  hasher.updateHexDouble(gMin); hasher.updateByte(124);
  hasher.updateInt(butRuns); hasher.updateByte(10);

  return {
    rowId,
    nOk,
    nButterfly: nBut,
    nCalendar: nCal,
    gMinBf: gMin,
    butRuns,
    maxA1Err,
    nonFinite,
    boundsViol,
    digestHi: hasher.hi,
    digestLo: hasher.lo,
  };
}
