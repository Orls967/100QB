// BigInt accumulation constants & independent decimal string addition checker (A8, TS-06).
import { Xoshiro256PP, deriveStreamSeed } from './rng.js';

export const FULL_N_X = 1_000_000_000_000_000; // 10^15
export const FULL_N_X_BIG = 1_000_000_000_000_000n;
export const SMALL_N_X = 2_000_000; // 2 * 10^6
export const SMALL_N_X_BIG = 2_000_000n;

export const FULL_ROWS_EXPECTED = 30_375_000_000;
export const FULL_CELLS_EXPECTED = 30_375_000_000_000_000_000_000_000n;
export const FULL_CELLS_EXPECTED_STR = '30375000000000000000000000';

export const FULL_BF_CELLS_EXPECTED = 243_000_000_000;
export const FULL_BF_CELLS_EXPECTED_STR = '243000000000';

export function addDecimalStrings(a: string, b: string): string {
  let i = a.length - 1;
  let j = b.length - 1;
  let carry = 0;
  const out: number[] = [];
  while (i >= 0 || j >= 0 || carry > 0) {
    const da = i >= 0 ? a.charCodeAt(i) - 48 : 0;
    const db = j >= 0 ? b.charCodeAt(j) - 48 : 0;
    const s = da + db + carry;
    out.push(s % 10);
    carry = s >= 10 ? 1 : 0;
    i--;
    j--;
  }
  let res = '';
  for (let k = out.length - 1; k >= 0; k--) res += String(out[k]);
  return res.replace(/^0+(?=\d)/, '');
}

export function verifyBigIntVsDecimalStrings(seed: number, trials = 10000): {
  mismatches: number;
  finalBig: bigint;
  finalDec: string;
  numberPrecisionLossDemonstrated: boolean;
} {
  const [sh, sl] = deriveStreamSeed(seed, 0xa800, trials, 0);
  const rng = new Xoshiro256PP(sh, sl);
  let accBig = 0n;
  let accDec = '0';
  let mismatches = 0;

  for (let t = 0; t < trials; t++) {
    // Generate large summands ~ 3e21 so sum exceeds 3e25 > 2^64 and >> 2^53
    const [h1, l1] = rng.nextPair();
    const [h2, l2] = rng.nextPair();
    const v1 = (BigInt(h1) << 32n) | BigInt(l1);
    const v2 = (BigInt(h2) << 32n) | BigInt(l2);
    const term = v1 * 1_000_000_000n + (v2 % 1_000_000_000n);
    accBig += term;
    accDec = addDecimalStrings(accDec, term.toString());
    if (accBig.toString() !== accDec) mismatches++;
  }

  // Explicitly demonstrate IEEE-754 double fails to represent 3.0375e25 + 1 exactly
  const numBase = Number(FULL_CELLS_EXPECTED);
  const numPlusOne = numBase + 1;
  const bigPlusOne = FULL_CELLS_EXPECTED + 1n;
  const numberPrecisionLossDemonstrated =
    numPlusOne === numBase && bigPlusOne.toString() !== FULL_CELLS_EXPECTED_STR;

  return { mismatches, finalBig: accBig, finalDec: accDec, numberPrecisionLossDemonstrated };
}
