// Exact per-row classifier (xunhuanRowClassify) and ultra-fast zero-alloc block-range processor
// streaming 16-byte binary records (n_sell uint64 BE + b* float64 BE) directly to FNV-1a 64-bit.
import { FULL_NS, FULL_NT, FULL_NC, kappaAt, sAt, thetaAt } from './threshold.js';

export interface RowClassifyResult {
  bStar: number;
  iStar: number;
  nSell: number;
  nHold: number;
  nBoundaryFixed: number;
  outsideGrid: number; // 1 if b* not in (x_0, x_{N-1}), else 0
}

export function xunhuanRowClassify(zStar: number, theta: number, s: number, nX: number): RowClassifyResult {
  const bStarRaw = theta + zStar / s;
  const bStar = bStarRaw === 0 ? 0.0 : bStarRaw;
  const twoN = 2.0 * nX;
  const nm1 = nX - 1.0;
  const x0 = -nm1 / twoN;
  const xLast = nm1 / twoN;
  const dx = 1.0 / nX;

  let iStar: number;
  let nBoundaryFixed = 0;

  if (bStar <= x0 - 4.0 * dx) {
    iStar = 0;
  } else if (bStar > xLast + 4.0 * dx) {
    iStar = nX;
  } else {
    let iEst = Math.ceil((twoN * bStar + nm1) * 0.5);
    if (iEst < 0) iEst = 0;
    else if (iEst > nX) iEst = nX;

    const kLo = iEst > 3 ? iEst - 3 : 0;
    const kHi = iEst + 3 < nX ? iEst + 3 : nX - 1;
    let iTrue = iEst;
    for (let k = kLo; k <= kHi; k++) {
      const xk = (2.0 * k - nm1) / twoN;
      if (xk >= bStar) {
        if (k < iTrue) iTrue = k;
      } else {
        if (k + 1 > iTrue) iTrue = k + 1;
      }
    }
    if (iTrue !== iEst) {
      nBoundaryFixed = Math.abs(iTrue - iEst);
    }
    iStar = iTrue;
  }

  const nSell = nX - iStar;
  const nHold = iStar;
  const outsideGrid = bStar <= x0 || bStar >= xLast ? 1 : 0;
  return { bStar, iStar, nSell, nHold, nBoundaryFixed, outsideGrid };
}

export interface SampleRowRecord {
  rowId: number;
  ik: number;
  ic: number;
  it: number;
  is: number;
  kappa: number;
  cHat: number;
  theta: number;
  s: number;
  zStar: number;
  bStar: number;
  nSell: number;
  nHold: number;
  nBoundaryFixed: number;
  outsideGrid: number;
}

export interface ClassChunkSummary {
  classId: number;
  ik: number;
  ic: number;
  // Exact (hi32, lo32) accumulated across all 1,500*900 rows of this class
  classSellHi: number;
  classSellLo: number;
  classHoldHi: number;
  classHoldLo: number;
  outsideRows: number;
  boundaryFixedTotal: number;
  nonFiniteCount: number;
  badPhysCount: number;
  h8BlocksChecked: number;
  h8BlocksPass: number;
  h9Checked: number;
  h9Mismatch: number;
  samples: SampleRowRecord[];
}

const IS_LITTLE_ENDIAN = (() => {
  const b = new ArrayBuffer(4);
  new Uint32Array(b)[0] = 0x01020304;
  return new Uint8Array(b)[0] === 0x04;
})();

const f64Scratch = new Float64Array(1);
const u32Scratch = new Uint32Array(f64Scratch.buffer);

const TWO32 = 4294967296.0;
const SAMPLE_STRIDE_FULL = 1_518_750; // 30,375,000,000 / 20,000 = 1,518,750 exact

