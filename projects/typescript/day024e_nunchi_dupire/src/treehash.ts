// FNV-1a 64-bit tree hasher implemented with Uint32 pairs (zero BigInt in hot loops).
// Offset basis = 0xcbf29ce484222325, prime = 0x00000100000001b3.

export const FNV64_INIT_HI = 0xcbf29ce4;
export const FNV64_INIT_LO = 0x84222325;

// Multiply 64-bit (hi, lo) by FNV-1a prime 0x00000100000001b3 (= 2^40 + 0x1b3) mod 2^64.
// Since prime = (1 << 40) + 0x1b3:
//   p * x = ((x << 40) + 0x1b3 * x) mod 2^64
//   (x << 40) only contributes (lo << 8) to hi!
//   And 0x1b3 * x: lo_part = 0x1b3 * lo (exact up to 41 bits!), carry = floor((0x1b3 * lo) / 2^32).
export class Fnv1a64 {
  hi: number = FNV64_INIT_HI;
  lo: number = FNV64_INIT_LO;
  private readonly fbuf = new ArrayBuffer(8);
  private readonly dv = new DataView(this.fbuf);
  private readonly u8 = new Uint8Array(this.fbuf);
  private readonly byteScratch = new Uint8Array(256);

  reset(): void {
    this.hi = FNV64_INIT_HI;
    this.lo = FNV64_INIT_LO;
  }

  updateByte(b: number): void {
    let lo = (this.lo ^ (b & 0xff)) >>> 0;
    let hi = this.hi >>> 0;
    // Multiply (hi, lo) by 0x00000100000001b3:
    // low 32 bits of 0x1b3 * lo:
    const lo0 = lo & 0xffff;
    const lo1 = lo >>> 16;
    const p0 = lo0 * 0x1b3;
    const p1 = lo1 * 0x1b3 + (p0 >>> 16);
    const newLo = ((p1 << 16) | (p0 & 0xffff)) >>> 0;
    const carry = p1 >>> 16;
    // high 32 bits: Math.imul(hi, 0x1b3) + carry + (lo << 8)
    const newHi = (Math.imul(hi, 0x1b3) + carry + ((lo << 8) >>> 0)) >>> 0;
    this.hi = newHi;
    this.lo = newLo;
  }

  updateBytes(buf: Uint8Array, len: number): void {
    let hi = this.hi >>> 0;
    let lo = this.lo >>> 0;
    for (let i = 0; i < len; i++) {
      lo = (lo ^ buf[i]) >>> 0;
      const lo0 = lo & 0xffff;
      const lo1 = lo >>> 16;
      const p0 = lo0 * 0x1b3;
      const p1 = lo1 * 0x1b3 + (p0 >>> 16);
      const newLo = ((p1 << 16) | (p0 & 0xffff)) >>> 0;
      const carry = p1 >>> 16;
      hi = (Math.imul(hi, 0x1b3) + carry + ((lo << 8) >>> 0)) >>> 0;
      lo = newLo;
    }
    this.hi = hi;
    this.lo = lo;
  }

  updateAscii(s: string): void {
    let hi = this.hi >>> 0;
    let lo = this.lo >>> 0;
    for (let i = 0; i < s.length; i++) {
      lo = (lo ^ (s.charCodeAt(i) & 0xff)) >>> 0;
      const lo0 = lo & 0xffff;
      const lo1 = lo >>> 16;
      const p0 = lo0 * 0x1b3;
      const p1 = lo1 * 0x1b3 + (p0 >>> 16);
      const newLo = ((p1 << 16) | (p0 & 0xffff)) >>> 0;
      const carry = p1 >>> 16;
      hi = (Math.imul(hi, 0x1b3) + carry + ((lo << 8) >>> 0)) >>> 0;
      lo = newLo;
    }
    this.hi = hi;
    this.lo = lo;
  }

  // Feed decimal integer directly into FNV-1a without allocating any string.
  updateInt(val: number): void {
    let v = val;
    let len = 0;
    if (v < 0) {
      this.updateByte(45); // '-'
      v = -v;
    }
    if (v === 0) {
      this.updateByte(48); // '0'
      return;
    }
    const buf = this.byteScratch;
    while (v > 0) {
      const q = Math.floor(v / 10);
      buf[len++] = 48 + (v - q * 10);
      v = q;
    }
    // Reverse digits into hash
    let hi = this.hi >>> 0;
    let lo = this.lo >>> 0;
    for (let i = len - 1; i >= 0; i--) {
      lo = (lo ^ buf[i]) >>> 0;
      const lo0 = lo & 0xffff;
      const lo1 = lo >>> 16;
      const p0 = lo0 * 0x1b3;
      const p1 = lo1 * 0x1b3 + (p0 >>> 16);
      const newLo = ((p1 << 16) | (p0 & 0xffff)) >>> 0;
      const carry = p1 >>> 16;
      hi = (Math.imul(hi, 0x1b3) + carry + ((lo << 8) >>> 0)) >>> 0;
      lo = newLo;
    }
    this.hi = hi;
    this.lo = lo;
  }

  // Feed 16 lowercase hex digits of IEEE-754 double big-endian bits (no allocations, -0.0 -> +0.0).
  updateHexDouble(x: number): void {
    const v = x === 0.0 ? 0.0 : x;
    this.dv.setFloat64(0, v, false);
    const u8 = this.u8;
    const buf = this.byteScratch;
    for (let i = 0; i < 8; i++) {
      const b = u8[i];
      const hiNib = b >>> 4;
      const loNib = b & 0xf;
      buf[i * 2] = hiNib < 10 ? 48 + hiNib : 87 + hiNib;
      buf[i * 2 + 1] = loNib < 10 ? 48 + loNib : 87 + loNib;
    }
    this.updateBytes(buf, 16);
  }

  // Feed 8 big-endian bytes of a 64-bit digest pair (dHi, dLo).
  updateU64BE(dHi: number, dLo: number): void {
    const buf = this.byteScratch;
    buf[0] = (dHi >>> 24) & 0xff;
    buf[1] = (dHi >>> 16) & 0xff;
    buf[2] = (dHi >>> 8) & 0xff;
    buf[3] = dHi & 0xff;
    buf[4] = (dLo >>> 24) & 0xff;
    buf[5] = (dLo >>> 16) & 0xff;
    buf[6] = (dLo >>> 8) & 0xff;
    buf[7] = dLo & 0xff;
    this.updateBytes(buf, 8);
  }

  toHex(): string {
    return (this.hi >>> 0).toString(16).padStart(8, '0') + (this.lo >>> 0).toString(16).padStart(8, '0');
  }
}

export function combineDigestPairsBE(pairs: Uint32Array, count: number): [number, number] {
  const h = new Fnv1a64();
  for (let i = 0; i < count; i++) {
    h.updateU64BE(pairs[i * 2], pairs[i * 2 + 1]);
  }
  return [h.hi, h.lo];
}

export function combineFourBE(
  aHi: number, aLo: number,
  bHi: number, bLo: number,
  cHi: number, cLo: number,
  dHi: number, dLo: number,
): [number, number] {
  const h = new Fnv1a64();
  h.updateU64BE(aHi, aLo);
  h.updateU64BE(bHi, bLo);
  h.updateU64BE(cHi, cLo);
  h.updateU64BE(dHi, dLo);
  return [h.hi, h.lo];
}

export function digestPairToHex(hi: number, lo: number): string {
  return (hi >>> 0).toString(16).padStart(8, '0') + (lo >>> 0).toString(16).padStart(8, '0');
}
