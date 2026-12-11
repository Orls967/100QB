// Deterministic PRNG (SplitMix64 -> xoshiro256++) using Uint32 pairs in hot loops,
// plus InvNormCDF, FNV-1a 64-bit hash, and deterministic fixed-point CSV formatter.

export class Xoshiro256PP {
  private readonly sLo = new Uint32Array(4);
  private readonly sHi = new Uint32Array(4);

  constructor(seed: bigint) {
    let st = BigInt.asUintN(64, seed);
    for (let i = 0; i < 4; i++) {
      st = BigInt.asUintN(64, st + 0x9e3779b97f4a7c15n);
      let z = st;
      z = BigInt.asUintN(64, (z ^ (z >> 30n)) * 0xbf58476d1ce4e5b9n);
      z = BigInt.asUintN(64, (z ^ (z >> 27n)) * 0x94d049bb133111ebn);
      z = z ^ (z >> 31n);
      this.sLo[i] = Number(z & 0xffffffffn);
      this.sHi[i] = Number((z >> 32n) & 0xffffffffn);
    }
  }

  static fromCell(baseSeed: bigint, cellIdx: number, subIdx = 0): Xoshiro256PP {
    const c = BigInt(cellIdx + 1);
    const r = BigInt(subIdx + 1);
    let st = BigInt.asUintN(
      64,
      baseSeed ^ (c * 0x9e3779b97f4a7c15n) ^ (r * 0xbf58476d1ce4e5b9n)
    );
    st = BigInt.asUintN(64, st + 0x9e3779b97f4a7c15n);
    let z = st;
    z = BigInt.asUintN(64, (z ^ (z >> 30n)) * 0xbf58476d1ce4e5b9n);
    z = BigInt.asUintN(64, (z ^ (z >> 27n)) * 0x94d049bb133111ebn);
    z = z ^ (z >> 31n);
    return new Xoshiro256PP(z);
  }

  nextU64Pair(out: Uint32Array): void {
    // s[0] + s[3]
    const sumLo = (this.sLo[0] + this.sLo[3]) >>> 0;
    const carry = sumLo < this.sLo[0] ? 1 : 0;
    const sumHi = (this.sHi[0] + this.sHi[3] + carry) >>> 0;
    // rotl(sum, 23)
    const rLo = ((sumLo << 23) | (sumHi >>> 9)) >>> 0;
    const rHi = ((sumHi << 23) | (sumLo >>> 9)) >>> 0;
    // + s[0]
    const resLo = (rLo + this.sLo[0]) >>> 0;
    const c2 = resLo < rLo ? 1 : 0;
    const resHi = (rHi + this.sHi[0] + c2) >>> 0;

    // t = s[1] << 17
    const tHi = ((this.sHi[1] << 17) | (this.sLo[1] >>> 15)) >>> 0;
    const tLo = (this.sLo[1] << 17) >>> 0;

    this.sLo[2] ^= this.sLo[0];
    this.sHi[2] ^= this.sHi[0];
    this.sLo[3] ^= this.sLo[1];
    this.sHi[3] ^= this.sHi[1];
    this.sLo[1] ^= this.sLo[2];
    this.sHi[1] ^= this.sHi[2];
    this.sLo[0] ^= this.sLo[3];
    this.sHi[0] ^= this.sHi[3];

    this.sLo[2] ^= tLo;
    this.sHi[2] ^= tHi;

    // s[3] = rotl(s[3], 45) -> rotl by 13 across swapped words (45 = 32 + 13)
    const s3Lo = this.sLo[3];
    const s3Hi = this.sHi[3];
    this.sLo[3] = ((s3Hi << 13) | (s3Lo >>> 19)) >>> 0;
    this.sHi[3] = ((s3Lo << 13) | (s3Hi >>> 19)) >>> 0;

    out[0] = resLo;
    out[1] = resHi;
  }

  private readonly tmpPair = new Uint32Array(2);

  float64(): number {
    this.nextU64Pair(this.tmpPair);
    const hi21 = this.tmpPair[1] >>> 11;
    const lo32 = this.tmpPair[0] >>> 0;
    return (hi21 * 4294967296 + lo32) * 1.1102230246251565e-16;
  }

