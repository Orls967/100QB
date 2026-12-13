// Leung-Li OU fundamental increasing solution F_tilde^(j)(z) via singularity-substituted GK15
// + independent Dormand-Prince RK45 ODE integrator from left asymptotic expansion (A3)
// + independent physical-coordinate b* solver (A10).
import { adaptGK15 } from './quadrature.js';
import { logGamma } from './special.js';

export interface ScaledValue {
  val: number;
  shift: number;
}

export interface ScaledPair {
  f0: number;
  f1: number;
  shift: number;
}

export interface ScaledTriple {
  f0: number;
  f1: number;
  f2: number;
  shift: number;
}

export interface ScaledJet6 {
  f0: number;
  f1: number;
  f2: number;
  f3: number;
  f4: number;
  f5: number;
  shift: number;
}

export function scaleShift(z: number): number {
  return z > 0.0 ? 0.5 * z * z : 0.0;
}

// Evaluates F_tilde^(j)(z) * exp(-shift) where shift = max(0, z^2 / 2).
export function evalFTildeScaled(kappa: number, z: number, order = 0, rtol = 1e-14): ScaledValue {
  const alpha = kappa + order;
  const shift = scaleShift(z);
  const absZ = Math.abs(z);
  // Small u0 so |z*u| <= 0.15 on [0, u0], avoiding sharp cliff in t^(1/alpha) when alpha is small
  const u0 = Math.min(0.15, 0.15 / (1.0 + absZ));
  const invA = 1.0 / alpha;
  const tMax = Math.pow(u0, alpha);

  // Singularity-eliminated [0, u0] via u = t^(1/alpha)
  const part1 =
    invA *
    adaptGK15(
      (t: number): number => {
        if (t <= 0.0) return Math.exp(-shift);
        const u = Math.pow(t, invA);
        return Math.exp(z * u - 0.5 * u * u - shift);
      },
      0.0,
      tMax,
      rtol,
      1e-300,
      14
    );

  // Tail [u0, uMax] with geometric breakpoints near u0 + peak split for rapid GK15 convergence
  const am1 = alpha - 1.0;
  const uPeak = 0.5 * (z + Math.sqrt(z * z + 4.0 * Math.max(0.0, am1)));
  const uMax =
    z >= -1.0
      ? Math.max(u0 + 2.0, uPeak + 10.5)
      : Math.max(u0 + 0.5, Math.min(uPeak + 10.5, 45.0 / -z + 1.5));

  const tailFn = (u: number): number => Math.pow(u, am1) * Math.exp(z * u - 0.5 * u * u - shift);

  // Build ordered breakpoints: geometric ramp from u0 to 1 (smooths u^(alpha-1)) plus uPeak
  let part2 = 0.0;
  let prev = u0;
  const uRampCap = Math.min(uMax, z >= 0 ? Math.max(1.0, uPeak) : 4.0 / (1.0 + absZ));
  let bp = u0 * 4.0;
  while (bp < uRampCap) {
    part2 += adaptGK15(tailFn, prev, bp, rtol, 1e-300, 14);
    prev = bp;
    bp *= 4.0;
  }
  if (uPeak > prev && uPeak < uMax) {
    part2 += adaptGK15(tailFn, prev, uPeak, rtol, 1e-300, 14);
    prev = uPeak;
  }
  if (uMax > prev) {
    part2 += adaptGK15(tailFn, prev, uMax, rtol, 1e-300, 14);
  }

  return { val: part1 + part2, shift };
}

export function evalFTildePairScaled(kappa: number, z: number, rtol = 1e-14): ScaledPair {
  const s0 = evalFTildeScaled(kappa, z, 0, rtol);
  const s1 = evalFTildeScaled(kappa, z, 1, rtol);
  return { f0: s0.val, f1: s1.val, shift: s0.shift };
}

export function evalFTildeTripleScaled(kappa: number, z: number, rtol = 1e-14): ScaledTriple {
  const s0 = evalFTildeScaled(kappa, z, 0, rtol);
  const s1 = evalFTildeScaled(kappa, z, 1, rtol);
  const s2 = evalFTildeScaled(kappa, z, 2, rtol);
  return { f0: s0.val, f1: s1.val, f2: s2.val, shift: s0.shift };
}

