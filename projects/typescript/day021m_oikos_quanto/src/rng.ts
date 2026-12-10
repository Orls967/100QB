const MASK64 = 0xffffffffffffffffn;

export class SplitMix64 {
  private state: bigint;

  constructor(seed: bigint | number) {
    this.state = BigInt(seed) & MASK64;
  }

  nextU64(): bigint {
    this.state = (this.state + 0x9e3779b97f4a7c15n) & MASK64;
    let z = this.state;
    z = ((z ^ (z >> 30n)) * 0xbf58476d1ce4e5b9n) & MASK64;
    z = ((z ^ (z >> 27n)) * 0x94d049bb133111ebn) & MASK64;
    return (z ^ (z >> 31n)) & MASK64;
  }
}

function rotl64(x: bigint, k: bigint): bigint {
  return ((x << k) | (x >> (64n - k))) & MASK64;
}

export class Xoshiro256PP {
  private s0: bigint;
  private s1: bigint;
  private s2: bigint;
  private s3: bigint;
  private hasSpare = false;
  private spare = 0.0;

  constructor(seed: bigint | number) {
    const sm = new SplitMix64(seed);
    this.s0 = sm.nextU64();
    this.s1 = sm.nextU64();
    this.s2 = sm.nextU64();
    this.s3 = sm.nextU64();
  }

  nextU64(): bigint {
    const result = (rotl64((this.s0 + this.s3) & MASK64, 23n) + this.s0) & MASK64;
    const t = (this.s1 << 17n) & MASK64;

    this.s2 ^= this.s0;
    this.s3 ^= this.s1;
    this.s1 ^= this.s2;
    this.s0 ^= this.s3;
    this.s2 ^= t;
    this.s3 = rotl64(this.s3, 45n);

    return result;
  }

  nextUniform(): number {
    const u53 = Number(this.nextU64() >> 11n);
    return (u53 + 0.5) * 1.1102230246251565e-16;
  }

  nextNormal(): number {
    if (this.hasSpare) {
      this.hasSpare = false;
      return this.spare;
    }
    while (true) {
      const u1 = 2.0 * this.nextUniform() - 1.0;
      const u2 = 2.0 * this.nextUniform() - 1.0;
      const r2 = u1 * u1 + u2 * u2;
      if (r2 > 0.0 && r2 < 1.0) {
        const scale = Math.sqrt((-2.0 * Math.log(r2)) / r2);
        this.spare = u2 * scale;
        this.hasSpare = true;
        return u1 * scale;
      }
    }
  }

  fillNormals(out: Float64Array): void {
    for (let i = 0; i < out.length; i++) {
      out[i] = this.nextNormal();
    }
  }
}

export function deriveSeed(baseSeed: bigint | number, taskId: number, repId: number, salt = 0): bigint {
  const b = BigInt(baseSeed) & MASK64;
  const t = BigInt(taskId) & MASK64;
  const r = BigInt(repId) & MASK64;
  const s = BigInt(salt) & MASK64;
  const sm1 = new SplitMix64(b ^ ((t * 0x9e3779b97f4a7c15n) & MASK64));
  const h1 = sm1.nextU64() ^ ((r * 0xbf58476d1ce4e5b9n) & MASK64);
  const sm2 = new SplitMix64(h1 ^ ((s * 0x94d049bb133111ebn) & MASK64));
  return sm2.nextU64();
}

export function fnv1a64(bytes: Uint8Array): bigint {
  let h = 14695981039346656037n;
  const prime = 1099511628211n;
  for (let i = 0; i < bytes.length; i++) {
    h ^= BigInt(bytes[i]);
    h = (h * prime) & MASK64;
  }
  return h;
}

export function fnv1a64Hex(text: string): string {
  const bytes = new TextEncoder().encode(text);
  const h = fnv1a64(bytes);
  return `0x${h.toString(16).padStart(16, "0")}`;
}
