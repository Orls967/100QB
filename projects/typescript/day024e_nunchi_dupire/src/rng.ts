// Deterministic SplitMix64 -> xoshiro256++ PRNG implemented with Uint32 pairs (TS-05).
// Zero built-in nondeterministic RNG, zero wall-clock entropy, zero BigInt in hot loops.

export const NUNCHI_SEED = 2026121308;

// 64-bit unsigned addition on (hi, lo) Uint32 pairs; writes into out[idx], out[idx+1].
function add64(
  aHi: number, aLo: number,
  bHi: number, bLo: number,
  out: Uint32Array, idx: number,
): void {
  const lo = (aLo + bLo) >>> 0;
  const carry = lo < (aLo >>> 0) ? 1 : 0;
  const hi = (aHi + bHi + carry) >>> 0;
  out[idx] = hi;
  out[idx + 1] = lo;
}

// Exact 64-bit unsigned multiplication modulo 2^64 using 16-bit limbs (no BigInt).
function mul64(
  aHi: number, aLo: number,
  bHi: number, bLo: number,
  out: Uint32Array, idx: number,
): void {
  const a0 = aLo & 0xffff;
  const a1 = aLo >>> 16;
  const a2 = aHi & 0xffff;
  const a3 = aHi >>> 16;
  const b0 = bLo & 0xffff;
  const b1 = bLo >>> 16;
  const b2 = bHi & 0xffff;
  const b3 = bHi >>> 16;

  let c0 = a0 * b0;
  let c1 = (c0 >>> 16) + a1 * b0 + a0 * b1;
  c0 &= 0xffff;
  let c2 = (c1 >>> 16) + a2 * b0 + a1 * b1 + a0 * b2;
  c1 &= 0xffff;
  let c3 = (c2 >>> 16) + a3 * b0 + a2 * b1 + a1 * b2 + a0 * b3;
  c2 &= 0xffff;
  c3 &= 0xffff;

  out[idx] = ((c3 << 16) | c2) >>> 0;
  out[idx + 1] = ((c1 << 16) | c0) >>> 0;
}

// 64-bit left rotate by k in (0..63).
function rotl64(hi: number, lo: number, k: number, out: Uint32Array, idx: number): void {
  if (k === 0) {
    out[idx] = hi >>> 0;
    out[idx + 1] = lo >>> 0;
  } else if (k < 32) {
    out[idx] = ((hi << k) | (lo >>> (32 - k))) >>> 0;
    out[idx + 1] = ((lo << k) | (hi >>> (32 - k))) >>> 0;
  } else if (k === 32) {
    out[idx] = lo >>> 0;
    out[idx + 1] = hi >>> 0;
  } else {
    const s = k - 32;
    out[idx] = ((lo << s) | (hi >>> (32 - s))) >>> 0;
    out[idx + 1] = ((hi << s) | (lo >>> (32 - s))) >>> 0;
  }
}

export class SplitMix64 {
  private sHi: number;
  private sLo: number;
  private readonly tmp = new Uint32Array(2);

  constructor(seedHi: number, seedLo: number) {
    this.sHi = seedHi >>> 0;
    this.sLo = seedLo >>> 0;
  }

  static fromInt(seed: number): SplitMix64 {
    const lo = seed >>> 0;
    const hi = Math.floor(seed / 4294967296) >>> 0;
    return new SplitMix64(hi, lo);
  }

  nextPair(out: Uint32Array, idx: number): void {
    // state += 0x9e3779b97f4a7c15
    add64(this.sHi, this.sLo, 0x9e3779b9, 0x7f4a7c15, this.tmp, 0);
    this.sHi = this.tmp[0];
    this.sLo = this.tmp[1];
    let zHi = this.sHi;
    let zLo = this.sLo;
    // z = (z ^ (z >>> 30)) * 0xbf58476d1ce4e5b9
    const shr30Hi = zHi >>> 30;
    const shr30Lo = ((zHi << 2) | (zLo >>> 30)) >>> 0;
    zHi = (zHi ^ shr30Hi) >>> 0;
    zLo = (zLo ^ shr30Lo) >>> 0;
    mul64(zHi, zLo, 0xbf58476d, 0x1ce4e5b9, this.tmp, 0);
    zHi = this.tmp[0];
    zLo = this.tmp[1];
    // z = (z ^ (z >>> 27)) * 0x94d049bb133111eb
    const shr27Hi = zHi >>> 27;
    const shr27Lo = ((zHi << 5) | (zLo >>> 27)) >>> 0;
    zHi = (zHi ^ shr27Hi) >>> 0;
    zLo = (zLo ^ shr27Lo) >>> 0;
    mul64(zHi, zLo, 0x94d049bb, 0x133111eb, this.tmp, 0);
    zHi = this.tmp[0];
    zLo = this.tmp[1];
    // z ^= z >>> 31
    const shr31Hi = zHi >>> 31;
    const shr31Lo = ((zHi << 1) | (zLo >>> 31)) >>> 0;
    out[idx] = (zHi ^ shr31Hi) >>> 0;
    out[idx + 1] = (zLo ^ shr31Lo) >>> 0;
  }
}