export function evalFTildeJet6Scaled(kappa: number, z: number, rtol = 1e-14): ScaledJet6 {
  const s0 = evalFTildeScaled(kappa, z, 0, rtol);
  const s1 = evalFTildeScaled(kappa, z, 1, rtol);
  // Exact ODE recurrence F^(j+2) = z * F^(j+1) + (kappa + j) * F^(j)
  const f0 = s0.val;
  const f1 = s1.val;
  const f2 = z * f1 + kappa * f0;
  const f3 = z * f2 + (kappa + 1.0) * f1;
  const f4 = z * f3 + (kappa + 2.0) * f2;
  const f5 = z * f4 + (kappa + 3.0) * f3;
  return { f0, f1, f2, f3, f4, f5, shift: s0.shift };
}

// Left asymptotic series for F_tilde(z) and F_tilde'(z) at large negative z (e.g. z0 = -22):
// F_tilde(z) ~ Gamma(kappa) * |z|^{-kappa} * sum_{m=0}^M (-1)^m (kappa)_{2m} / (m! 2^m |z|^{2m})
// F_tilde'(z) ~ Gamma(kappa+1) * |z|^{-(kappa+1)} * sum_{m=0}^M (-1)^m (kappa+1)_{2m} / (m! 2^m |z|^{2m})
export function evalLeftAsymptoticPair(kappa: number, zNeg: number, terms = 14): [number, number] {
  const az = -zNeg;
  const invZ2 = 1.0 / (az * az);
  const lnGam0 = logGamma(kappa);
  const lnGam1 = logGamma(kappa + 1.0);
  const pref0 = Math.exp(lnGam0 - kappa * Math.log(az));
  const pref1 = Math.exp(lnGam1 - (kappa + 1.0) * Math.log(az));

  let s0 = 1.0;
  let t0 = 1.0;
  let s1 = 1.0;
  let t1 = 1.0;
  for (let m = 1; m <= terms; m++) {
    const k0a = kappa + 2 * m - 2;
    const k0b = kappa + 2 * m - 1;
    const next0 = (-t0 * k0a * k0b * invZ2) / (2.0 * m);
    if (Math.abs(next0) > Math.abs(t0)) break;
    t0 = next0;
    s0 += t0;
    if (Math.abs(t0) <= 1e-16 * Math.abs(s0)) break;
  }
  for (let m = 1; m <= terms; m++) {
    const k1a = kappa + 2 * m - 1;
    const k1b = kappa + 2 * m;
    const next1 = (-t1 * k1a * k1b * invZ2) / (2.0 * m);
    if (Math.abs(next1) > Math.abs(t1)) break;
    t1 = next1;
    s1 += t1;
    if (Math.abs(t1) <= 1e-16 * Math.abs(s1)) break;
  }
  return [pref0 * s0, pref1 * s1];
}

