/**
 * Deterministic 32-bit xoshiro128++ PRNG, SplitMix32 seeder, FNV-1a 64-bit hasher,
 * and statistical distribution samplers (Gamma, Beta, LogNormal, Poisson, Normal).
 * Zero Math.random, zero Date.now, zero BigInt in hot loops.
 */

const INV_2_32 = 1 / 4294967296;
const INV_2_53 = 1 / 9007199254740992;

export function splitmix32(seed: number): () => number {
  let state = seed >>> 0;
  return (): number => {
    state = (state + 0x9e3779b9) >>> 0;
    let z = state;
    z = Math.imul(z ^ (z >>> 16), 0x85ebca6b) >>> 0;
    z = Math.imul(z ^ (z >>> 13), 0xc2b2ae35) >>> 0;
    return (z ^ (z >>> 16)) >>> 0;
  };
}

export function rotl32(x: number, k: number): number {
  return ((x << k) | (x >>> (32 - k))) >>> 0;
}

export function pairHashU32(a: number, b: number, seed: number): number {
  let h = (seed ^ 0x811c9dc5) >>> 0;
  h = Math.imul(h ^ (a >>> 0), 0x01000193) >>> 0;
  h = Math.imul(h ^ (b >>> 0), 0x01000193) >>> 0;
  h ^= h >>> 16;
  h = Math.imul(h, 0x85ebca6b) >>> 0;
  h ^= h >>> 13;
  h = Math.imul(h, 0xc2b2ae35) >>> 0;
  return (h ^ (h >>> 16)) >>> 0;
}

export function deriveScenarioSeed(baseSeed: number, scenarioIdx: number, repIdx: number): number {
  const h1 = pairHashU32(baseSeed, scenarioIdx + 1, 0x9e3779b9);
  return pairHashU32(h1, repIdx + 17, 0x7f4a7c15);
}

export class Rng {
  private s0: number;
  private s1: number;
  private s2: number;
  private s3: number;
  private hasSpare: boolean = false;
  private spare: number = 0;

  constructor(seed: number) {
    const sm = splitmix32(seed ^ 0x6a09e667);
    this.s0 = sm() || 1;
    this.s1 = sm() || 2;
    this.s2 = sm() || 3;
    this.s3 = sm() || 4;
    // Warm up 4 rounds
    for (let i = 0; i < 4; i++) {
      this.nextU32();
    }
  }

  nextU32(): number {
    const result = (rotl32((this.s0 + this.s3) >>> 0, 7) + this.s0) >>> 0;
    const t = (this.s1 << 9) >>> 0;
    this.s2 = (this.s2 ^ this.s0) >>> 0;
    this.s3 = (this.s3 ^ this.s1) >>> 0;
    this.s1 = (this.s1 ^ this.s2) >>> 0;
    this.s0 = (this.s0 ^ this.s3) >>> 0;
    this.s2 = (this.s2 ^ t) >>> 0;
    this.s3 = rotl32(this.s3, 11);
    return result;
  }

  nextFloat(): number {
    const hi = this.nextU32() >>> 5;
    const lo = this.nextU32() >>> 6;
    return (hi * 67108864 + lo) * INV_2_53;
  }

  nextFloatFast(): number {
    return (this.nextU32() + 0.5) * INV_2_32;
  }

  nextInt(bound: number): number {
    if (bound <= 1) return 0;
    return Math.floor(this.nextFloatFast() * bound);
  }

  normal(mean: number = 0, std: number = 1): number {
    if (this.hasSpare) {
      this.hasSpare = false;
      return mean + std * this.spare;
    }
    let u = 0;
    let v = 0;
    let s = 0;
    do {
      u = this.nextFloat() * 2 - 1;
      v = this.nextFloat() * 2 - 1;
      s = u * u + v * v;
    } while (s >= 1 || s === 0);
    const mul = Math.sqrt((-2.0 * Math.log(s)) / s);
    this.spare = v * mul;
    this.hasSpare = true;
    return mean + std * (u * mul);
  }

