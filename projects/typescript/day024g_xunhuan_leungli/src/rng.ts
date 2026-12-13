// Deterministic SplitMix64 -> xoshiro256++ PRNG using Uint32 pairs (TS-05, zero built-in RNG).

export const XUNHUAN_SEED = 2026121345;

function rotl32Pair(hi: number, lo: number, k: number): [number, number] {
  if (k === 0) return [hi >>> 0, lo >>> 0];
  if (k < 32) {
    const rHi = ((hi << k) | (lo >>> (32 - k))) >>> 0;
    const rLo = ((lo << k) | (hi >>> (32 - k))) >>> 0;
    return [rHi, rLo];
  }
  const s = k - 32;
  const rHi = ((lo << s) | (hi >>> (32 - s))) >>> 0;
  const rLo = ((hi << s) | (lo >>> (32 - s))) >>> 0;
  return [rHi, rLo];
}

function add64(aHi: number, aLo: number, bHi: number, bLo: number): [number, number] {
  const lo = (aLo + bLo) >>> 0;
  const carry = lo < (aLo >>> 0) ? 1 : 0;
  const hi = (aHi + bHi + carry) >>> 0;
  return [hi, lo];
}

function mul64(aHi: number, aLo: number, bHi: number, bLo: number): [number, number] {
  const a00 = aLo & 0xffff;
  const a16 = aLo >>> 16;
  const b00 = bLo & 0xffff;
  const b16 = bLo >>> 16;

  let c00 = a00 * b00;
  let c16 = c00 >>> 16;
  c00 &= 0xffff;

  c16 += a16 * b00;
  let c32 = c16 >>> 16;
  c16 &= 0xffff;

  c16 += a00 * b16;
  c32 += c16 >>> 16;
  c16 &= 0xffff;

  c32 += a16 * b16;
  const lo = ((c16 << 16) | c00) >>> 0;
  const hi = ((c32 + Math.imul(aHi, bLo) + Math.imul(aLo, bHi)) >>> 0);
  return [hi, lo];
}

export class SplitMix64 {
  private sHi: number;
  private sLo: number;

  constructor(seedHi: number, seedLo: number) {
    this.sHi = seedHi >>> 0;
    this.sLo = seedLo >>> 0;
  }

  nextPair(): [number, number] {
    const [nHi, nLo] = add64(this.sHi, this.sLo, 0x9e3779b9, 0x7f4a7c15);
    this.sHi = nHi;
    this.sLo = nLo;

    let zHi = nHi;
    let zLo = nLo;
    // z ^= z >>> 30
    zLo = (zLo ^ ((zHi << 2) | (zLo >>> 30))) >>> 0;
    zHi = (zHi ^ (zHi >>> 30)) >>> 0;
    [zHi, zLo] = mul64(zHi, zLo, 0xbf58476d, 0x1ce4e5b9);
    // z ^= z >>> 27
    zLo = (zLo ^ ((zHi << 5) | (zLo >>> 27))) >>> 0;
    zHi = (zHi ^ (zHi >>> 27)) >>> 0;
    [zHi, zLo] = mul64(zHi, zLo, 0x94d049bb, 0x133111eb);
    // z ^= z >>> 31
    zLo = (zLo ^ ((zHi << 1) | (zLo >>> 31))) >>> 0;
    zHi = (zHi ^ (zHi >>> 31)) >>> 0;
    return [zHi, zLo];
  }
}

export function deriveStreamSeed(baseSeed: number, tag: number, idxA: number, idxB = 0): [number, number] {
  const aHi = Math.floor(idxA / 4294967296) >>> 0;
  const aLo = (idxA >>> 0);
  const sm = new SplitMix64((tag ^ aHi) >>> 0, (baseSeed ^ aLo) >>> 0);
  const [h1, l1] = sm.nextPair();
  const sm2 = new SplitMix64((h1 ^ ((idxB * 0x9e3779b1) >>> 0)) >>> 0, (l1 ^ (idxB >>> 0)) >>> 0);
  return sm2.nextPair();
}

const INV_2POW53 = 1.0 / 9007199254740992.0;
const TWO_PI = 2.0 * Math.PI;

export class Xoshiro256PP {
  private s0Hi = 0; private s0Lo = 0;
  private s1Hi = 0; private s1Lo = 0;
  private s2Hi = 0; private s2Lo = 0;
  private s3Hi = 0; private s3Lo = 0;
  private hasSpare = false;
  private spare = 0.0;

  constructor(seedHi: number, seedLo: number) {
    const sm = new SplitMix64(seedHi, seedLo);
    [this.s0Hi, this.s0Lo] = sm.nextPair();
    [this.s1Hi, this.s1Lo] = sm.nextPair();
    [this.s2Hi, this.s2Lo] = sm.nextPair();
    [this.s3Hi, this.s3Lo] = sm.nextPair();
  }

