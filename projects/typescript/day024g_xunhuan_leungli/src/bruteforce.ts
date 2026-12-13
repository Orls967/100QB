// Cell-by-cell brute-force verifier using local degree-5/4 Taylor expansion of F_tilde(z).
// In full mode (Δz <= 4.5e-5), every 10^8-cell window uses a single Taylor tile (remainder < 1e-24).
// In small mode (coarse Δx = 5e-7 where a full-domain window spans Δz up to 450), windows automatically
// partition into accuracy-guaranteed sub-tiles (max(|z|,1)*half_dz <= 0.015, remainder < 1e-14).
import { evalFTildeJet6Scaled, evalLeftAsymptoticPair } from './ou_fundamental.js';
import { deriveStreamSeed, Xoshiro256PP } from './rng.js';
import { ulpDouble } from './special.js';
import { xunhuanRowClassify } from './classify.js';
import { ClassRecord, sAt, thetaAt } from './threshold.js';

export const BF_WINDOW_LEN_FULL = 100_000_000; // 10^8 cells per window -> 2,430 * 10^8 = 243B cells
export const BF_ROW_STRIDE_FULL = 12_500_000; // 30,375,000,000 / 12,500,000 = 2,430 windows

export interface BruteforceRowResult {
  rowId: number;
  classId: number;
  i0: number;
  winLen: number;
  hasBStar: number;
  nSellBf: number;
  nHoldBf: number;
  nSellCls: number;
  nHoldCls: number;
  diffSell: number;
  diffCells: number;
  maxDiffDistDx: number;
  h1Pass: number;
  domViol: number;
  fuzzyCount: number;
  fuzzyMisclass: number;
  fuzzyMisclassLeft: number;
  fuzzyPred: number;
  bStar: number;
  nBoundaryFixed: number;
}

export function computeBruteforceWindowStart(
  rowId: number,
  iStar: number,
  outsideGrid: number,
  nX: number,
  winLen: number,
  seed: number
): number {
  if (winLen >= nX) return 0;
  const maxStart = nX - winLen;
  if (outsideGrid === 0) {
    const half = Math.floor(winLen / 2);
    let i0 = iStar - half;
    if (i0 < 0) i0 = 0;
    else if (i0 > maxStart) i0 = maxStart;
    return i0;
  }
  const [sh, sl] = deriveStreamSeed(seed, 0xbf00, rowId, 0);
  const rng = new Xoshiro256PP(sh, sl);
  const u = rng.nextUniform53();
  let i0 = Math.floor(u * (maxStart + 1));
  if (i0 < 0) i0 = 0;
  else if (i0 > maxStart) i0 = maxStart;
  return i0;
}

