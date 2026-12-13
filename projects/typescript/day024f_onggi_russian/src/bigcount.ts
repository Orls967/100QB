// Arbitrary-precision integer accounting above 2^64 (TS-06, Anchor A8).
// Provides BigInt accumulators (outside hot loops) and an independent decimal-string
// adder to verify BigInt arithmetic across 10,000 random >2^64 sums.

import { Xoshiro256PP, deriveStreamSeed } from './rng.js';

export const FULL_CELLS_EXPECTED = 607_500_000_000_000_000_000n;
export const FULL_CELLS_EXPECTED_STR = '607500000000000000000';
export const FULL_NY = 5_000_000_000_000;
export const FULL_NY_BIG = 5_000_000_000_000n;
export const SMALL_NY = 5_000_000;
export const SMALL_NY_BIG = 5_000_000n;

// Independent base-10 string addition for non-negative decimal integer strings.
export function addDecimalStrings(a: string, b: string): string {
  let i = a.length - 1;
  let j = b.length - 1;
  let carry = 0;
  const digits: number[] = [];
  while (i >= 0 || j >= 0 || carry > 0) {
    const da = i >= 0 ? a.charCodeAt(i--) - 48 : 0;
    const db = j >= 0 ? b.charCodeAt(j--) - 48 : 0;
    const sum = da + db + carry;
    digits.push(sum % 10);
    carry = Math.floor(sum / 10);
  }
  digits.reverse();
  let start = 0;
  while (start < digits.length - 1 && digits[start] === 0) start++;
  return digits.slice(start).join('');
}

// Verify BigInt accumulation against independent decimal-string arithmetic on 10,000 >2^64 sums.
export function verifyBigIntVsDecimalStrings(seed: number, trials = 10000): {
  mismatches: number;
  maxDigitsTested: number;
  floatLossDetected: boolean;
} {
  const [sHi, sLo] = deriveStreamSeed(seed, 0xa800, trials);
  const rng = new Xoshiro256PP(sHi, sLo);
  const pair = new Uint32Array(2);

  let bigAcc = 0n;
  let strAcc = '0';
  let mismatches = 0;
  let maxDigits = 0;

  for (let t = 0; t < trials; t++) {
    // Construct a 72-bit integer (above 2^64) from three 24-bit limbs.
    rng.nextU64Pair(pair, 0);
    const l0 = pair[0] & 0xffffff;
    const l1 = pair[1] & 0xffffff;
    rng.nextU64Pair(pair, 0);
    const l2 = (pair[0] & 0xffffff) + 0x100000; // guarantee > 2^68
    const termBig = (BigInt(l2) << 48n) + (BigInt(l1) << 24n) + BigInt(l0);
    const termStr = termBig.toString(10);

    bigAcc += termBig;
    strAcc = addDecimalStrings(strAcc, termStr);

    if (bigAcc.toString(10) !== strAcc) {
      mismatches++;
    }
    if (strAcc.length > maxDigits) maxDigits = strAcc.length;
  }

  // Demonstrate directly that IEEE-754 number loses integer precision at 6.075e20 (and > 2^53).
  let fAcc = 0;
  let bAcc = 0n;
  const chunk = 5_000_000_000_000; // 5e12 per row
  const oddOffset = 1;
  // Add 2000 chunks of (5e12 + 1) => exact 10^16 + 2000 > Number.MAX_SAFE_INTEGER (9.007e15)
  for (let i = 0; i < 2000; i++) {
    fAcc += chunk + oddOffset;
    bAcc += BigInt(chunk + oddOffset);
  }
  const floatLossDetected = BigInt(Math.trunc(fAcc)) !== bAcc;

  return { mismatches, maxDigitsTested: maxDigits, floatLossDetected };
}