  nextPair(): [number, number] {
    const s0Hi = this.s0Hi; const s0Lo = this.s0Lo;
    const s1Hi = this.s1Hi; const s1Lo = this.s1Lo;
    let s2Hi = this.s2Hi; let s2Lo = this.s2Lo;
    let s3Hi = this.s3Hi; let s3Lo = this.s3Lo;

    // res = rotl(s0 + s3, 23) + s0
    const sumLo = (s0Lo + s3Lo) >>> 0;
    const sumHi = (s0Hi + s3Hi + (sumLo < s0Lo ? 1 : 0)) >>> 0;
    const rHi = ((sumHi << 23) | (sumLo >>> 9)) >>> 0;
    const rLo = ((sumLo << 23) | (sumHi >>> 9)) >>> 0;
    const outLo = (rLo + s0Lo) >>> 0;
    const outHi = (rHi + s0Hi + (outLo < rLo ? 1 : 0)) >>> 0;

    // t = s1 << 17
    const tHi = ((s1Hi << 17) | (s1Lo >>> 15)) >>> 0;
    const tLo = (s1Lo << 17) >>> 0;

    s2Hi = (s2Hi ^ s0Hi) >>> 0; s2Lo = (s2Lo ^ s0Lo) >>> 0;
    s3Hi = (s3Hi ^ s1Hi) >>> 0; s3Lo = (s3Lo ^ s1Lo) >>> 0;
    const n1Hi = (s1Hi ^ s2Hi) >>> 0; const n1Lo = (s1Lo ^ s2Lo) >>> 0;
    const n0Hi = (s0Hi ^ s3Hi) >>> 0; const n0Lo = (s0Lo ^ s3Lo) >>> 0;

    s2Hi = (s2Hi ^ tHi) >>> 0; s2Lo = (s2Lo ^ tLo) >>> 0;
    // rotl(s3, 45): shift by 13 across swapped halves
    const n3Hi = ((s3Lo << 13) | (s3Hi >>> 19)) >>> 0;
    const n3Lo = ((s3Hi << 13) | (s3Lo >>> 19)) >>> 0;

    this.s0Hi = n0Hi; this.s0Lo = n0Lo;
    this.s1Hi = n1Hi; this.s1Lo = n1Lo;
    this.s2Hi = s2Hi; this.s2Lo = s2Lo;
    this.s3Hi = n3Hi; this.s3Lo = n3Lo;
    return [outHi, outLo];
  }

  nextUniform53(): number {
    const s0Hi = this.s0Hi; const s0Lo = this.s0Lo;
    const s1Hi = this.s1Hi; const s1Lo = this.s1Lo;
    let s2Hi = this.s2Hi; let s2Lo = this.s2Lo;
    let s3Hi = this.s3Hi; let s3Lo = this.s3Lo;

    const sumLo = (s0Lo + s3Lo) >>> 0;
    const sumHi = (s0Hi + s3Hi + (sumLo < s0Lo ? 1 : 0)) >>> 0;
    const rHi = ((sumHi << 23) | (sumLo >>> 9)) >>> 0;
    const rLo = ((sumLo << 23) | (sumHi >>> 9)) >>> 0;
    const outLo = (rLo + s0Lo) >>> 0;
    const outHi = (rHi + s0Hi + (outLo < rLo ? 1 : 0)) >>> 0;

    const tHi = ((s1Hi << 17) | (s1Lo >>> 15)) >>> 0;
    const tLo = (s1Lo << 17) >>> 0;

    s2Hi = (s2Hi ^ s0Hi) >>> 0; s2Lo = (s2Lo ^ s0Lo) >>> 0;
    s3Hi = (s3Hi ^ s1Hi) >>> 0; s3Lo = (s3Lo ^ s1Lo) >>> 0;
    this.s1Hi = (s1Hi ^ s2Hi) >>> 0; this.s1Lo = (s1Lo ^ s2Lo) >>> 0;
    this.s0Hi = (s0Hi ^ s3Hi) >>> 0; this.s0Lo = (s0Lo ^ s3Lo) >>> 0;
    this.s2Hi = (s2Hi ^ tHi) >>> 0; this.s2Lo = (s2Lo ^ tLo) >>> 0;
    this.s3Hi = ((s3Lo << 13) | (s3Hi >>> 19)) >>> 0;
    this.s3Lo = ((s3Hi << 13) | (s3Lo >>> 19)) >>> 0;

    // Top 53 bits: (outHi >>> 0) * 2^21 + (outLo >>> 11)
    const u53 = outHi * 2097152.0 + (outLo >>> 11);
    return u53 * INV_2POW53;
  }

  nextUniformOpen(): number {
    const u = this.nextUniform53();
    return u > 0.0 ? u : 0.5 * INV_2POW53;
  }

  nextNormal(): number {
    if (this.hasSpare) {
      this.hasSpare = false;
      return this.spare;
    }
    const u1 = this.nextUniformOpen();
    const u2 = this.nextUniform53();
    const rad = Math.sqrt(-2.0 * Math.log(u1));
    const ang = TWO_PI * u2;
    this.spare = rad * Math.sin(ang);
    this.hasSpare = true;
    return rad * Math.cos(ang);
  }
}

export function verifyFixedPrngVectors(): boolean {
  // Known SplitMix64(0) first output: 0xe220a8397b1dcdaf
  const sm = new SplitMix64(0, 0);
  const [h0, l0] = sm.nextPair();
  if (h0 !== 0xe220a839 || l0 !== 0x7b1dcdaf) return false;
  // Known SplitMix64(0) second output: 0x6e789e6aa1b965f4
  const [h1, l1] = sm.nextPair();
  if (h1 !== 0x6e789e6a || l1 !== 0xa1b965f4) return false;

  // Deterministic reproducibility check on Xoshiro256PP(0, XUNHUAN_SEED)
  const rngA = new Xoshiro256PP(0, XUNHUAN_SEED);
  const rngB = new Xoshiro256PP(0, XUNHUAN_SEED);
  for (let i = 0; i < 8; i++) {
    const [ah, al] = rngA.nextPair();
    const [bh, bl] = rngB.nextPair();
    if (ah !== bh || al !== bl) return false;
  }
  const [rh, rl] = rotl32Pair(0x12345678, 0x9abcdef0, 23);
  if (rh !== 0x3c4d5e6f || rl !== 0x78091a2b) return false;
  return true;
}
