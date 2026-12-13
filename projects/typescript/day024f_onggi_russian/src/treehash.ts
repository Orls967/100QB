// FNV-1a 64-bit tree hashing using Uint32 pairs (TS-05, TS-06) + IEEE-754 big-endian hex formatter.

const FNV_OFFSET_HI = 0xcbf29ce4;
const FNV_OFFSET_LO = 0x84222325;

// Multiply 64-bit (hi, lo) by FNV prime 0x00000100_000001b3 = 2^40 + 0x1b3 without BigInt.
function mulFnvPrime(hi: number, lo: number, out: Uint32Array): void {
  const a0 = lo & 0xffff;
  const a1 = lo >>> 16;
  const a2 = hi & 0xffff;
  const a3 = hi >>> 16;
  const p = 0x1b3;

  let c0 = Math.imul(a0, p) >>> 0;
  let c1 = (c0 >>> 16) + (Math.imul(a1, p) >>> 0);
  c0 &= 0xffff;

  let c2 = (c1 >>> 16) + (Math.imul(a2, p) >>> 0) + ((a0 << 8) & 0xffff);
  c1 &= 0xffff;

  const c3 = ((c2 >>> 16) + (Math.imul(a3, p) >>> 0) + (a0 >>> 8) + ((a1 << 8) & 0xffff)) & 0xffff;
  c2 &= 0xffff;

  out[0] = ((c3 << 16) | c2) >>> 0;
  out[1] = ((c1 << 16) | c0) >>> 0;
}

const HEX_CHARS = '0123456789abcdef';
const dblBuf = new ArrayBuffer(8);
const dblView = new DataView(dblBuf);

export function doubleToHexBE(x: number): string {
  const v = Object.is(x, -0) ? 0.0 : x;
  dblView.setFloat64(0, v, false);
  const hi = dblView.getUint32(0, false);
  const lo = dblView.getUint32(4, false);
  return hi.toString(16).padStart(8, '0') + lo.toString(16).padStart(8, '0');
}

export function digestPairToHex(hi: number, lo: number): string {
  return (hi >>> 0).toString(16).padStart(8, '0') + (lo >>> 0).toString(16).padStart(8, '0');
}

export class Fnv1a64 {
  hi = FNV_OFFSET_HI;
  lo = FNV_OFFSET_LO;
  private readonly tmp = new Uint32Array(2);

  reset(): void {
    this.hi = FNV_OFFSET_HI;
    this.lo = FNV_OFFSET_LO;
  }

  updateByte(b: number): void {
    this.lo = (this.lo ^ (b & 0xff)) >>> 0;
    mulFnvPrime(this.hi, this.lo, this.tmp);
    this.hi = this.tmp[0];
    this.lo = this.tmp[1];
  }

  updateAscii(s: string): void {
    for (let i = 0; i < s.length; i++) {
      this.lo = (this.lo ^ (s.charCodeAt(i) & 0xff)) >>> 0;
      mulFnvPrime(this.hi, this.lo, this.tmp);
      this.hi = this.tmp[0];
      this.lo = this.tmp[1];
    }
  }

  updateU64BE(hi: number, lo: number): void {
    this.updateByte((hi >>> 24) & 0xff);
    this.updateByte((hi >>> 16) & 0xff);
    this.updateByte((hi >>> 8) & 0xff);
    this.updateByte(hi & 0xff);
    this.updateByte((lo >>> 24) & 0xff);
    this.updateByte((lo >>> 16) & 0xff);
    this.updateByte((lo >>> 8) & 0xff);
    this.updateByte(lo & 0xff);
  }

  updateDoubleHex(x: number): void {
    const v = Object.is(x, -0) ? 0.0 : x;
    dblView.setFloat64(0, v, false);
    const hi = dblView.getUint32(0, false);
    const lo = dblView.getUint32(4, false);
    for (let shift = 28; shift >= 0; shift -= 4) {
      this.updateByte(HEX_CHARS.charCodeAt((hi >>> shift) & 0xf));
    }
    for (let shift = 28; shift >= 0; shift -= 4) {
      this.updateByte(HEX_CHARS.charCodeAt((lo >>> shift) & 0xf));
    }
  }

  updateIntDecimal(n: number): void {
    this.updateAscii(String(n));
  }

  hex(): string {
    return digestPairToHex(this.hi, this.lo);
  }
}

export function combineDigestsBE(pairs: Uint32Array, count: number): [number, number] {
  const h = new Fnv1a64();
  for (let i = 0; i < count; i++) {
    h.updateU64BE(pairs[i * 2], pairs[i * 2 + 1]);
  }
  return [h.hi, h.lo];
}

// Standard FNV-1a 64-bit test vectors: "" -> cbf29ce484222325, "foobar" -> 85944171f73967e8.
export function verifyFnv1aReferenceVectors(): boolean {
  const h = new Fnv1a64();
  if (h.hex() !== 'cbf29ce484222325') return false;
  h.updateAscii('foobar');
  if (h.hex() !== '85944171f73967e8') return false;
  h.reset();
  h.updateAscii('a');
  if (h.hex() !== 'af63dc4c8601ec8c') return false;
  return true;
}