export function mixStreamSeed(
  baseSeed: number,
  tag: number,
  a: number,
  b = 0,
  c = 0,
  d = 0,
): Uint32Array {
  const sm = SplitMix64.fromInt(baseSeed);
  const acc = new Uint32Array(2);
  const nxt = new Uint32Array(2);
  sm.nextPair(acc, 0);
  const vals = [tag, a, b, c, d];
  for (let i = 0; i < vals.length; i++) {
    const v = vals[i];
    const vLo = v >>> 0;
    const vHi = Math.floor(v / 4294967296) >>> 0;
    const m = new SplitMix64((acc[0] ^ vHi) >>> 0, (acc[1] ^ vLo) >>> 0);
    m.nextPair(nxt, 0);
    acc[0] = nxt[0];
    acc[1] = nxt[1];
  }
  return acc;
}

export class Xoshiro256PP {
  private readonly s = new Uint32Array(8); // 4 x (hi, lo)
  private readonly tmp = new Uint32Array(4);
  private hasSpare = false;
  private spareNorm = 0.0;

  constructor(seedHi: number, seedLo: number) {
    const sm = new SplitMix64(seedHi, seedLo);
    for (let i = 0; i < 4; i++) {
      sm.nextPair(this.s, i * 2);
    }
  }

  static fromInt(seed: number): Xoshiro256PP {
    const lo = seed >>> 0;
    const hi = Math.floor(seed / 4294967296) >>> 0;
    return new Xoshiro256PP(hi, lo);
  }

  nextPair(out: Uint32Array, idx: number): void {
    const s = this.s;
    // result = rotl(s[0] + s[3], 23) + s[0]
    add64(s[0], s[1], s[6], s[7], this.tmp, 0);
    rotl64(this.tmp[0], this.tmp[1], 23, this.tmp, 2);
    add64(this.tmp[2], this.tmp[3], s[0], s[1], out, idx);

    // t = s[1] << 17
    const tHi = ((s[2] << 17) | (s[3] >>> 15)) >>> 0;
    const tLo = (s[3] << 17) >>> 0;

    s[4] = (s[4] ^ s[0]) >>> 0; s[5] = (s[5] ^ s[1]) >>> 0;
    s[6] = (s[6] ^ s[2]) >>> 0; s[7] = (s[7] ^ s[3]) >>> 0;
    s[2] = (s[2] ^ s[4]) >>> 0; s[3] = (s[3] ^ s[5]) >>> 0;
    s[0] = (s[0] ^ s[6]) >>> 0; s[1] = (s[1] ^ s[7]) >>> 0;

    s[4] = (s[4] ^ tHi) >>> 0; s[5] = (s[5] ^ tLo) >>> 0;
    rotl64(s[6], s[7], 45, this.tmp, 0);
    s[6] = this.tmp[0];
    s[7] = this.tmp[1];
  }

  // Uniform 53-bit double in (0, 1) using top 53 bits: ((u >> 11) + 0.5) / 2^53.
  uniformOpen(): number {
    this.nextPair(this.tmp, 0);
    const hi = this.tmp[0];
    const lo = this.tmp[1];
    // Top 53 bits: (hi * 2^21) + (lo >>> 11)
    const u53 = hi * 2097152.0 + (lo >>> 11);
    return (u53 + 0.5) * 1.1102230246251565e-16; // 2^-53
  }

  // Standard normal via Marsaglia polar method (self-contained, deterministic).
  normSingle(): number {
    if (this.hasSpare) {
      this.hasSpare = false;
      return this.spareNorm;
    }
    let u = 0.0;
    let v = 0.0;
    let s = 0.0;
    do {
      u = 2.0 * this.uniformOpen() - 1.0;
      v = 2.0 * this.uniformOpen() - 1.0;
      s = u * u + v * v;
    } while (s >= 1.0 || s === 0.0);
    const fac = Math.sqrt((-2.0 * Math.log(s)) / s);
    this.spareNorm = v * fac;
    this.hasSpare = true;
    return u * fac;
  }

  nextU32Max(bound: number): number {
    this.nextPair(this.tmp, 0);
    return this.tmp[0] % bound;
  }
}

export function pairToHex(hi: number, lo: number): string {
  return (hi >>> 0).toString(16).padStart(8, '0') + (lo >>> 0).toString(16).padStart(8, '0');
}

export function fixedPrngVectors(seed: number): [string, string, string, string] {
  const sm = SplitMix64.fromInt(seed);
  const xo = Xoshiro256PP.fromInt(seed);
  const p = new Uint32Array(2);
  sm.nextPair(p, 0); const sm0 = pairToHex(p[0], p[1]);
  sm.nextPair(p, 0); const sm1 = pairToHex(p[0], p[1]);
  xo.nextPair(p, 0); const xo0 = pairToHex(p[0], p[1]);
  xo.nextPair(p, 0); const xo1 = pairToHex(p[0], p[1]);
  return [sm0, sm1, xo0, xo1];
}