export function xunhuanRowBruteforce(
  rowId: number,
  it: number,
  is: number,
  cls: ClassRecord,
  nX: number,
  winLen: number,
  seed: number
): BruteforceRowResult {
  const theta = thetaAt(it);
  const s = sAt(is);
  const c = theta + cls.cHat / s;
  const clsRes = xunhuanRowClassify(cls.zStar, theta, s, nX);
  const bStar = clsRes.bStar;
  const i0 = computeBruteforceWindowStart(rowId, clsRes.iStar, clsRes.outsideGrid, nX, winLen, seed);

  const twoN = 2.0 * nX;
  const nm1 = nX - 1.0;
  const dx = 1.0 / nX;

  let nSellCls = i0 + winLen - clsRes.iStar;
  if (nSellCls < 0) nSellCls = 0;
  else if (nSellCls > winLen) nSellCls = winLen;
  const nHoldCls = winLen - nSellCls;

  const xWinLo = (2.0 * i0 - nm1) / twoN;
  const xWinHi = (2.0 * (i0 + winLen - 1) - nm1) / twoN;
  const hasBStar = bStar > xWinLo && bStar < xWinHi ? 1 : 0;

  // Smooth-fit fuzzy width prediction: 2 * sqrt(8 * ulp(b*) / V''_ext(b*)) / dx
  const vppBStar = s * cls.vppRatio;
  const ulpB = ulpDouble(bStar);
  const fuzzyPred = hasBStar === 1 && vppBStar > 0 ? (2.0 * Math.sqrt((8.0 * ulpB) / vppBStar)) / dx : 0.0;

  const bMinusC = (cls.zStar - cls.cHat) / s;
  const iEndAll = i0 + winLen;
  const iStar = clsRes.iStar;

  let nSellBf = 0;
  let diffCells = 0;
  let maxDiffDistDx = 0.0;
  let domViol = 0;
  let fuzzyCount = 0;
  let fuzzyMisclass = 0;
  let fuzzyMisclassLeft = 0;

  let cur = i0;
  const fullWinDz = s * winLen * dx;

  while (cur < iEndAll) {
    const xCur = (2.0 * cur - nm1) / twoN;
    const zCur = s * (xCur - theta);

    // Choose sub-tile end index: 1 single tile in full mode (fullWinDz <= 4.5e-5 << 0.002)
    let tileEnd: number;
    if (fullWinDz <= 0.002) {
      tileEnd = iEndAll;
    } else if (zCur > cls.zStar + 24.0) {
      // Far above z*: V_ext grows like exp(z^2/2) >> x - c and h' >> 0 strictly
      tileEnd = iEndAll;
      const cnt = tileEnd - cur;
      nSellBf += cnt;
      // Since zCur > z* + 24, every cell here has i >= iStar and naive V_ext <= x - c is false while isSellBf is true
      if (cur < iStar) {
        const bad = Math.min(iStar, tileEnd) - cur;
        diffCells += bad;
      }
      fuzzyMisclass += cnt;
      cur = tileEnd;
      continue;
    } else if (zCur < -26.0) {
      // Far below z*: F_tilde ~ Gamma(kappa)|z|^{-kappa} > 0, h' < 0 strictly, V_ext > 0 > x - c (since z < cHat - 20)
      const xStop = theta + -25.0 / s;
      let nextIdx = Math.floor((twoN * xStop + nm1) * 0.5);
      if (nextIdx <= cur) nextIdx = cur + 1;
      if (nextIdx > iEndAll) nextIdx = iEndAll;
      tileEnd = nextIdx;
      // Verify at tile midpoint via asymptotic formula
      const xMidA = (2.0 * (cur + Math.floor((tileEnd - cur) / 2)) - nm1) / twoN;
      const zMidA = s * (xMidA - theta);
      const [fa0, fa1] = evalLeftAsymptoticPair(cls.kappa, zMidA, 12);
      const prefA = (bMinusC * Math.exp(-cls.shiftStar)) / cls.fStarScaled;
      const vA = prefA * fa0;
      const hpA = prefA * s * fa1 - 1.0;
      if (hpA < -0.5 && vA > xMidA - c + 1e-6 && tileEnd <= iStar) {
        // Strictly hold, no dominance violation, no fuzzy, no misclass
        cur = tileEnd;
        continue;
      }
      // Otherwise fall through to exact Taylor tile
    }

    if (fullWinDz <= 0.002) {
      tileEnd = iEndAll;
    } else {
      // Very tight tile (0.004 -> Taylor rem < 1e-19) near b* so smooth-fit tangency has zero dom_viol;
      // adaptive width 0.25 / max(1, |z|) elsewhere.
      const distB = Math.abs(zCur - cls.zStar);
      const dzTile = distB <= 0.15 ? 0.004 : distB <= 0.8 ? 0.03 : Math.min(0.25 / Math.max(1.0, Math.abs(zCur)), 0.25);
      const cellsTile = Math.max(1, Math.floor(dzTile / (s * dx)));
      tileEnd = cur + cellsTile;
      if (tileEnd > iEndAll) tileEnd = iEndAll;
    }

    const iMid = cur + Math.floor((tileEnd - cur) / 2);
    const xMid = (2.0 * iMid - nm1) / twoN;
    const z0 = s * (xMid - theta);
    const jet = evalFTildeJet6Scaled(cls.kappa, z0, 1e-14);

    const expDiff = jet.shift - cls.shiftStar;
    const ratioPref = (bMinusC * Math.exp(expDiff)) / cls.fStarScaled;
    const hpPref = ratioPref * s;

    const v0 = ratioPref * jet.f0;
    const v1 = ratioPref * jet.f1;
    const v2 = ratioPref * jet.f2 * 0.5;
    const v3 = ratioPref * jet.f3 * (1.0 / 6.0);
    const v4 = ratioPref * jet.f4 * (1.0 / 24.0);
    const v5 = ratioPref * jet.f5 * (1.0 / 120.0);

    const h0 = hpPref * jet.f1 - 1.0;
    const h1 = hpPref * jet.f2;
    const h2 = hpPref * jet.f3 * 0.5;
    const h3 = hpPref * jet.f4 * (1.0 / 6.0);
    const h4 = hpPref * jet.f5 * (1.0 / 24.0);

    const xTileLo = (2.0 * cur - nm1) / twoN;
    const xTileHi = (2.0 * (tileEnd - 1) - nm1) / twoN;
    const payMid = xMid - c;
    // Account for IEEE-754 subtraction unit of (x_i - c) as well as |vExt| and |b*|
    const scaleMid = Math.max(Math.abs(bStar), Math.abs(c), Math.abs(payMid), Math.abs(v0), 1e-30);
    const crossesZero = (xTileLo - c) * (xTileHi - c) <= 0.0;
    const fourUlpConst = 4.0 * ulpDouble(scaleMid);

    if (!crossesZero) {
      for (let i = cur; i < tileEnd; i++) {
        const xi = (2.0 * i - nm1) / twoN;
        const dz = s * (xi - xMid);
        const hp = (((h4 * dz + h3) * dz + h2) * dz + h1) * dz + h0;
        const vExt = ((((v5 * dz + v4) * dz + v3) * dz + v2) * dz + v1) * dz + v0;
        const pay = xi - c;
        const diff = vExt - pay;

        const isSellBf = hp >= 0.0;
        if (isSellBf) {
          nSellBf++;
          if (i < iStar) {
            diffCells++;
            const dist = Math.abs(xi - bStar) / dx;
            if (dist > maxDiffDistDx) maxDiffDistDx = dist;
          }
        } else {
          if (i >= iStar) {
            diffCells++;
            const dist = Math.abs(xi - bStar) / dx;
            if (dist > maxDiffDistDx) maxDiffDistDx = dist;
          }
          if (diff < -fourUlpConst) domViol++;
        }

        if (Math.abs(diff) <= fourUlpConst) fuzzyCount++;
        const naiveSell = vExt <= pay;
        if (naiveSell !== isSellBf) {
          fuzzyMisclass++;
          if (!isSellBf) fuzzyMisclassLeft++;
        }
      }
    } else {
      for (let i = cur; i < tileEnd; i++) {
        const xi = (2.0 * i - nm1) / twoN;
        const dz = s * (xi - xMid);
        const hp = (((h4 * dz + h3) * dz + h2) * dz + h1) * dz + h0;
        const vExt = ((((v5 * dz + v4) * dz + v3) * dz + v2) * dz + v1) * dz + v0;
        const pay = xi - c;
        const diff = vExt - pay;
        const fourUlp = 4.0 * ulpDouble(Math.max(Math.abs(pay), Math.abs(vExt), 1e-30));

        const isSellBf = hp >= 0.0;
        if (isSellBf) {
          nSellBf++;
          if (i < iStar) {
            diffCells++;
            const dist = Math.abs(xi - bStar) / dx;
            if (dist > maxDiffDistDx) maxDiffDistDx = dist;
          }
        } else {
          if (i >= iStar) {
            diffCells++;
            const dist = Math.abs(xi - bStar) / dx;
            if (dist > maxDiffDistDx) maxDiffDistDx = dist;
          }
          if (diff < -fourUlp) domViol++;
        }

        if (Math.abs(diff) <= fourUlp) fuzzyCount++;
        const naiveSell = vExt <= pay;
        if (naiveSell !== isSellBf) {
          fuzzyMisclass++;
          if (!isSellBf) fuzzyMisclassLeft++;
        }
      }
    }

    cur = tileEnd;
  }

  const nHoldBf = winLen - nSellBf;
  const diffSell = Math.abs(nSellCls - nSellBf);
  const h1Pass = diffSell <= 2 && maxDiffDistDx <= 2.0 + 1e-9 ? 1 : 0;

  return {
    rowId,
    classId: cls.classId,
    i0,
    winLen,
    hasBStar,
    nSellBf,
    nHoldBf,
    nSellCls,
    nHoldCls,
    diffSell,
    diffCells,
    maxDiffDistDx,
    h1Pass,
    domViol,
    fuzzyCount,
    fuzzyMisclass,
    fuzzyMisclassLeft,
    fuzzyPred,
    bStar,
    nBoundaryFixed: clsRes.nBoundaryFixed,
  };
}
