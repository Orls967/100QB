// Deterministic PRNG (SplitMix64 -> xoshiro256++), distributions, FNV-1a 64-bit,
// and locale-independent CSV formatters using pure 32-bit Uint32 limb arithmetic.
// Zero BigInt in hot paths, no ambient RNG or wall-clock calls inside model.

export interface U64Limbs {
  hi: number;
  lo: number;
}

const INV_2_53 = 1.0 / 9007199254740992.0;
const TWO_PI = 6.283185307179586;

// Multiply two 64-bit unsigned integers (represented as 32-bit hi/lo limbs) mod 2^64.
export function mul64(ah: number, al: number, bh: number, bl: number, out: Uint32Array, offset: number): void {
  const a0 = al & 0xffff;
  const a1 = al >>> 16;
  const b0 = bl & 0xffff;
  const b1 = bl >>> 16;

  const p00 = Math.imul(a0, b0) >>> 0;
  const p01 = Math.imul(a0, b1) >>> 0;
  const p10 = Math.imul(a1, b0) >>> 0;
  const p11 = Math.imul(a1, b1) >>> 0;

  const mid = (p00 >>> 16) + (p01 & 0xffff) + (p10 & 0xffff);
  const lo = ((p00 & 0xffff) | ((mid & 0xffff) << 16)) >>> 0;
  const carry = (mid >>> 16) + (p01 >>> 16) + (p10 >>> 16) + p11;
  const hi = (carry + Math.imul(ah, bl) + Math.imul(al, bh)) >>> 0;
  out[offset] = hi;
  out[offset + 1] = lo;
}

export class SplitMix64 {
  private hi: number;
  private lo: number;
  private readonly tmp = new Uint32Array(2);

  constructor(seedHi: number, seedLo: number) {
    this.hi = seedHi >>> 0;
    this.lo = seedLo >>> 0;
  }

  public nextInto(out: Uint32Array, offset: number): void {
    // state += 0x9e3779b97f4a7c15
    const sumLo = this.lo + 0x7f4a7c15;
    this.lo = sumLo >>> 0;
    this.hi = (this.hi + 0x9e3779b9 + (sumLo >= 0x100000000 ? 1 : 0)) >>> 0;

    let zh = this.hi;
    let zl = this.lo;

    // z = (z ^ (z >>> 30)) * 0xbf58476d1ce4e5b9
    const s30h = zh >>> 30;
    const s30l = ((zh << 2) | (zl >>> 30)) >>> 0;
    zh = (zh ^ s30h) >>> 0;
    zl = (zl ^ s30l) >>> 0;
    mul64(zh, zl, 0xbf58476d, 0x1ce4e5b9, this.tmp, 0);
    zh = this.tmp[0];
    zl = this.tmp[1];

    // z = (z ^ (z >>> 27)) * 0x94d049bb133111eb
    const s27h = zh >>> 27;
    const s27l = ((zh << 5) | (zl >>> 27)) >>> 0;
    zh = (zh ^ s27h) >>> 0;
    zl = (zl ^ s27l) >>> 0;
    mul64(zh, zl, 0x94d049bb, 0x133111eb, this.tmp, 0);
    zh = this.tmp[0];
    zl = this.tmp[1];

    // z = z ^ (z >>> 31)
    const s31h = zh >>> 31;
    const s31l = ((zh << 1) | (zl >>> 31)) >>> 0;
    out[offset] = (zh ^ s31h) >>> 0;
    out[offset + 1] = (zl ^ s31l) >>> 0;
  }
}

export class Xoshiro256pp {
  // Four 64-bit state words stored as [s0h, s0l, s1h, s1l, s2h, s2l, s3h, s3l].
  private readonly st = new Uint32Array(8);
  private hasSpareNormal = false;
  private spareNormal = 0.0;

  constructor(seedHi: number, seedLo: number) {
    this.reseed(seedHi, seedLo);
  }

  public reseed(seedHi: number, seedLo: number): void {
    const sm = new SplitMix64(seedHi, seedLo);
    sm.nextInto(this.st, 0);
    sm.nextInto(this.st, 2);
    sm.nextInto(this.st, 4);
    sm.nextInto(this.st, 6);
    if (
      (this.st[0] | this.st[1] | this.st[2] | this.st[3] |
        this.st[4] | this.st[5] | this.st[6] | this.st[7]) === 0
    ) {
      this.st[1] = 1;
    }
    this.hasSpareNormal = false;
    this.spareNormal = 0.0;
  }