// Monomorphic zero-allocation processor for a single (ik, ic) class across all theta blocks & s rows.
// Writes block digests directly into shared blockDigests (2 Uint32 per blockId) and adds exact
// (hi32, lo32) sell/hold sums into per-s worker-local Float64Arrays for (ik, is) atlas aggregation.
export function processSingleClassBlocks(
  classId: number,
  ik: number,
  ic: number,
  zStar: number,
  thetaIndices: Int32Array,
  sIndices: Int32Array,
  nX: number,
  fullMode: boolean,
  blockDigests: Uint32Array,
  blockOffsetMap: Int32Array | null, // null in full mode (uses blockId directly); dense index in small mode
  sSellHi: Float64Array,
  sSellLo: Float64Array,
  sOutCnt: Float64Array
): ClassChunkSummary {
  const nT = thetaIndices.length;
  const nS = sIndices.length;
  const twoN = 2.0 * nX;
  const nm1 = nX - 1.0;
  const dx = 1.0 / nX;
  const x0 = -nm1 / twoN;
  const xLast = nm1 / twoN;
  const x0Guard = x0 - 4.0 * dx;
  const xLastGuard = xLast + 4.0 * dx;
  const kappa = kappaAt(ik);
  const cHat = (ic - 75) / 25.0;
  const zSign = zStar > 0.0 ? 1 : zStar < 0.0 ? -1 : 0;
  const hiWordIdx = IS_LITTLE_ENDIAN ? 1 : 0;
  const loWordIdx = IS_LITTLE_ENDIAN ? 0 : 1;

  let classSellHi = 0.0;
  let classSellLo = 0.0;
  let classHoldHi = 0.0;
  let classHoldLo = 0.0;
  let outsideRows = 0;
  let boundaryFixedTotal = 0;
  let nonFiniteCount = 0;
  let badPhysCount = 0;
  let h8BlocksChecked = 0;
  let h8BlocksPass = 0;
  let h9Checked = 0;
  let h9Mismatch = 0;
  const samples: SampleRowRecord[] = [];

  // Precompute s values for this loop (alloc-free if hoisted, tiny length <= 900)
  const sVals = new Float64Array(nS);
  for (let j = 0; j < nS; j++) {
    sVals[j] = sAt(sIndices[j]);
  }

  for (let ti = 0; ti < nT; ti++) {
    const it = thetaIndices[ti];
    const theta = thetaAt(it);
    const blockId = classId * FULL_NT + it;
    const rowBase = blockId * FULL_NS;

    // FNV-1a 64-bit state kept in signed Int32 registers for pure integer TurboFan codegen
    let hHi = 0xcbf29ce4 | 0;
    let hLo = 0x84222325 | 0;

    let hasPrevInside = false;
    let prevNSellInside = 0;
    let h8Ok = true;

    for (let si = 0; si < nS; si++) {
      const is = sIndices[si];
      const s = sVals[si];
      let bStar = theta + zStar / s;
      if (bStar === 0) bStar = 0.0;

      let iStar: number;
      let bFix = 0;

      if (bStar <= x0Guard) {
        iStar = 0;
      } else if (bStar > xLastGuard) {
        iStar = nX;
      } else {
        let iEst = Math.ceil((twoN * bStar + nm1) * 0.5);
        if (iEst < 0) iEst = 0;
        else if (iEst > nX) iEst = nX;

        const kLo = iEst > 3 ? iEst - 3 : 0;
        const kHi = iEst + 3 < nX ? iEst + 3 : nX - 1;
        let iTrue = iEst;
        for (let k = kLo; k <= kHi; k++) {
          const xk = (2.0 * k - nm1) / twoN;
          if (xk >= bStar) {
            if (k < iTrue) iTrue = k;
          } else {
            if (k + 1 > iTrue) iTrue = k + 1;
          }
        }
        if (iTrue !== iEst) {
          bFix = iTrue > iEst ? iTrue - iEst : iEst - iTrue;
          boundaryFixedTotal += bFix;
        }
        iStar = iTrue;
      }

      const nSell = nX - iStar;
      const nHold = iStar;
      const outside = bStar <= x0 || bStar >= xLast ? 1 : 0;
      if (outside === 1) {
        outsideRows++;
        sOutCnt[si] += 1;
      } else {
        // H8: placement consistency (n_sell monotone in s with direction sign(z*), excluding outside-grid rows)
        if (hasPrevInside) {
          if (zSign > 0 && nSell < prevNSellInside) h8Ok = false;
          else if (zSign < 0 && nSell > prevNSellInside) h8Ok = false;
        }
        hasPrevInside = true;
        prevNSellInside = nSell;
      }

      if (!Number.isFinite(bStar)) nonFiniteCount++;
      if (nSell + nHold !== nX) badPhysCount++;

      const nSellHi = Math.floor(nSell / TWO32);
      const nSellLo = nSell - nSellHi * TWO32;
      const nHoldHi = Math.floor(nHold / TWO32);
      const nHoldLo = nHold - nHoldHi * TWO32;

      classSellHi += nSellHi;
      classSellLo += nSellLo;
      classHoldHi += nHoldHi;
      classHoldLo += nHoldLo;

      sSellHi[si] += nSellHi;
      sSellLo[si] += nSellLo;

      // 16-byte binary record: n_sell (uint64 BE: nSellHi, nSellLo) + IEEE-754 b* (float64 BE)
      f64Scratch[0] = bStar;
      const w0 = nSellHi | 0;
      const w1 = nSellLo | 0;
      const w2 = u32Scratch[hiWordIdx] | 0;
      const w3 = u32Scratch[loWordIdx] | 0;

      // Unrolled 16-byte exact FNV-1a 64-bit update (pure 32-bit integer registers)
      // Word 0 (bytes 0..3)
      {
        let p0: number; let p1: number; let nLo: number;
        hLo = hLo ^ ((w0 >>> 24) & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        hLo = hLo ^ ((w0 >>> 16) & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        hLo = hLo ^ ((w0 >>> 8) & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        hLo = hLo ^ (w0 & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        // Word 1 (bytes 4..7)
        hLo = hLo ^ ((w1 >>> 24) & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        hLo = hLo ^ ((w1 >>> 16) & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        hLo = hLo ^ ((w1 >>> 8) & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        hLo = hLo ^ (w1 & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        // Word 2 (bytes 8..11)
        hLo = hLo ^ ((w2 >>> 24) & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        hLo = hLo ^ ((w2 >>> 16) & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        hLo = hLo ^ ((w2 >>> 8) & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        hLo = hLo ^ (w2 & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        // Word 3 (bytes 12..15)
        hLo = hLo ^ ((w3 >>> 24) & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        hLo = hLo ^ ((w3 >>> 16) & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        hLo = hLo ^ ((w3 >>> 8) & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;

        hLo = hLo ^ (w3 & 0xff);
        p0 = (hLo & 0xffff) * 0x1b3; p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0; hLo = nLo;
      }

      // H9 placebo PLB_TIMESCALE: row_id % 1000 === 0 in full mode, or every row in small mode.
      // Compare standard physical realization (mu=1, sigma^2=2/s^2, r=kappa) against power-of-two
      // rescaled realization (mu=2, sigma^2=4/s^2, r=2*kappa): bit-identical kappa, s, b*, n_sell.
      const rowId = rowBase + is;
      if (!fullMode || rowId % 1000 === 0) {
        h9Checked++;
        const mu1 = 1.0;
        const sigma2_1 = 2.0 / (s * s);
        const r1 = kappa;
        const kappa1 = r1 / mu1;
        const s1 = Math.sqrt((2.0 * mu1) / sigma2_1);
        const cls1 = xunhuanRowClassify(zStar, theta, s1, nX);

        const mu2 = 2.0;
        const sigma2_2 = 4.0 / (s * s);
        const r2 = 2.0 * kappa;
        const kappa2 = r2 / mu2;
        const s2 = Math.sqrt((2.0 * mu2) / sigma2_2);
        const cls2 = xunhuanRowClassify(zStar, theta, s2, nX);
        if (kappa2 !== kappa1 || s2 !== s1 || cls2.bStar !== cls1.bStar || cls2.nSell !== cls1.nSell) {
          h9Mismatch++;
        }
      }

      // Deterministic row sample: every 1,518,750th row in full mode (20,000 rows), or all in small mode
      if (!fullMode || rowId % SAMPLE_STRIDE_FULL === 0) {
        samples.push({
          rowId,
          ik,
          ic,
          it,
          is,
          kappa,
          cHat,
          theta,
          s,
          zStar,
          bStar,
          nSell,
          nHold,
          nBoundaryFixed: bFix,
          outsideGrid: outside,
        });
      }
    }

    h8BlocksChecked++;
    if (h8Ok) h8BlocksPass++;

    const outSlot = blockOffsetMap === null ? blockId : blockOffsetMap[ti];
    blockDigests[outSlot * 2] = hHi >>> 0;
    blockDigests[outSlot * 2 + 1] = hLo >>> 0;
  }

  return {
    classId,
    ik,
    ic,
    classSellHi,
    classSellLo,
    classHoldHi,
    classHoldLo,
    outsideRows,
    boundaryFixedTotal,
    nonFiniteCount,
    badPhysCount,
    h8BlocksChecked,
    h8BlocksPass,
    h9Checked,
    h9Mismatch,
    samples,
  };
}

// Compute single block digest independently for A9 PLB_ORDER verification.
export function computeSingleBlockDigest(
  zStar: number,
  it: number,
  sIndices: Int32Array,
  nX: number
): [number, number] {
  const theta = thetaAt(it);
  const twoN = 2.0 * nX;
  const nm1 = nX - 1.0;
  const dx = 1.0 / nX;
  const x0 = -nm1 / twoN;
  const xLast = nm1 / twoN;
  const x0Guard = x0 - 4.0 * dx;
  const xLastGuard = xLast + 4.0 * dx;
  const hiWordIdx = IS_LITTLE_ENDIAN ? 1 : 0;
  const loWordIdx = IS_LITTLE_ENDIAN ? 0 : 1;

  let hHi = 0xcbf29ce4 | 0;
  let hLo = 0x84222325 | 0;

  for (let si = 0; si < sIndices.length; si++) {
    const s = sAt(sIndices[si]);
    let bStar = theta + zStar / s;
    if (bStar === 0) bStar = 0.0;

    let iStar: number;
    if (bStar <= x0Guard) {
      iStar = 0;
    } else if (bStar > xLastGuard) {
      iStar = nX;
    } else {
      let iEst = Math.ceil((twoN * bStar + nm1) * 0.5);
      if (iEst < 0) iEst = 0;
      else if (iEst > nX) iEst = nX;
      const kLo = iEst > 3 ? iEst - 3 : 0;
      const kHi = iEst + 3 < nX ? iEst + 3 : nX - 1;
      let iTrue = iEst;
      for (let k = kLo; k <= kHi; k++) {
        const xk = (2.0 * k - nm1) / twoN;
        if (xk >= bStar) {
          if (k < iTrue) iTrue = k;
        } else {
          if (k + 1 > iTrue) iTrue = k + 1;
        }
      }
      iStar = iTrue;
    }
    const nSell = nX - iStar;
    const nSellHi = Math.floor(nSell / TWO32);
    const nSellLo = nSell - nSellHi * TWO32;

    f64Scratch[0] = bStar;
    const words = [nSellHi | 0, nSellLo | 0, u32Scratch[hiWordIdx] | 0, u32Scratch[loWordIdx] | 0];
    for (let wi = 0; wi < 4; wi++) {
      const w = words[wi];
      for (let shift = 24; shift >= 0; shift -= 8) {
        hLo = hLo ^ ((w >>> shift) & 0xff);
        const p0 = (hLo & 0xffff) * 0x1b3;
        const p1 = (hLo >>> 16) * 0x1b3 + (p0 >>> 16);
        const nLo = ((p1 << 16) | (p0 & 0xffff)) | 0;
        hHi = (Math.imul(hHi, 0x1b3) + (p1 >>> 16) + (hLo << 8)) | 0;
        hLo = nLo;
      }
    }
  }
  return [hHi >>> 0, hLo >>> 0];
}

void FULL_NC;
