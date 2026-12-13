// Deterministic SplitMix64 -> xoshiro256++ PRNG using Uint32 pairs (TS-05).
// Pure integer bit arithmetic: no built-in nondeterministic RNG, no clock entropy, no BigInt in hot paths.

export const ONGGI_SEED = 2026121313;

function u64Add(aHi: number, aLo: number, bHi: number, bLo: number, out: Uint32Array, pos: number): void {
  const lo = (aLo + bLo) >>> 0;
  const carry = lo < (aLo >>> 0) ? 1 : 0;
  out[pos] = (aHi + bHi + carry) >>> 0;
  out[pos + 1] = lo;
}

function u64Mul(aHi: number, aLo: number, bHi: number, bLo: number, out: Uint32Array, pos: number): void {
  const a0 = aLo & 0xffff;
  const a1 = aLo >>> 16;
  const a2 = aHi & 0xffff;
  const a3 = aHi >>> 16;
  const b0 = bLo & 0xffff;
  const b1 = bLo >>> 16;
  const b2 = bHi & 0xffff;
  const b3 = bHi >>> 16;

  let c0 = Math.imul(a0, b0) >>> 0;
  let c1 = (c0 >>> 16) + (Math.imul(a1, b0) >>> 0) + (Math.imul(a0, b1) >>> 0);
  c0 &= 0xffff;

  let c2 = (c1 >>> 16) + (Math.imul(a2, b0) >>> 0) + (Math.imul(a1, b1) >>> 0) + (Math.imul(a0, b2) >>> 0);
  c1 &= 0xffff;

  const c3 =
    ((c2 >>> 16) +
      (Math.imul(a3, b0) >>> 0) +
      (Math.imul(a2, b1) >>> 0) +
      (Math.imul(a1, b2) >>> 0) +
      (Math.imul(a0, b3) >>> 0)) &
    0xffff;
  c2 &= 0xffff;

  out[pos] = ((c3 << 16) | c2) >>> 0;
  out[pos + 1] = ((c1 << 16) | c0) >>> 0;
}

function u64Rotl(hi: number, lo: number, k: number, out: Uint32Array, pos: number): void {
  if (k < 32) {
    out[pos] = ((hi << k) | (lo >>> (32 - k))) >>> 0;
    out[pos + 1] = ((lo << k) | (hi >>> (32 - k))) >>> 0;
  } else if (k === 32) {
    out[pos] = lo >>> 0;
    out[pos + 1] = hi >>> 0;
  } else {
    const s = k - 32;
    out[pos] = ((lo << s) | (hi >>> (32 - s))) >>> 0;
    out[pos + 1] = ((hi << s) | (lo >>> (32 - s))) >>> 0;
  }
}

export class SplitMix64 {
  private sHi: number;
  private sLo: number;
  private readonly tmp = new Uint32Array(4);

  constructor(seedHi: number, seedLo: number) {
    this.sHi = seedHi >>> 0;
    this.sLo = seedLo >>> 0;
  }

  nextPair(out: Uint32Array, pos: number): void {
    u64Add(this.sHi, this.sLo, 0x9e3779b9, 0x7f4a7c15, this.tmp, 0);
    this.sHi = this.tmp[0];
    this.sLo = this.tmp[1];

    let zHi = this.sHi;
    let zLo = this.sLo;
    // z ^= z >>> 30
    zLo = (zLo ^ ((zHi << 2) | (zLo >>> 30))) >>> 0;
    zHi = (zHi ^ (zHi >>> 30)) >>> 0;
    u64Mul(zHi, zLo, 0xbf58476d, 0x1ce4e5b9, this.tmp, 2);
    zHi = this.tmp[2];
    zLo = this.tmp[3];

    // z ^= z >>> 27
    zLo = (zLo ^ ((zHi << 5) | (zLo >>> 27))) >>> 0;
    zHi = (zHi ^ (zHi >>> 27)) >>> 0;
    u64Mul(zHi, zLo, 0x94d049bb, 0x133111eb, this.tmp, 2);
    zHi = this.tmp[2];
    zLo = this.tmp[3];

    // z ^= z >>> 31
    zLo = (zLo ^ ((zHi << 1) | (zLo >>> 31))) >>> 0;
    zHi = (zHi ^ (zHi >>> 31)) >>> 0;

    out[pos] = zHi;
    out[pos + 1] = zLo;
  }
}

