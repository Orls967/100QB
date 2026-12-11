export const FNV1A_OFFSET_HI = 0xcbf29ce4;
export const FNV1A_OFFSET_LO = 0x84222325;

export class Fnv1a64 {
  private hi: number = FNV1A_OFFSET_HI;
  private lo: number = FNV1A_OFFSET_LO;

  updateByte(b: number): void {
    this.lo = (this.lo ^ (b & 0xff)) >>> 0;
    // 64-bit multiply by FNV prime 0x00000100_000001b3 = (2^40 + 2^8 + 0xb3)
    const pLo = Math.imul(this.lo, 0x01b3) >>> 0;
    const carry = ((this.lo * 0x01b3) / 4294967296) >>> 0;
    const pHi = ((Math.imul(this.hi, 0x01b3) + ((this.lo << 8) >>> 0) + carry) >>> 0);
    this.lo = pLo;
    this.hi = pHi;
  }

  updateStr(s: string): void {
    for (let i = 0; i < s.length; i++) {
      this.updateByte(s.charCodeAt(i));
    }
  }

  hex(): string {
    return this.hi.toString(16).padStart(8, "0") + this.lo.toString(16).padStart(8, "0");
  }
}

function splitMix64Next(state: { lo: number; hi: number }): [number, number] {
  const newLo = (state.lo + 0x7f4a7c15) >>> 0;
  const carry = newLo < state.lo ? 1 : 0;
  state.lo = newLo;
  state.hi = (state.hi + 0x9e3779b9 + carry) >>> 0;

  let zLo = state.lo;
  let zHi = state.hi;
  // z ^= z >>> 30
  zLo = (zLo ^ ((zLo >>> 30) | (zHi << 2))) >>> 0;
  zHi = (zHi ^ (zHi >>> 30)) >>> 0;
  // * 0xbf58476d1ce4e5b9 (approx via 32-bit safe ops)
  const m1Lo = Math.imul(zLo, 0x1ce4e5b9) >>> 0;
  const m1Hi = (Math.imul(zHi, 0x1ce4e5b9) + Math.imul(zLo, 0xbf58476d)) >>> 0;
  zLo = m1Lo;
  zHi = m1Hi;
  zLo = (zLo ^ ((zLo >>> 27) | (zHi << 5))) >>> 0;
  zHi = (zHi ^ (zHi >>> 27)) >>> 0;
  const m2Lo = Math.imul(zLo, 0x133111eb) >>> 0;
  const m2Hi = (Math.imul(zHi, 0x133111eb) + Math.imul(zLo, 0x94d049bb)) >>> 0;
  zLo = (m2Lo ^ ((m2Lo >>> 31) | (m2Hi << 1))) >>> 0;
  zHi = (m2Hi ^ (m2Hi >>> 31)) >>> 0;
  return [zLo, zHi];
}

export class Xoshiro256PP {
  private sLo = new Uint32Array(4);
  private sHi = new Uint32Array(4);

  constructor(seedLo: number, seedHi: number = 0x20261211) {
    const st = { lo: seedLo >>> 0, hi: seedHi >>> 0 };
    for (let i = 0; i < 4; i++) {
      const [lo, hi] = splitMix64Next(st);
      this.sLo[i] = lo;
      this.sHi[i] = hi;
    }
  }

  nextU32Pair(): [number, number] {
    const sumLo = (this.sLo[0] + this.sLo[3]) >>> 0;
    const sumHi = (this.sHi[0] + this.sHi[3] + (sumLo < this.sLo[0] ? 1 : 0)) >>> 0;
    // rotl64(sum, 23)
    const rLo = ((sumLo << 23) | (sumHi >>> 9)) >>> 0;
    const rHi = ((sumHi << 23) | (sumLo >>> 9)) >>> 0;
    const resLo = (rLo + this.sLo[0]) >>> 0;
    const resHi = (rHi + this.sHi[0] + (resLo < rLo ? 1 : 0)) >>> 0;

    const tLo = (this.sLo[1] << 17) >>> 0;
    const tHi = ((this.sHi[1] << 17) | (this.sLo[1] >>> 15)) >>> 0;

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

    const old3Lo = this.sLo[3];
    const old3Hi = this.sHi[3];
    this.sLo[3] = ((old3Lo << 45) | (old3Hi >>> 19)) >>> 0;
    this.sHi[3] = ((old3Hi << 45) | (old3Lo >>> 19)) >>> 0;
    // Note: in JS bitshifts are mod 32, so rotl64 by 45 = rotl64 by (32+13):
    this.sLo[3] = ((old3Hi << 13) | (old3Lo >>> 19)) >>> 0;
    this.sHi[3] = ((old3Lo << 13) | (old3Hi >>> 19)) >>> 0;

    return [resLo, resHi];
  }

