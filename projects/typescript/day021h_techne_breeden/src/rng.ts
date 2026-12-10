// Deterministic SplitMix64 -> xoshiro256++ PRNG using BigInt (TS-05).

const MASK64 = 0xffffffffffffffffn;

export class SplitMix64 {
  private state: bigint;

  constructor(seed: bigint) {
    this.state = seed & MASK64;
  }

  nextU64(): bigint {
    this.state = (this.state + 0x9e3779b97f4a7c15n) & MASK64;
    let z = this.state;
    z = ((z ^ (z >> 30n)) * 0xbf58476d1ce4e5b9n) & MASK64;
    z = ((z ^ (z >> 27n)) * 0x94d049bb133111ebn) & MASK64;
    return (z ^ (z >> 31n)) & MASK64;
  }
}

export class Xoshiro256PP {
  private s0: bigint;
  private s1: bigint;
  private s2: bigint;
  private s3: bigint;
  private hasSpare = false;
  private spare = 0.0;

  constructor(seed: bigint) {
    const sm = new SplitMix64(seed);
    this.s0 = sm.nextU64();
    this.s1 = sm.nextU64();
    this.s2 = sm.nextU64();
    this.s3 = sm.nextU64();
  }

  private rotl(x: bigint, k: bigint): bigint {
    return ((x << k) | (x >> (64n - k))) & MASK64;
  }

  nextU64(): bigint {
    const sum = (this.s0 + this.s3) & MASK64;
    const result = (this.rotl(sum, 23n) + this.s0) & MASK64;
    const t = (this.s1 << 17n) & MASK64;

    this.s2 ^= this.s0;
    this.s3 ^= this.s1;
    this.s1 ^= this.s2;
    this.s0 ^= this.s3;

    this.s2 ^= t;
    this.s3 = this.rotl(this.s3, 45n);
    return result;
  }

  nextUniform(): number {
    const u = Number(this.nextU64() >> 11n);
    return (u + 0.5) * 2 ** -53;
  }

  nextNormal(): number {
    if (this.hasSpare) {
      this.hasSpare = false;
      return this.spare;
    }
    while (true) {
      const u = 2.0 * this.nextUniform() - 1.0;
      const v = 2.0 * this.nextUniform() - 1.0;
      const s = u * u + v * v;
      if (s >= 1.0 || s <= 0.0) continue;
      const mul = Math.sqrt((-2.0 * Math.log(s)) / s);
      this.spare = v * mul;
      this.hasSpare = true;
      return u * mul;
    }
  }
}

export function deriveSeed(baseSeed: bigint, ...parts: Array<number | string>): bigint {
  let h = baseSeed ^ 0x9e3779b97f4a7c15n;
  for (const p of parts) {
    const s = String(p);
    for (let i = 0; i < s.length; i++) {
      h ^= BigInt(s.charCodeAt(i));
      h = (h * 0x100000001b3n) & MASK64;
    }
    h ^= 0xbf58476d1ce4e5b9n;
    h = (h * 0x94d049bb133111ebn) & MASK64;
  }
  return new SplitMix64(h).nextU64();
}