  public nextU64Into(out: Uint32Array, offset: number): void {
    const s = this.st;
    const s0h = s[0];
    const s0l = s[1];
    const s1h = s[2];
    const s1l = s[3];
    const s2h = s[4];
    const s2l = s[5];
    const s3h = s[6];
    const s3l = s[7];

    // sum03 = s0 + s3
    const sum03l = s0l + s3l;
    const a03l = sum03l >>> 0;
    const a03h = (s0h + s3h + (sum03l >= 0x100000000 ? 1 : 0)) >>> 0;

    // rotl(sum03, 23)
    const r23h = ((a03h << 23) | (a03l >>> 9)) >>> 0;
    const r23l = ((a03l << 23) | (a03h >>> 9)) >>> 0;

    // result = rotl(s0 + s3, 23) + s0
    const resSumL = r23l + s0l;
    out[offset + 1] = resSumL >>> 0;
    out[offset] = (r23h + s0h + (resSumL >= 0x100000000 ? 1 : 0)) >>> 0;

    // t = s1 << 17
    const th = ((s1h << 17) | (s1l >>> 15)) >>> 0;
    const tl = (s1l << 17) >>> 0;

    const n2h = (s2h ^ s0h) >>> 0;
    const n2l = (s2l ^ s0l) >>> 0;
    const n3h = (s3h ^ s1h) >>> 0;
    const n3l = (s3l ^ s1l) >>> 0;
    const n1h = (s1h ^ n2h) >>> 0;
    const n1l = (s1l ^ n2l) >>> 0;
    const n0h = (s0h ^ n3h) >>> 0;
    const n0l = (s0l ^ n3l) >>> 0;

    s[0] = n0h;
    s[1] = n0l;
    s[2] = n1h;
    s[3] = n1l;
    s[4] = (n2h ^ th) >>> 0;
    s[5] = (n2l ^ tl) >>> 0;

    // s[3] = rotl(n3, 45) -> rotl by 32 + 13
    s[6] = ((n3l << 13) | (n3h >>> 19)) >>> 0;
    s[7] = ((n3h << 13) | (n3l >>> 19)) >>> 0;
  }

  private readonly uBuf = new Uint32Array(2);

  public nextFloat(): number {
    this.nextU64Into(this.uBuf, 0);
    const hi = this.uBuf[0];
    const lo = this.uBuf[1];
    const top53 = hi * 2097152 + (lo >>> 11);
    return top53 * INV_2_53;
  }

  public nextUint32(): number {
    this.nextU64Into(this.uBuf, 0);
    return this.uBuf[0];
  }

  public nextIntRange(bound: number): number {
    if (bound <= 1) return 0;
    return this.nextUint32() % bound;
  }

  public normal(): number {
    if (this.hasSpareNormal) {
      this.hasSpareNormal = false;
      return this.spareNormal;
    }
    let u1 = this.nextFloat();
    if (u1 < 1e-12) u1 = 1e-12;
    const u2 = this.nextFloat();
    const r = Math.sqrt(-2.0 * Math.log(u1));
    const theta = TWO_PI * u2;
    this.spareNormal = r * Math.sin(theta);
    this.hasSpareNormal = true;
    return r * Math.cos(theta);
  }

  public lognormal(mu: number, sigma: number): number {
    return Math.exp(mu + sigma * this.normal());
  }

  public poisson(lambda: number): number {
    if (lambda <= 0) return 0;
    if (lambda > 28) {
      const approx = Math.round(lambda + Math.sqrt(lambda) * this.normal());
      return approx < 0 ? 0 : approx;
    }
    const lim = Math.exp(-lambda);
    let k = 0;
    let p = 1.0;
    do {
      k++;
      p *= this.nextFloat();
    } while (p > lim && k < 256);
    return k - 1;
  }

  public gamma(shape: number, scale: number): number {
    if (shape <= 0 || scale <= 0) return 0;
    if (shape < 1.0) {
      let u = this.nextFloat();
      if (u < 1e-12) u = 1e-12;
      return this.gamma(shape + 1.0, scale) * Math.pow(u, 1.0 / shape);
    }
    const d = shape - 1.0 / 3.0;
    const c = 1.0 / Math.sqrt(9.0 * d);
    for (let iter = 0; iter < 64; iter++) {
      let x = 0.0;
      let v = 0.0;
      do {
        x = this.normal();
        v = 1.0 + c * x;
      } while (v <= 0.0);
      v = v * v * v;
      let u = this.nextFloat();
      if (u < 1e-12) u = 1e-12;
      const x2 = x * x;
      if (u < 1.0 - 0.0331 * x2 * x2) {
        return d * v * scale;
      }
      if (Math.log(u) < 0.5 * x2 + d * (1.0 - v + Math.log(v))) {
        return d * v * scale;
      }
    }
    return d * scale;
  }

  public beta(alpha: number, betaParam: number): number {
    const x = this.gamma(alpha, 1.0);
    const y = this.gamma(betaParam, 1.0);
    const s = x + y;
    if (s <= 0) return 0.5;
    return x / s;
  }

  public weibull(shape: number, scale: number): number {
    let u = this.nextFloat();
    if (u < 1e-12) u = 1e-12;
    if (u > 1.0 - 1e-12) u = 1.0 - 1e-12;
    return scale * Math.pow(-Math.log(1.0 - u), 1.0 / shape);
  }

  public categorical(weights: readonly number[]): number {
    let sum = 0.0;
    for (let i = 0; i < weights.length; i++) sum += weights[i];
    if (sum <= 0) return 0;
    const target = this.nextFloat() * sum;
    let acc = 0.0;
    for (let i = 0; i < weights.length; i++) {
      acc += weights[i];
      if (target <= acc) return i;
    }
    return weights.length - 1;
  }