  uniform01(): number {
    const [lo, hi] = this.nextU32Pair();
    const top21 = hi >>> 11;
    return (top21 * 4294967296.0 + lo) / 9007199254740992.0;
  }

  normal01(): number {
    let u1 = this.uniform01();
    if (u1 < 1e-15) u1 = 1e-15;
    const u2 = this.uniform01();
    return Math.sqrt(-2.0 * Math.log(u1)) * Math.cos(6.28318530717958647692 * u2);
  }
}

export function normalCdf(x: number): number {
  const z = x * 0.7071067811865475;
  const t = 1.0 / (1.0 + 0.3275911 * Math.abs(z));
  const poly =
    t * (0.254829592 + t * (-0.284496736 + t * (1.421413741 + t * (-1.453152027 + t * 1.061405429))));
  const erfcAbs = poly * Math.exp(-z * z);
  return z >= 0 ? 1.0 - 0.5 * erfcAbs : 0.5 * erfcAbs;
}

export function invNormalCdf(p: number): number {
  if (p <= 0.0) return -1e300;
  if (p >= 1.0) return 1e300;
  const a1 = -3.969683028665376e1;
  const a2 = 2.209460984245205e2;
  const a3 = -2.759285104469687e2;
  const a4 = 1.38357751867269e2;
  const a5 = -3.066479806614716e1;
  const a6 = 2.506628277459239;
  const b1 = -5.447609879822406e1;
  const b2 = 1.615858368580409e2;
  const b3 = -1.556989798598866e2;
  const b4 = 6.680131188771972e1;
  const b5 = -1.328068155288572e1;
  const c1 = -7.784894002430293e-3;
  const c2 = -3.223964580411365e-1;
  const c3 = -2.400758277161838;
  const c4 = -2.549732539343734;
  const c5 = 4.374664141464968;
  const c6 = 2.938163982698783;
  const d1 = 7.784695709041462e-3;
  const d2 = 3.224671290700398e-1;
  const d3 = 2.445134137142996;
  const d4 = 3.754408661907416;

  let x = 0.0;
  if (p < 0.02425) {
    const q = Math.sqrt(-2.0 * Math.log(p));
    x = (((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) / ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
  } else if (p <= 1.0 - 0.02425) {
    const q = p - 0.5;
    const r = q * q;
    x = ((((((a1 * r + a2) * r + a3) * r + a4) * r + a5) * r + a6) * q) / (((((b1 * r + b2) * r + b3) * r + b4) * r + b5) * r + 1.0);
  } else {
    const q = Math.sqrt(-2.0 * Math.log(1.0 - p));
    x = -(((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) / ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
  }
  for (let i = 0; i < 2; i++) {
    const err = normalCdf(x) - p;
    const pdf = 0.39894228040143267794 * Math.exp(-0.5 * x * x);
    const u = err / pdf;
    x -= u / (1.0 + 0.5 * x * u);
  }
  return x;
}

export function fmtFixed(v: number, decimals: number = 6): string {
  if (!Number.isFinite(v)) return "0";
  const s = v.toFixed(decimals);
  if (s.startsWith("-")) {
    let allZero = true;
    for (let i = 1; i < s.length; i++) {
      if (s[i] !== "0" && s[i] !== ".") {
        allZero = false;
        break;
      }
    }
    if (allZero) return s.slice(1);
  }
  return s;
}

export function fmtSci(v: number, sig: number = 12): string {
  if (!Number.isFinite(v)) return "0.000000000000e+00";
  return v.toExponential(sig);
}