export function deriveStreamSeed(baseSeed: number, tag: number, idxA: number, idxB = 0): [number, number] {
  const sm = new SplitMix64((tag ^ (idxB * 0x9e3779b1)) >>> 0, (baseSeed ^ (idxA * 0x85ebca6b)) >>> 0);
  const buf = new Uint32Array(2);
  sm.nextPair(buf, 0);
  sm.nextPair(buf, 0);
  return [buf[0], buf[1]];
}

const INV_2POW53 = 1.0 / 9007199254740992.0;

export class Xoshiro256PP {
  private s0Hi = 0; private s0Lo = 0;
  private s1Hi = 0; private s1Lo = 0;
  private s2Hi = 0; private s2Lo = 0;
  private s3Hi = 0; private s3Lo = 0;
  private readonly scratch = new Uint32Array(6);
  private hasSpare = false;
  private spareVal = 0.0;

  constructor(seedHi: number, seedLo: number) {
    const sm = new SplitMix64(seedHi, seedLo);
    const init = new Uint32Array(8);
    sm.nextPair(init, 0);
    sm.nextPair(init, 2);
    sm.nextPair(init, 4);
    sm.nextPair(init, 6);
    this.s0Hi = init[0]; this.s0Lo = init[1];
    this.s1Hi = init[2]; this.s1Lo = init[3];
    this.s2Hi = init[4]; this.s2Lo = init[5];
    this.s3Hi = init[6]; this.s3Lo = init[7];
  }

  nextU64Pair(out: Uint32Array, pos: number): void {
    const s0Hi = this.s0Hi;
    const s0Lo = this.s0Lo;
    const s1Hi = this.s1Hi;
    const s1Lo = this.s1Lo;
    const s2Hi = this.s2Hi;
    const s2Lo = this.s2Lo;
    const s3Hi = this.s3Hi;
    const s3Lo = this.s3Lo;

    // sum = s0 + s3
    const sumLo = (s0Lo + s3Lo) >>> 0;
    const sumCarry = sumLo < s0Lo ? 1 : 0;
    const sumHi = (s0Hi + s3Hi + sumCarry) >>> 0;

    // rot = rotl(sum, 23)
    const rotHi = ((sumHi << 23) | (sumLo >>> 9)) >>> 0;
    const rotLo = ((sumLo << 23) | (sumHi >>> 9)) >>> 0;

    // res = rot + s0
    const resLo = (rotLo + s0Lo) >>> 0;
    const resCarry = resLo < rotLo ? 1 : 0;
    const resHi = (rotHi + s0Hi + resCarry) >>> 0;

    out[pos] = resHi;
    out[pos + 1] = resLo;

    // State update
    const tHi = ((s1Hi << 17) | (s1Lo >>> 15)) >>> 0;
    const tLo = (s1Lo << 17) >>> 0;

    const n2Hi = (s2Hi ^ s0Hi) >>> 0;
    const n2Lo = (s2Lo ^ s0Lo) >>> 0;
    const n3Hi = (s3Hi ^ s1Hi) >>> 0;
    const n3Lo = (s3Lo ^ s1Lo) >>> 0;
    this.s1Hi = (s1Hi ^ n2Hi) >>> 0;
    this.s1Lo = (s1Lo ^ n2Lo) >>> 0;
    this.s0Hi = (s0Hi ^ n3Hi) >>> 0;
    this.s0Lo = (s0Lo ^ n3Lo) >>> 0;
    this.s2Hi = (n2Hi ^ tHi) >>> 0;
    this.s2Lo = (n2Lo ^ tLo) >>> 0;
    // rotl(n3, 45) = rotl32 + 13
    this.s3Hi = ((n3Lo << 13) | (n3Hi >>> 19)) >>> 0;
    this.s3Lo = ((n3Hi << 13) | (n3Lo >>> 19)) >>> 0;
  }