// Dormand-Prince RK45 adaptive ODE integrator for y'' = z y' + kappa y from zStart = -22
// across sorted target zPoints (left-to-right: F_tilde is the strictly dominant attracting mode).
// Returns scaled F_tilde(z_i) * exp(-scaleShift(z_i)) for each z_i in sorted zPoints.
export function evalFTildeByOdeRK45(kappa: number, zPoints: Float64Array): Float64Array {
  const nPts = zPoints.length;
  const out = new Float64Array(nPts);
  const zStart = Math.min(-22.0, zPoints[0] - 8.0);
  let [y, yp] = evalLeftAsymptoticPair(kappa, zStart, 14);
  let z = zStart;
  let logRenorm = 0.0; // true Y = y * exp(logRenorm)

  // Dormand-Prince coefficients
  const c2 = 1 / 5;
  const c3 = 3 / 10;
  const c4 = 4 / 5;
  const c5 = 8 / 9;

  const a21 = 1 / 5;
  const a31 = 3 / 40; const a32 = 9 / 40;
  const a41 = 44 / 45; const a42 = -56 / 15; const a43 = 32 / 9;
  const a51 = 19372 / 6561; const a52 = -25360 / 2187; const a53 = 64448 / 6561; const a54 = -212 / 729;
  const a61 = 9017 / 3168; const a62 = -355 / 33; const a63 = 46732 / 5247; const a64 = 49 / 176; const a65 = -5103 / 18656;

  const b1 = 35 / 384; const b3 = 500 / 1113; const b4 = 125 / 192; const b5 = -2187 / 6784; const b6 = 11 / 84;
  const e1 = b1 - 5179 / 57600;
  const e3 = b3 - 7571 / 16695;
  const e4 = b4 - 393 / 640;
  const e5 = b5 + 92097 / 339200;
  const e6 = b6 - 187 / 2100;
  const e7 = -1 / 40;

  let h = 0.05;
  const rtol = 1e-13;

  for (let idx = 0; idx < nPts; idx++) {
    const zTarget = zPoints[idx];
    while (z < zTarget - 1e-15) {
      let step = h;
      let hitTarget = false;
      if (z + step >= zTarget) {
        step = zTarget - z;
        hitTarget = true;
      }

      const k1y = yp;
      const k1p = z * yp + kappa * y;

      const z2 = z + c2 * step;
      const y2 = y + step * a21 * k1y;
      const p2 = yp + step * a21 * k1p;
      const k2y = p2;
      const k2p = z2 * p2 + kappa * y2;

      const z3 = z + c3 * step;
      const y3 = y + step * (a31 * k1y + a32 * k2y);
      const p3 = yp + step * (a31 * k1p + a32 * k2p);
      const k3y = p3;
      const k3p = z3 * p3 + kappa * y3;

      const z4 = z + c4 * step;
      const y4 = y + step * (a41 * k1y + a42 * k2y + a43 * k3y);
      const p4 = yp + step * (a41 * k1p + a42 * k2p + a43 * k3p);
      const k4y = p4;
      const k4p = z4 * p4 + kappa * y4;

      const z5 = z + c5 * step;
      const y5 = y + step * (a51 * k1y + a52 * k2y + a53 * k3y + a54 * k4y);
      const p5 = yp + step * (a51 * k1p + a52 * k2p + a53 * k3p + a54 * k4p);
      const k5y = p5;
      const k5p = z5 * p5 + kappa * y5;

      const z6 = z + step;
      const y6 = y + step * (a61 * k1y + a62 * k2y + a63 * k3y + a64 * k4y + a65 * k5y);
      const p6 = yp + step * (a61 * k1p + a62 * k2p + a63 * k3p + a64 * k4p + a65 * k5p);
      const k6y = p6;
      const k6p = z6 * p6 + kappa * y6;

      const yNext = y + step * (b1 * k1y + b3 * k3y + b4 * k4y + b5 * k5y + b6 * k6y);
      const pNext = yp + step * (b1 * k1p + b3 * k3p + b4 * k4p + b5 * k5p + b6 * k6p);

      const k7y = pNext;
      const k7p = z6 * pNext + kappa * yNext;

      const errY = Math.abs(step * (e1 * k1y + e3 * k3y + e4 * k4y + e5 * k5y + e6 * k6y + e7 * k7y));
      const errP = Math.abs(step * (e1 * k1p + e3 * k3p + e4 * k4p + e5 * k5p + e6 * k6p + e7 * k7p));
      const scY = 1e-300 + rtol * Math.max(Math.abs(y), Math.abs(yNext));
      const scP = 1e-300 + rtol * Math.max(Math.abs(yp), Math.abs(pNext));
      const errNorm = Math.max(errY / scY, errP / scP);

      if (errNorm <= 1.0 || step <= 1e-12) {
        z = hitTarget ? zTarget : z + step;
        y = yNext;
        yp = pNext;
        // Periodically renormalize y to avoid overflow for large positive z
        if (Math.abs(y) > 1e50 || Math.abs(y) < 1e-50) {
          const ly = Math.log(Math.abs(y));
          const inv = Math.exp(-ly);
          y *= inv;
          yp *= inv;
          logRenorm += ly;
        }
        if (!hitTarget) {
          const fac = errNorm === 0 ? 5.0 : Math.min(5.0, Math.max(0.2, 0.9 * Math.pow(errNorm, -0.2)));
          h = Math.min(0.5, step * fac);
        }
      } else {
        const fac = Math.max(0.1, 0.9 * Math.pow(errNorm, -0.25));
        h = step * fac;
      }
    }
    const sh = scaleShift(zTarget);
    out[idx] = y * Math.exp(logRenorm - sh);
  }
  return out;
}

