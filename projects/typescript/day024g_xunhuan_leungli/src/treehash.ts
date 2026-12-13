// FNV-1a 64-bit hash using Uint32 pairs + ultra-fast exact 0x100000001b3 prime multiply & binary DataView.

const FNV_OFFSET_HI = 0xcbf29ce4;
const FNV_OFFSET_LO = 0x84222325;

const hexScratchBuf = new ArrayBuffer(8);
const hexScratchView = new DataView(hexScratchBuf);

export function doubleToHexBE(x: number): string {
  const norm = x === 0 ? 0.0 : x;
  hexScratchView.setFloat64(0, norm, false);
  const hi = hexScratchView.getUint32(0, false);
  const lo = hexScratchView.getUint32(4, false);
  return hi.toString(16).padStart(8, '0') + lo.toString(16).padStart(8, '0');
}

export function digestPairToHex(hi: number, lo: number): string {
  return (hi >>> 0).toString(16).padStart(8, '0') + (lo >>> 0).toString(16).padStart(8, '0');
}

export class Fnv1a64 {
  hi: number;
  lo: number;

  constructor() {
    this.hi = FNV_OFFSET_HI;
    this.lo = FNV_OFFSET_LO;
  }

  reset(): void {
    this.hi = FNV_OFFSET_HI;
    this.lo = FNV_OFFSET_LO;
  }

  updateByte(b: number): void {
    const lo = (this.lo ^ (b & 0xff)) >>> 0;
    const hi = this.hi >>> 0;
    // Multiply (hi * 2^32 + lo) by 0x00000100_000001b3 = 2^40 + 0x1b3 (mod 2^64)
    const p0 = (lo & 0xffff) * 0x1b3;
    const p1 = (lo >>> 16) * 0x1b3 + (p0 >>> 16);
    this.lo = ((p1 << 16) | (p0 & 0xffff)) >>> 0;
    this.hi = (Math.imul(hi, 0x1b3) + (p1 >>> 16) + ((lo << 8) >>> 0)) >>> 0;
  }

  updateUint32BE(v: number): void {
    this.updateByte((v >>> 24) & 0xff);
    this.updateByte((v >>> 16) & 0xff);
    this.updateByte((v >>> 8) & 0xff);
    this.updateByte(v & 0xff);
  }

  updateUint64PairBE(hi: number, lo: number): void {
    this.updateUint32BE(hi);
    this.updateUint32BE(lo);
  }

  updateBytes(buf: Uint8Array, len = buf.length): void {
    let hi = this.hi >>> 0;
    let lo = this.lo >>> 0;
    for (let i = 0; i < len; i++) {
      lo = (lo ^ buf[i]) >>> 0;
      const p0 = (lo & 0xffff) * 0x1b3;
      const p1 = (lo >>> 16) * 0x1b3 + (p0 >>> 16);
      const nLo = ((p1 << 16) | (p0 & 0xffff)) >>> 0;
      hi = (Math.imul(hi, 0x1b3) + (p1 >>> 16) + ((lo << 8) >>> 0)) >>> 0;
      lo = nLo;
    }
    this.hi = hi;
    this.lo = lo;
  }

  updateAscii(s: string): void {
    let hi = this.hi >>> 0;
    let lo = this.lo >>> 0;
    for (let i = 0; i < s.length; i++) {
      lo = (lo ^ (s.charCodeAt(i) & 0xff)) >>> 0;
      const p0 = (lo & 0xffff) * 0x1b3;
      const p1 = (lo >>> 16) * 0x1b3 + (p0 >>> 16);
      const nLo = ((p1 << 16) | (p0 & 0xffff)) >>> 0;
      hi = (Math.imul(hi, 0x1b3) + (p1 >>> 16) + ((lo << 8) >>> 0)) >>> 0;
      lo = nLo;
    }
    this.hi = hi;
    this.lo = lo;
  }

  digestHex(): string {
    return digestPairToHex(this.hi, this.lo);
  }
}

export function combineDigestsBE(pairs: Uint32Array, count: number): [number, number] {
  const h = new Fnv1a64();
  for (let i = 0; i < count; i++) {
    h.updateUint32BE(pairs[i * 2]);
    h.updateUint32BE(pairs[i * 2 + 1]);
  }
  return [h.hi, h.lo];
}

export function verifyFnv1aReferenceVectors(): boolean {
  const vectors: [string, string][] = [
    ['', 'cbf29ce484222325'],
    ['a', 'af63dc4c8601ec8c'],
    ['foobar', '85944171f73967e8'],
    ['chongo was here!\n', '46810940eff5f915'],
  ];
  const h = new Fnv1a64();
  for (const [inp, exp] of vectors) {
    h.reset();
    h.updateAscii(inp);
    if (h.digestHex() !== exp) return false;
  }
  // Verify binary 16-byte big-endian record matches BigInt FNV-1a reference
  const rec = new Uint8Array(16);
  const dv = new DataView(rec.buffer);
  dv.setUint32(0, 0x00038d7e, false);
  dv.setUint32(4, 0xa4c68000, false);
  dv.setFloat64(8, 0.123456789012345, false);
  h.reset();
  h.updateBytes(rec, 16);
  let ref = 0xcbf29ce484222325n;
  for (let i = 0; i < 16; i++) {
    ref ^= BigInt(rec[i]);
    ref = (ref * 0x100000001b3n) & 0xffffffffffffffffn;
  }
  return h.digestHex() === ref.toString(16).padStart(16, '0');
}
