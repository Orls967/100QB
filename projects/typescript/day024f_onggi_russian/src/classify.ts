// Exact row classification for day024f (Onggi) using closed-form b*,
// integer index counting, +/-3 direct boundary verification, H8 global optimality,
// and canonical FNV-1a row hashing (full & PLB_REPARAM).

import { RussianSolution, Y_MAX, evalHPrimeAtY, evalPolicyValueAt1 } from './russian.js';
import { Fnv1a64 } from './treehash.js';

export interface RowClassifyResult {
  iBound: number; // smallest index i in [0, ny] with h'(e^{y_i}) >= 0
  nStop: number; // ny - iBound
  nCont: number; // iBound
  nBoundaryFixed: number;
  boundaryOutsideGrid: number; // 1 if b* > e^5 else 0
}

// Exact classification over y_i = i * invScale, i = 0 .. ny - 1 (where ny * invScale = 5).
export function onggiRowClassify(sol: RussianSolution, ny: number, invScale: number): RowClassifyResult {
  const outside = sol.yStar > Y_MAX ? 1 : 0;
  let iBound: number;
  if (outside === 1) {
    iBound = ny;
  } else {
    const scale = 1.0 / invScale; // 1e12 in full mode, 1e6 in mini mode
    const rawIdx = Math.ceil(sol.yStar * scale);
    iBound = rawIdx < 0 ? 0 : rawIdx > ny ? ny : rawIdx;
  }

  let fixed = 0;
  // Direct evaluation of h'(e^{y_i}) on +-3 indices around iBound (identical formula to bruteforce).
  if (iBound <= ny) {
    // Check indices to the left of iBound (should be h' < 0)
    const leftStart = Math.max(0, iBound - 3);
    let newBound = iBound;
    for (let idx = iBound - 1; idx >= leftStart; idx--) {
      if (evalHPrimeAtY(sol, idx * invScale) >= 0.0) {
        newBound = idx;
        fixed++;
      } else {
        break;
      }
    }
    if (newBound === iBound) {
      // Check indices at/to the right of iBound (should be h' >= 0)
      const rightEnd = Math.min(ny - 1, iBound + 3);
      for (let idx = iBound; idx <= rightEnd; idx++) {
        if (evalHPrimeAtY(sol, idx * invScale) < 0.0) {
          newBound = idx + 1;
          fixed++;
        } else {
          break;
        }
      }
    }
    iBound = newBound;
  }

  const nStop = ny - iBound;
  const nCont = iBound;
  return {
    iBound,
    nStop,
    nCont,
    nBoundaryFixed: fixed,
    boundaryOutsideGrid: outside,
  };
}

// H8 global optimality check on 31 thresholds b = b* * exp(0.02 * j), j = -15..15.
// Uses recurrence on exp((g-1)*0.02) for zero-allocation O(1) per threshold.
export function checkH8GlobalOptimality(sol: RussianSolution): number {
  if (!Number.isFinite(sol.bStar)) return 0;
  const { gamma1, gamma2, u2, yStar, vAt1 } = sol;
  const limit = vAt1 * (1.0 + 1e-13);
  const gDiff = gamma2 - gamma1;
  const gm1 = gamma1 - 1.0;

  let violations = 0;
  for (let j = -15; j <= 15; j++) {
    const y = yStar + 0.02 * j;
    let vb: number;
    if (y <= 0.0) {
      vb = 1.0;
    } else {
      const arg2 = u2 * y;
      if (arg2 > 700.0) {
        vb = 0.0;
      } else {
        const denom = gamma2 * Math.exp(gm1 * y) + (-gamma1) * Math.exp(arg2);
        vb = gDiff / denom;
      }
    }
    if (vb > limit) violations++;
  }
  return violations;
}

// Exact reference check using evalPolicyValueAt1 (used in selftest).
export function checkH8GlobalOptimalityDirect(sol: RussianSolution): number {
  const limit = sol.vAt1 * (1.0 + 1e-13);
  let violations = 0;
  for (let j = -15; j <= 15; j++) {
    const vb = evalPolicyValueAt1(sol.gamma1, sol.gamma2, sol.u2, sol.yStar + 0.02 * j);
    if (vb > limit) violations++;
  }
  return violations;
}

// Canonical FNV-1a 64-bit hash of a Layer A row (SPEC Section 4).
export function hashLayerARow(
  h: Fnv1a64,
  rowId: number,
  sol: RussianSolution,
  cls: RowClassifyResult,
): void {
  h.reset();
  h.updateIntDecimal(rowId);
  h.updateByte(124); // '|'
  h.updateDoubleHex(sol.gamma1);
  h.updateByte(124);
  h.updateDoubleHex(sol.gamma2);
  h.updateByte(124);
  h.updateDoubleHex(sol.bStar);
  h.updateByte(124);
  h.updateIntDecimal(cls.nStop);
  h.updateByte(124);
  h.updateIntDecimal(cls.nBoundaryFixed);
  h.updateByte(124);
  h.updateIntDecimal(cls.boundaryOutsideGrid);
}

// Canonical FNV-1a 64-bit hash WITHOUT row_id for PLB_REPARAM (H9).
export function hashReparamRecord(
  h: Fnv1a64,
  sol: RussianSolution,
  cls: RowClassifyResult,
): void {
  h.reset();
  h.updateDoubleHex(sol.gamma1);
  h.updateByte(124);
  h.updateDoubleHex(sol.gamma2);
  h.updateByte(124);
  h.updateDoubleHex(sol.bStar);
  h.updateByte(124);
  h.updateIntDecimal(cls.nStop);
  h.updateByte(124);
  h.updateIntDecimal(cls.nBoundaryFixed);
  h.updateByte(124);
  h.updateIntDecimal(cls.boundaryOutsideGrid);
}