// Completely independent physical-coordinate F(x), F'(x) and Brent solver for b* (A10).
// Directly integrates F_phys(x) = int_0^inf v^(r/mu - 1) exp(v * (x - theta) - sigma^2 v^2 / (4 mu)) dv
// without invoking the dimensionless class table.
export function solvePhysicalBStarDirect(
  mu: number,
  sigma2: number,
  r: number,
  theta: number,
  c: number
): number {
  const alpha0 = r / mu;
  const quadCoeff = sigma2 / (4.0 * mu); // exp(v*(x - theta) - quadCoeff * v^2)
  const sqrt2q = Math.sqrt(2.0 * quadCoeff); // = 1 / s

  const evalPhysPair = (x: number): [number, number] => {
    const dx = x - theta;
    const shift = dx > 0.0 ? (dx * dx) / (4.0 * quadCoeff) : 0.0;
    const vScale = 1.0 / sqrt2q; // characteristic v scale = s
    const v0 = vScale * Math.min(1.0, 2.0 / (1.0 + Math.max(0.0, -dx * vScale)));

    const integrateOrder = (ord: number): number => {
      const a = alpha0 + ord;
      const invA = 1.0 / a;
      const tMax = Math.pow(v0, a);
      const p1 =
        invA *
        adaptGK15(
          (t: number): number => {
            if (t <= 0.0) return Math.exp(-shift);
            const v = Math.pow(t, invA);
            return Math.exp(dx * v - quadCoeff * v * v - shift);
          },
          0.0,
          tMax,
          1e-14,
          1e-300,
          18
        );
      const am1 = a - 1.0;
      const vPeak = (dx + Math.sqrt(dx * dx + 8.0 * quadCoeff * Math.max(0.0, am1))) / (4.0 * quadCoeff);
      const vMax =
        dx * vScale >= -1.0
          ? Math.max(v0 + 2.0 * vScale, vPeak + 11.0 * vScale)
          : Math.max(v0 + vScale, Math.min(vPeak + 11.0 * vScale, 48.0 / -dx + 2.0 * vScale));
      const fn = (v: number): number => Math.pow(v, am1) * Math.exp(dx * v - quadCoeff * v * v - shift);
      let p2: number;
      if (vPeak > v0 && vPeak < vMax) {
        p2 = adaptGK15(fn, v0, vPeak, 1e-14, 1e-300, 18) + adaptGK15(fn, vPeak, vMax, 1e-14, 1e-300, 18);
      } else {
        p2 = adaptGK15(fn, v0, vMax, 1e-14, 1e-300, 18);
      }
      return p1 + p2;
    };
    return [integrateOrder(0), integrateOrder(1)];
  };

  const gFn = (x: number): number => {
    const [f0, f1] = evalPhysPair(x);
    return f0 - (x - c) * f1;
  };

  // Bracket b* > c
  let lo = c;
  let fLo = gFn(lo); // > 0
  let step = Math.max(sqrt2q * 0.5, 1e-4);
  let hi = c + step;
  let fHi = gFn(hi);
  while (fHi > 0.0) {
    lo = hi;
    fLo = fHi;
    step *= 2.0;
    hi = lo + step;
    fHi = gFn(hi);
  }

  // Brent root finding to 1e-15 relative
  let a = lo; let fa = fLo;
  let b = hi; let fb = fHi;
  let cPt = a; let fc = fa;
  let d = b - a; let e = d;

  for (let iter = 0; iter < 100; iter++) {
    if ((fb > 0 && fc > 0) || (fb < 0 && fc < 0)) {
      cPt = a; fc = fa; d = b - a; e = d;
    }
    if (Math.abs(fc) < Math.abs(fb)) {
      a = b; b = cPt; cPt = a;
      fa = fb; fb = fc; fc = fa;
    }
    const tol = 2.0 * 2.220446049250313e-16 * Math.abs(b) + 1e-16;
    const xm = 0.5 * (cPt - b);
    if (Math.abs(xm) <= tol || fb === 0.0) return b;
    if (Math.abs(e) >= tol && Math.abs(fa) > Math.abs(fb)) {
      const s = fb / fa;
      let p: number; let q: number;
      if (a === cPt) {
        p = 2.0 * xm * s;
        q = 1.0 - s;
      } else {
        const q0 = fa / fc;
        const r0 = fb / fc;
        p = s * (2.0 * xm * q0 * (q0 - r0) - (b - a) * (r0 - 1.0));
        q = (q0 - 1.0) * (r0 - 1.0) * (s - 1.0);
      }
      if (p > 0) q = -q;
      p = Math.abs(p);
      if (2.0 * p < Math.min(3.0 * xm * q - Math.abs(tol * q), Math.abs(e * q))) {
        e = d; d = p / q;
      } else {
        d = xm; e = d;
      }
    } else {
      d = xm; e = d;
    }
    a = b; fa = fb;
    b += Math.abs(d) > tol ? d : xm > 0 ? tol : -tol;
    fb = gFn(b);
  }
  return b;
}