  // Heavy-tailed jump shock: Pareto-like tail draw triggered with probability pJump.
  public heavyTailJump(pJump: number, minMag: number, tailAlpha: number): number {
    if (this.nextFloat() >= pJump) return 0.0;
    let u = this.nextFloat();
    if (u < 1e-6) u = 1e-6;
    const raw = minMag * (Math.pow(u, -1.0 / tailAlpha) - 1.0);
    return raw > 0.65 ? 0.65 : raw;
  }
}

// Exact C FNV-1a 64-bit hasher over raw UTF-8 bytes using pure 32-bit limbs.
export class Fnv1a64 {
  private hi = 0xcbf29ce4;
  private lo = 0x84222325;

  public reset(): void {
    this.hi = 0xcbf29ce4;
    this.lo = 0x84222325;
  }

  public updateBytes(bytes: Uint8Array): void {
    let hi = this.hi;
    let lo = this.lo;
    const len = bytes.length;
    for (let i = 0; i < len; i++) {
      lo = (lo ^ bytes[i]) >>> 0;
      const lo0 = lo & 0xffff;
      const lo1 = lo >>> 16;
      const t0 = Math.imul(lo0, 0x01b3) >>> 0;
      const t1 = (Math.imul(lo1, 0x01b3) + (t0 >>> 16)) >>> 0;
      const newLo = ((t0 & 0xffff) | ((t1 & 0xffff) << 16)) >>> 0;
      const carry = t1 >>> 16;
      const newHi = (Math.imul(hi, 0x01b3) + Math.imul(lo, 0x0100) + carry) >>> 0;
      hi = newHi;
      lo = newLo;
    }
    this.hi = hi;
    this.lo = lo;
  }

  public updateAscii(text: string): void {
    let hi = this.hi;
    let lo = this.lo;
    const len = text.length;
    for (let i = 0; i < len; i++) {
      const code = text.charCodeAt(i);
      lo = (lo ^ (code & 0xff)) >>> 0;
      const lo0 = lo & 0xffff;
      const lo1 = lo >>> 16;
      const t0 = Math.imul(lo0, 0x01b3) >>> 0;
      const t1 = (Math.imul(lo1, 0x01b3) + (t0 >>> 16)) >>> 0;
      const newLo = ((t0 & 0xffff) | ((t1 & 0xffff) << 16)) >>> 0;
      const carry = t1 >>> 16;
      const newHi = (Math.imul(hi, 0x01b3) + Math.imul(lo, 0x0100) + carry) >>> 0;
      hi = newHi;
      lo = newLo;
    }
    this.hi = hi;
    this.lo = lo;
  }

  public digestHex(): string {
    const h = this.hi.toString(16).padStart(8, "0");
    const l = this.lo.toString(16).padStart(8, "0");
    return h + l;
  }
}

export function fnv1a64String(text: string): string {
  const hasher = new Fnv1a64();
  hasher.updateBytes(Buffer.from(text, "utf8"));
  return hasher.digestHex();
}

// Locale-independent deterministic integer and fixed-decimal formatters for CSV.
export function fmtInt(value: number): string {
  if (!Number.isFinite(value)) {
    throw new Error(`Non-finite integer in CSV formatter: ${String(value)}`);
  }
  const rounded = Math.round(value);
  if (rounded === 0) return "0";
  return String(rounded);
}

export function fmtFixed(value: number, decimals: number): string {
  if (!Number.isFinite(value)) {
    throw new Error(`Non-finite float in CSV formatter: ${String(value)}`);
  }
  const scale = decimals === 6 ? 1000000 : decimals === 4 ? 10000 : Math.pow(10, decimals);
  const neg = value < 0;
  const scaled = Math.round(Math.abs(value) * scale);
  if (scaled === 0) {
    return decimals === 0 ? "0" : "0." + "0".repeat(decimals);
  }
  const intPart = Math.floor(scaled / scale);
  const fracPart = scaled - intPart * scale;
  const sign = neg ? "-" : "";
  if (decimals === 0) return sign + String(intPart);
  return sign + String(intPart) + "." + String(fracPart).padStart(decimals, "0");
}

export function fmtSci(value: number, sigDigits = 12): string {
  if (!Number.isFinite(value)) {
    throw new Error(`Non-finite float in scientific formatter: ${String(value)}`);
  }
  if (value === 0) return "0.000000000000e+0";
  return value.toExponential(sigDigits);
}

// Deterministic 32-bit pair noise mixing (i, j, scenario) via Math.imul.
export function pairHashNoise32(i: number, j: number, scenarioSeed: number): number {
  let h = (Math.imul(i + 1, 2246822519) ^ Math.imul(j + 1, 3266489917) ^ scenarioSeed) | 0;
  h = Math.imul(h ^ (h >>> 15), 668265263);
  h = Math.imul(h ^ (h >>> 13), 374761393);
  return (h ^ (h >>> 16)) >>> 0;
}
