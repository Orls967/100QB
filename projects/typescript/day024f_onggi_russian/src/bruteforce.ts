// Allocation-free monomorphic brute-force cell evaluator for day024f (Onggi).
// Evaluates h'(psi_i) = V'_ext(psi_i) - 1 and V_ext(psi_i) - psi_i across 10^8-cell windows
// (243,000,000,000 cells total across 2,430 subset rows in full mode).

import { RowClassifyResult } from './classify.js';
import { Xoshiro256PP, deriveStreamSeed } from './rng.js';
import { RussianSolution } from './russian.js';
import { ulpDouble } from './special.js';

export interface BruteforceRowResult {
  rowId: number;
  i0: number;
  winLen: number;
  windowContainsBStar: number; // 1 if b* inside grid and inside window, else 0
  nStopBf: number;
  nContBf: number;
  nStopClsWin: number;
  nContClsWin: number;
  diffStop: number;
  domViolations: number; // H2: V_ext(psi_i) < psi_i - 4*ulp(psi_i)
  fuzzyCount: number; // |V_ext(psi_i) - psi_i| <= 4*ulp(psi_i)
  fuzzyMisclass: number; // literal naive test (V_ext <= psi) != (h' >= 0)
  fuzzyMisclassLeft: number; // naive misclass strictly in continuation region (h' < 0 && V_ext <= psi)
  fuzzyPred: number;
  bStar: number;
  nBoundaryFixed: number;
  nonFiniteCount: number;
}

export function computeBruteforceWindowStart(
  rowId: number,
  seed: number,
  cls: RowClassifyResult,
  ny: number,
  winLen: number,
): number {
  if (winLen >= ny) return 0;
  const maxStart = ny - winLen;
  if (cls.boundaryOutsideGrid === 0) {
    const centered = cls.iBound - Math.floor(winLen / 2);
    return centered < 0 ? 0 : centered > maxStart ? maxStart : centered;
  }
  const [sHi, sLo] = deriveStreamSeed(seed, 0xbf00, rowId);
  const rng = new Xoshiro256PP(sHi, sLo);
  const u = rng.nextUniformOpen();
  const pos = Math.floor(u * (maxStart + 1));
  return pos < 0 ? 0 : pos > maxStart ? maxStart : pos;
}

// Monomorphic hot-loop: only primitive numbers, zero heap allocations, 2 Math.exp/cell outside tiny 1e-13 band.
export function onggiRowBruteforce(
  rowId: number,
  seed: number,
  sol: RussianSolution,
  cls: RowClassifyResult,
  ny: number,
  invScale: number,
  winLen: number,
): BruteforceRowResult {
  const i0 = computeBruteforceWindowStart(rowId, seed, cls, ny, winLen);
  const iEnd = i0 + winLen; // exclusive

  // Classifier counts restricted to window [i0, iEnd) via integer index arithmetic.
  let nStopClsWin: number;
  if (cls.iBound <= i0) nStopClsWin = winLen;
  else if (cls.iBound >= iEnd) nStopClsWin = 0;
  else nStopClsWin = iEnd - cls.iBound;
  const nContClsWin = winLen - nStopClsWin;
  const windowContainsBStar = cls.boundaryOutsideGrid === 0 && cls.iBound >= i0 && cls.iBound < iEnd ? 1 : 0;

  const yStar = sol.yStar;
  const gm1 = sol.gamma1 - 1.0;
  const u2 = sol.u2;
  const v1 = sol.v1;
  const v2 = sol.v2;
  const w1 = sol.w1;
  const w2 = sol.w2;

  let nStopBf = 0;
  let domViolations = 0;
  let fuzzyCount = 0;
  let fuzzyMisclass = 0;
  let fuzzyMisclassLeft = 0;
  let nonFiniteCount = 0;

  // Threshold for entering exact psi + ulpDouble evaluation (|V_ext/psi - 1| < 1e-13 >> 4*eps = 8.88e-16).
  const NEAR_BAND = 1e-13;

  for (let k = 0; k < winLen; k++) {
    const idx = i0 + k;
    const y = idx * invScale;
    const dy = y - yStar;
    const a2 = u2 * dy;
    if (a2 > 700.0) {
      // Far in stopping region (y >> y*): exp(u2*dy) -> +inf => h' = +inf >= 0 (berhenti), V_ext/psi = +inf > 1.
      nStopBf++;
      fuzzyMisclass++;
      continue;
    }
    const a1 = gm1 * dy;
    if (a1 > 700.0) {
      // Far in continuation region (y << y*): exp((g1-1)*dy) -> +inf => h' = -inf < 0 (lanjut), V_ext/psi = +inf > 1.
      continue;
    }
    const e1 = Math.exp(a1);
    const e2 = Math.exp(a2);
    const hp = w1 * e1 + w2 * e2 - 1.0;
    const vRatio = v1 * e1 + v2 * e2;
    const relDiff = vRatio - 1.0;

    if (!Number.isFinite(hp) || !Number.isFinite(vRatio)) {
      nonFiniteCount++;
      continue;
    }

    const isStop = hp >= 0.0;
    if (isStop) nStopBf++;

    if (relDiff > -NEAR_BAND && relDiff < NEAR_BAND) {
      // Exact psi and exact binary64 ulp(psi) inside the smooth-fit neighborhood.
      const psi = Math.exp(y);
      const vExt = psi * vRatio;
      const diff = vExt - psi;
      const fourUlp = 4.0 * ulpDouble(psi);
      if (diff < -fourUlp) domViolations++;
      if (diff >= -fourUlp && diff <= fourUlp) fuzzyCount++;
      const naiveStop = vExt <= psi;
      if (naiveStop !== isStop) {
        fuzzyMisclass++;
        if (!isStop) fuzzyMisclassLeft++;
      }
    } else {
      if (relDiff < 0.0) {
        // Cannot occur mathematically (V_ext >= psi everywhere); flag dominance violation if it ever does.
        domViolations++;
        if (!isStop) {
          fuzzyMisclass++;
          fuzzyMisclassLeft++;
        }
      } else {
        // vRatio > 1 + 1e-13 => vExt > psi strictly => naiveStop === false.
        if (isStop) {
          fuzzyMisclass++;
        }
      }
    }
  }

  const nContBf = winLen - nStopBf;
  return {
    rowId,
    i0,
    winLen,
    windowContainsBStar,
    nStopBf,
    nContBf,
    nStopClsWin,
    nContClsWin,
    diffStop: nStopBf - nStopClsWin,
    domViolations,
    fuzzyCount,
    fuzzyMisclass,
    fuzzyMisclassLeft,
    fuzzyPred: sol.fuzzyPred,
    bStar: sol.bStar,
    nBoundaryFixed: cls.nBoundaryFixed,
    nonFiniteCount,
  };
}