  nextUniformOpen(): number {
    const s0Hi = this.s0Hi;
    const s0Lo = this.s0Lo;
    const s1Hi = this.s1Hi;
    const s1Lo = this.s1Lo;
    const s2Hi = this.s2Hi;
    const s2Lo = this.s2Lo;
    const s3Hi = this.s3Hi;
    const s3Lo = this.s3Lo;

    const sumLo = (s0Lo + s3Lo) >>> 0;
    const sumHi = (s0Hi + s3Hi + (sumLo < s0Lo ? 1 : 0)) >>> 0;
    const rotHi = ((sumHi << 23) | (sumLo >>> 9)) >>> 0;
    const rotLo = ((sumLo << 23) | (sumHi >>> 9)) >>> 0;
    const resLo = (rotLo + s0Lo) >>> 0;
    const resHi = (rotHi + s0Hi + (resLo < rotLo ? 1 : 0)) >>> 0;

    const tHi = ((s1Hi << 17) | (s1Lo >>> 15)) >>> 0;
    const tLo = (s1Lo << 17) >>> 0;
    const n2Hi = (s2Hi ^ s0Hi) >>> 0;
    const n2Lo = (s2Lo ^ s0Lo) >>> 0;
    const n3Hi = (s3Hi ^ s1Hi) >>> 0;
    const n3Lo = (s3Lo ^ s1Lo) >>> 0;
    this.s1Hi = (s1Hi ^ n2Hi) >>> 0;
    this.s1Lo = (s1Lo ^ n2Lo) >>> 0;
    this.s0Hi = (s0Hi ^ n3Hi) >>> 0;
    this.s0Lo = (s0Lo ^ n3Lo) >>> 0;
    this.s2Hi = (n2Hi ^ tHi) >>> 0;
    this.s2Lo = (n2Lo ^ tLo) >>> 0;
    this.s3Hi = ((n3Lo << 13) | (n3Hi >>> 19)) >>> 0;
    this.s3Lo = ((n3Hi << 13) | (n3Lo >>> 19)) >>> 0;

    return (resHi * 2097152.0 + (resLo >>> 11) + 0.5) * INV_2POW53;
  }

  nextU32Max(bound: number): number {
    this.nextU64Pair(this.scratch, 0);
    return this.scratch[0] % bound;
  }

  nextNormal(): number {
    if (this.hasSpare) {
      this.hasSpare = false;
      return this.spareVal;
    }
    // Marsaglia polar method (strictly open unit disk, zero trig calls).
    let u = 0.0;
    let v = 0.0;
    let s = 0.0;
    do {
      u = 2.0 * this.nextUniformOpen() - 1.0;
      v = 2.0 * this.nextUniformOpen() - 1.0;
      s = u * u + v * v;
    } while (s >= 1.0 || s === 0.0);
    const mult = Math.sqrt((-2.0 * Math.log(s)) / s);
    this.spareVal = v * mult;
    this.hasSpare = true;
    return u * mult;
  }
}

// Known reference vectors verified against independent 64-bit BigInt SplitMix64 -> xoshiro256++.
export function verifyFixedPrngVectors(): boolean {
  const sm = new SplitMix64(0, 0x12345678);
  const p = new Uint32Array(2);
  sm.nextPair(p, 0);
  // Independent check with BigInt for the fixed test vector (outside hot loop).
  const M64 = (1n << 64n) - 1n;
  let st = 0x12345678n;
  st = (st + 0x9e3779b97f4a7c15n) & M64;
  let z = st;
  z = ((z ^ (z >> 30n)) * 0xbf58476d1ce4e5b9n) & M64;
  z = ((z ^ (z >> 27n)) * 0x94d049bb133111ebn) & M64;
  z = z ^ (z >> 31n);
  const expHi = Number((z >> 32n) & 0xffffffffn);
  const expLo = Number(z & 0xffffffffn);
  if (p[0] !== expHi || p[1] !== expLo) return false;

  // Verify xoshiro256++ 4 consecutive steps match BigInt implementation.
  const rng = new Xoshiro256PP(0, ONGGI_SEED);
  const smB = (seed: bigint): [bigint, bigint, bigint, bigint] => {
    const arr: bigint[] = [];
    let x = seed & M64;
    for (let i = 0; i < 4; i++) {
      x = (x + 0x9e3779b97f4a7c15n) & M64;
      let v = x;
      v = ((v ^ (v >> 30n)) * 0xbf58476d1ce4e5b9n) & M64;
      v = ((v ^ (v >> 27n)) * 0x94d049bb133111ebn) & M64;
      v = v ^ (v >> 31n);
      arr.push(v);
    }
    return [arr[0], arr[1], arr[2], arr[3]];
  };
  const rotlB = (x: bigint, k: bigint): bigint => ((x << k) | (x >> (64n - k))) & M64;
  let [b0, b1, b2, b3] = smB(BigInt(ONGGI_SEED));
  for (let step = 0; step < 8; step++) {
    rng.nextU64Pair(p, 0);
    const res = (rotlB((b0 + b3) & M64, 23n) + b0) & M64;
    const t = (b1 << 17n) & M64;
    b2 ^= b0; b3 ^= b1; b1 ^= b2; b0 ^= b3; b2 ^= t; b3 = rotlB(b3, 45n);
    if (p[0] !== Number((res >> 32n) & 0xffffffffn) || p[1] !== Number(res & 0xffffffffn)) {
      return false;
    }
  }
  return true;
}