  exp(rate: number): number {
    const u = 1.0 - this.float64();
    return -Math.log(u) / rate;
  }
}

export function erfc(x: number): number {
  const z = Math.abs(x);
  const t = 1.0 / (1.0 + 0.5 * z);
  const ans =
    t *
    Math.exp(
      -z * z -
        1.26551223 +
        t *
          (1.00002368 +
            t *
              (0.37409196 +
                t *
                  (0.09678418 +
                    t *
                      (-0.18628806 +
                        t *
                          (0.27886807 +
                            t *
                              (-1.13520398 +
                                t *
                                  (1.48851587 +
                                    t * (-0.82215223 + t * 0.17087277))))))))
    );
  return x >= 0 ? ans : 2.0 - ans;
}

export function invNormCDF(p: number): number {
  if (p <= 0 || p >= 1 || Number.isNaN(p)) {
    return Number.NaN;
  }
  const a1 = -3.969683028665376e1;
  const a2 = 2.209460984245205e2;
  const a3 = -2.759285104469687e2;
  const a4 = 1.383577518672690e2;
  const a5 = -3.066479806614716e1;
  const a6 = 2.506628277459239e0;
  const b1 = -5.447609879822406e1;
  const b2 = 1.615858368580409e2;
  const b3 = -1.556989798598866e2;
  const b4 = 6.680131188771972e1;
  const b5 = -1.328068155288572e1;
  const c1 = -7.784894002430293e-3;
  const c2 = -3.223964580411365e-1;
  const c3 = -2.400758277161838e0;
  const c4 = -2.549732539343734e0;
  const c5 = 4.374664141464968e0;
  const c6 = 2.938163982698783e0;
  const d1 = 7.784695709041462e-3;
  const d2 = 3.224671290700398e-1;
  const d3 = 2.445134137142996e0;
  const d4 = 3.754408661907416e0;

  let x = 0;
  if (p < 0.02425) {
    const q = Math.sqrt(-2.0 * Math.log(p));
    x = (((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) / ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
  } else if (p <= 1.0 - 0.02425) {
    const q = p - 0.5;
    const r = q * q;
    x =
      ((((((a1 * r + a2) * r + a3) * r + a4) * r + a5) * r + a6) * q) /
      (((((b1 * r + b2) * r + b3) * r + b4) * r + b5) * r + 1.0);
  } else {
    const q = Math.sqrt(-2.0 * Math.log(1.0 - p));
    x = -(((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) / ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
  }
  const e = 0.5 * erfc(-x / Math.SQRT2) - p;
  const u = e * Math.sqrt(2.0 * Math.PI) * Math.exp(0.5 * x * x);
  return x - u / (1.0 + 0.5 * x * u);
}

// FNV-1a 64-bit hash using Uint32 pairs + Math.imul (no BigInt in hot loops).
export class FNV1a64 {
  private lo = 0x84222325 >>> 0;
  private hi = 0xcbf29ce4 >>> 0;

  updateString(s: string): void {
    for (let i = 0; i < s.length; i++) {
      const b = s.charCodeAt(i) & 0xff;
      this.lo = (this.lo ^ b) >>> 0;
      // Multiply (hi, lo) by 0x00000100_000001b3 = (2^40 + 0x1b3)
      const p0Lo = Math.imul(this.lo, 0x01b3) >>> 0;
      const p0Hi = Math.imul(this.hi, 0x01b3) >>> 0;
      // Carry from lo * 0x1b3: split 16-bit halves
      const lo0 = this.lo & 0xffff;
      const lo1 = this.lo >>> 16;
      const mid = (lo1 * 0x01b3 + ((lo0 * 0x01b3) >>> 16)) >>> 16;
      const shiftHi = ((this.lo << 8) + p0Hi + mid) >>> 0;
      this.lo = p0Lo;
      this.hi = shiftHi;
    }
  }

  hex(): string {
    return this.hi.toString(16).padStart(8, "0") + this.lo.toString(16).padStart(8, "0");
  }
}

export function formatFixed(v: number, decimals = 10): string {
  if (!Number.isFinite(v)) {
    throw new Error(`Non-finite float in CSV output: ${v}`);
  }
  const s = v.toFixed(decimals);
  return s === "-0.0000000000" ? "0.0000000000" : s;
}