  gamma(shape: number, scale: number = 1): number {
    if (shape <= 0) return 0;
    if (shape < 1) {
      const u = Math.max(1e-12, this.nextFloat());
      return this.gamma(shape + 1, scale) * Math.pow(u, 1 / shape);
    }
    const d = shape - 1 / 3;
    const c = 1 / Math.sqrt(9 * d);
    while (true) {
      const x = this.normal(0, 1);
      const v0 = 1 + c * x;
      if (v0 <= 0) continue;
      const v = v0 * v0 * v0;
      const u = this.nextFloat();
      if (u < 1 - 0.0331 * x * x * x * x) {
        return d * v * scale;
      }
      if (Math.log(Math.max(1e-12, u)) < 0.5 * x * x + d * (1 - v + Math.log(v))) {
        return d * v * scale;
      }
    }
  }

  beta(alpha: number, betaParam: number): number {
    const x = this.gamma(alpha, 1);
    const y = this.gamma(betaParam, 1);
    const sum = x + y;
    if (sum <= 0) return 0.5;
    return x / sum;
  }

  lognormal(mu: number, sigma: number): number {
    return Math.exp(this.normal(mu, sigma));
  }

  poisson(lambda: number): number {
    if (lambda <= 0) return 0;
    if (lambda < 30) {
      const l = Math.exp(-lambda);
      let k = 0;
      let p = 1;
      do {
        k++;
        p *= this.nextFloat();
      } while (p > l);
      return k - 1;
    }
    // Normal approximation for larger lambda, clamped >= 0
    const z = this.normal(lambda, Math.sqrt(lambda));
    return Math.max(0, Math.round(z));
  }
}

/**
 * Pure 32-bit arithmetic implementation of 64-bit FNV-1a hash
 * (offset basis 0xcbf29ce484222325, prime 0x100000001b3).
 */
export class Fnv1a64 {
  private lo: number = 0x84222325;
  private hi: number = 0xcbf29ce4;
  private readonly f64Buf = new ArrayBuffer(8);
  private readonly f64View = new DataView(this.f64Buf);

  reset(): void {
    this.lo = 0x84222325;
    this.hi = 0xcbf29ce4;
  }

  updateByte(b: number): void {
    this.lo = (this.lo ^ (b & 0xff)) >>> 0;
    // Multiply 64-bit (hi, lo) by 0x100000001b3 = (0x100 << 32) + 0x1b3
    const lo16 = this.lo & 0xffff;
    const hi16 = this.lo >>> 16;
    const p0 = Math.imul(lo16, 0x01b3);
    const p1 = Math.imul(hi16, 0x01b3) + (p0 >>> 16);
    const newLo = ((p1 << 16) | (p0 & 0xffff)) >>> 0;
    const carry = p1 >>> 16;
    const newHi = (Math.imul(this.hi, 0x01b3) + Math.imul(this.lo, 0x0100) + carry) >>> 0;
    this.lo = newLo;
    this.hi = newHi;
  }

  updateBytes(bytes: Uint8Array): void {
    for (let i = 0; i < bytes.length; i++) {
      this.updateByte(bytes[i]);
    }
  }

  updateString(str: string): void {
    for (let i = 0; i < str.length; i++) {
      const code = str.charCodeAt(i);
      if (code < 0x80) {
        this.updateByte(code);
      } else if (code < 0x800) {
        this.updateByte(0xc0 | (code >> 6));
        this.updateByte(0x80 | (code & 0x3f));
      } else {
        this.updateByte(0xe0 | (code >> 12));
        this.updateByte(0x80 | ((code >> 6) & 0x3f));
        this.updateByte(0x80 | (code & 0x3f));
      }
    }
  }

  updateU32(val: number): void {
    this.updateByte(val & 0xff);
    this.updateByte((val >>> 8) & 0xff);
    this.updateByte((val >>> 16) & 0xff);
    this.updateByte((val >>> 24) & 0xff);
  }

  updateF64(val: number): void {
    this.f64View.setFloat64(0, val, true);
    this.updateU32(this.f64View.getUint32(0, true));
    this.updateU32(this.f64View.getUint32(4, true));
  }

  hex(): string {
    const hiHex = this.hi.toString(16).padStart(8, "0");
    const loHex = this.lo.toString(16).padStart(8, "0");
    return hiHex + loHex;
  }
}

export function fnv1a64String(s: string): string {
  const h = new Fnv1a64();
  h.updateString(s);
  return h.hex();
}
