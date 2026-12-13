// Allocation-free complex-step differentiation for Anchor A10:
// Evaluates d V_b(1) / d b at b = b* using preallocated Float64Array complex pairs (h = 1e-30).

export class ComplexWorkspace {
  // Slots (re, im) at indices [2*slot, 2*slot+1]
  readonly buf = new Float64Array(16);

  // Complex log(z) where z = re + i*im (re > 0) -> writes into slot outSlot.
  cLog(re: number, im: number, outSlot: number): void {
    const r = Math.hypot(re, im);
    this.buf[outSlot * 2] = Math.log(r);
    this.buf[outSlot * 2 + 1] = Math.atan2(im, re);
  }

  // Complex exp(re + i*im) -> writes into slot outSlot.
  cExp(re: number, im: number, outSlot: number): void {
    const e = Math.exp(re);
    this.buf[outSlot * 2] = e * Math.cos(im);
    this.buf[outSlot * 2 + 1] = e * Math.sin(im);
  }

  // Complex division (aRe + i*aIm) / (bRe + i*bIm) -> writes into slot outSlot.
  cDiv(aRe: number, aIm: number, bRe: number, bIm: number, outSlot: number): void {
    const denom = bRe * bRe + bIm * bIm;
    this.buf[outSlot * 2] = (aRe * bRe + aIm * bIm) / denom;
    this.buf[outSlot * 2 + 1] = (aIm * bRe - aRe * bIm) / denom;
  }

  // Complex-step derivative d V_b(1) / d b at b = bStar with step h = 1e-30.
  // V_b(1) = (gamma2 - gamma1) / (gamma2 * exp((gamma1 - 1) * ln(b)) + (-gamma1) * exp(u2 * ln(b)))
  evalPolicyDerivAtB(gamma1: number, gamma2: number, u2: number, bStar: number, h = 1e-30): number {
    // slot 0: y = ln(bStar + i*h)
    this.cLog(bStar, h, 0);
    const yRe = this.buf[0];
    const yIm = this.buf[1];

    // slot 1: exp((gamma1 - 1) * y)
    const gm1 = gamma1 - 1.0;
    this.cExp(gm1 * yRe, gm1 * yIm, 1);
    // slot 2: exp(u2 * y)
    this.cExp(u2 * yRe, u2 * yIm, 2);

    const dRe = gamma2 * this.buf[2] + (-gamma1) * this.buf[4];
    const dIm = gamma2 * this.buf[3] + (-gamma1) * this.buf[5];

    // slot 3: (gamma2 - gamma1) / D
    this.cDiv(gamma2 - gamma1, 0.0, dRe, dIm, 3);
    return this.buf[7] / h;
  }
}
