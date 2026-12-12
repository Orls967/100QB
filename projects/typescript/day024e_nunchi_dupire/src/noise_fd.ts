// Layer C: ill-posedness of Dupire local-volatility finite-difference inversion under additive
// call-price noise. Evaluates bias_h, amp(h, eps), rmse(h, eps), optimal h*(eps), and fd_invalid.

import { blackCallNorm } from './black.js';
import { evalLocalVolVarianceForm } from './localvol.js';
import { Xoshiro256PP, mixStreamSeed } from './rng.js';
import { SurfaceParams, phiOf, thetaOf } from './ssvi_ts.js';
import { Fnv1a64 } from './treehash.js';

export const LAYER_C_K_PTS = [-0.2, 0.0, 0.2, 0.4] as const;
export const LAYER_C_T_PTS = [0.5, 1.0] as const;
export const LAYER_C_HS = [0.0025, 0.005, 0.01, 0.02, 0.04] as const;
export const LAYER_C_EPSS = [1e-6, 1e-5, 1e-4] as const;
export const LAYER_C_HT = 0.01;

export interface NoiseCellRecord {
  surfId: number;
  ptIdx: number;
  k: number;
  T: number;
  epsIdx: number;
  eps: number;
  hIdx: number;
  h: number;
  vLocTrue: number;
  vFdNoiseless: number;
  biasH: number;
  amp: number;
  rmse: number;
  validCount: number;
  fdInvalid: number;
  hStar: number;
}

export interface NoiseCurveSummary {
  surfId: number;
  ptIdx: number;
  k: number;
  T: number;
  epsIdx: number;
  eps: number;
  monotoneDown: boolean;
  ampSlope: number;
  hStar: number;
}

export interface NoisePointHStarSlope {
  surfId: number;
  ptIdx: number;
  k: number;
  T: number;
  hStarSlope: number;
}

export interface NoiseTaskOutput {
  records: NoiseCellRecord[];
  curves: NoiseCurveSummary[];
  hStarPoint: NoisePointHStarSlope;
  minAmp: number;
  totalReps: number;
  totalFdInvalid: number;
  nonFinite: number;
}

function evalSSVICallAt(s: SurfaceParams, k: number, T: number): number {
  const th = thetaOf(s.v0, s.vinf, s.kappa, T);
  const phi = phiOf(s.eta, s.gamma, th);
  const z = phi * k;
  const zp = z + s.rho;
  const w = 0.5 * th * (1.0 + s.rho * z + Math.sqrt(zp * zp + 1.0 - s.rho * s.rho));
  return blackCallNorm(k, w);
}

export function olsSlope(xs: readonly number[], ys: readonly number[]): number {
  const n = xs.length;
  if (n < 2) return Number.NaN;
  let mx = 0.0;
  let my = 0.0;
  for (let i = 0; i < n; i++) {
    if (!Number.isFinite(xs[i]) || !Number.isFinite(ys[i])) return Number.NaN;
    mx += xs[i];
    my += ys[i];
  }
  mx /= n;
  my /= n;
  let num = 0.0;
  let den = 0.0;
  for (let i = 0; i < n; i++) {
    const dx = xs[i] - mx;
    num += dx * (ys[i] - my);
    den += dx * dx;
  }
  return den > 0.0 ? num / den : Number.NaN;
}

// Compute exact noiseless FD local variance for selftest (order 2 verification).
export function evalNoiselessDupireFD(s: SurfaceParams, k: number, T: number, h: number, hT: number): number {
  const c0 = evalSSVICallAt(s, k, T);
  const cp = evalSSVICallAt(s, k + h, T);
  const cm = evalSSVICallAt(s, k - h, T);
  const ctp = evalSSVICallAt(s, k, T + hT);
  const ctm = evalSSVICallAt(s, k, T - hT);
  const dTc = (ctp - ctm) / (2.0 * hT);
  const dkk = (cp - 2.0 * c0 + cm) / (h * h);
  const dk1 = (cp - cm) / (2.0 * h);
  return (2.0 * dTc) / (dkk - dk1);
}

export function runNoisePointTask(
  s: SurfaceParams,
  ptIdx: number,
  k: number,
  T: number,
  seed: number,
  nStreams: number,
): NoiseTaskOutput {
  const vTrue = evalLocalVolVarianceForm(s, k, T);
  const c0 = evalSSVICallAt(s, k, T);
  const ctp = evalSSVICallAt(s, k, T + LAYER_C_HT);
  const ctm = evalSSVICallAt(s, k, T - LAYER_C_HT);

  const lnHs = LAYER_C_HS.map((h) => Math.log(h));
  const lnEpss = LAYER_C_EPSS.map((e) => Math.log(e));
  const records: NoiseCellRecord[] = [];
  const curves: NoiseCurveSummary[] = [];
  const lnHStars: number[] = [];

  let minAmp = 1e300;
  let totalReps = 0;
  let totalFdInvalid = 0;
  let nonFinite = 0;

  const validVals = new Float64Array(nStreams);

  for (let ei = 0; ei < LAYER_C_EPSS.length; ei++) {
    const eps = LAYER_C_EPSS[ei];
    const amps: number[] = [];
    const rmses: number[] = [];
    const curRecs: NoiseCellRecord[] = [];

    for (let hi = 0; hi < LAYER_C_HS.length; hi++) {
      const h = LAYER_C_HS[hi];
      const cp = evalSSVICallAt(s, k + h, T);
      const cm = evalSSVICallAt(s, k - h, T);
      const dTc0 = (ctp - ctm) / (2.0 * LAYER_C_HT);
      const den0 = (cp - 2.0 * c0 + cm) / (h * h) - (cp - cm) / (2.0 * h);
      const vFd0 = (2.0 * dTc0) / den0;
      const biasH = vFd0 - vTrue;

      let nValid = 0;
      let nInvalid = 0;
      for (let st = 0; st < nStreams; st++) {
        totalReps++;
        const stSeed = mixStreamSeed(seed, 0xc008, s.surfId, ptIdx * 16 + hi, ei, st);
        const rng = new Xoshiro256PP(stSeed[0], stSeed[1]);
        const c0n = c0 + eps * rng.normSingle();
        const cpn = cp + eps * rng.normSingle();
        const cmn = cm + eps * rng.normSingle();
        const ctpn = ctp + eps * rng.normSingle();
        const ctmn = ctm + eps * rng.normSingle();
        const dTc = (ctpn - ctmn) / (2.0 * LAYER_C_HT);
        const dkk = (cpn - 2.0 * c0n + cmn) / (h * h);
        const dk1 = (cpn - cmn) / (2.0 * h);
        const denom = dkk - dk1;
        if (!(denom > 0.0)) {
          nInvalid++;
          totalFdInvalid++;
          continue;
        }
        const vFd = (2.0 * dTc) / denom;
        if (!Number.isFinite(vFd)) {
          nonFinite++;
          nInvalid++;
          totalFdInvalid++;
          continue;
        }
        validVals[nValid++] = vFd;
      }

      let amp = Number.NaN;
      let rmse = Number.NaN;
      if (nValid >= 2) {
        let sum = 0.0;
        for (let i = 0; i < nValid; i++) sum += validVals[i];
        const mean = sum / nValid;
        let s2 = 0.0;
        let mse = 0.0;
        for (let i = 0; i < nValid; i++) {
          const dv = validVals[i] - mean;
          s2 += dv * dv;
          const de = validVals[i] - vTrue;
          mse += de * de;
        }
        const sd = Math.sqrt(s2 / (nValid - 1));
        amp = sd / eps;
        rmse = Math.sqrt(mse / nValid);
        if (amp < minAmp) minAmp = amp;
      } else if (nValid === 1) {
        amp = 0.0;
        rmse = Math.abs(validVals[0] - vTrue);
        if (amp < minAmp) minAmp = amp;
      }

      amps.push(amp);
      rmses.push(rmse);
      curRecs.push({
        surfId: s.surfId,
        ptIdx,
        k,
        T,
        epsIdx: ei,
        eps,
        hIdx: hi,
        h,
        vLocTrue: vTrue,
        vFdNoiseless: vFd0,
        biasH,
        amp,
        rmse,
        validCount: nValid,
        fdInvalid: nInvalid,
        hStar: 0.0,
      });
    }

    // Optimal h*(eps): minimum rmse over h, refined by parabola in ln(h) around best index.
    let bestIdx = 0;
    let bestRmse = 1e300;
    for (let i = 0; i < rmses.length; i++) {
      if (Number.isFinite(rmses[i]) && rmses[i] < bestRmse) {
        bestRmse = rmses[i];
        bestIdx = i;
      }
    }
    let lnBest = lnHs[bestIdx];
    if (bestIdx > 0 && bestIdx < rmses.length - 1) {
      const y0 = rmses[bestIdx - 1];
      const y1 = rmses[bestIdx];
      const y2 = rmses[bestIdx + 1];
      if (Number.isFinite(y0) && Number.isFinite(y1) && Number.isFinite(y2)) {
        const denom = y0 - 2.0 * y1 + y2;
        if (denom > 0.0) {
          const delta = (0.5 * (y0 - y2)) / denom;
          const clamped = delta < -1.0 ? -1.0 : delta > 1.0 ? 1.0 : delta;
          lnBest = lnHs[bestIdx] + clamped * (lnHs[bestIdx + 1] - lnHs[bestIdx]);
        }
      }
    }
    const hStar = Math.exp(lnBest);
    lnHStars.push(lnBest);
    for (const r of curRecs) {
      r.hStar = hStar;
      records.push(r);
    }

    // Monotonicity H7 & slope H8.
    let mono = true;
    for (let i = 0; i < amps.length - 1; i++) {
      if (!(Number.isFinite(amps[i]) && Number.isFinite(amps[i + 1]) && amps[i] > amps[i + 1])) {
        mono = false;
        break;
      }
    }
    const lnAmps = amps.map((v) => (Number.isFinite(v) && v > 0.0 ? Math.log(v) : Number.NaN));
    const ampSlope = olsSlope(lnHs, lnAmps);
    curves.push({
      surfId: s.surfId,
      ptIdx,
      k,
      T,
      epsIdx: ei,
      eps,
      monotoneDown: mono,
      ampSlope,
      hStar,
    });
  }

  const hStarSlope = olsSlope(lnEpss, lnHStars);
  return {
    records,
    curves,
    hStarPoint: { surfId: s.surfId, ptIdx, k, T, hStarSlope },
    minAmp,
    totalReps,
    totalFdInvalid,
    nonFinite,
  };
}

export function hashNoiseRecords(records: readonly NoiseCellRecord[]): [number, number] {
  const h = new Fnv1a64();
  for (let i = 0; i < records.length; i++) {
    const r = records[i];
    h.updateInt(r.surfId); h.updateByte(124);
    h.updateInt(r.ptIdx); h.updateByte(124);
    h.updateInt(r.epsIdx); h.updateByte(124);
    h.updateInt(r.hIdx); h.updateByte(124);
    h.updateHexDouble(Number.isFinite(r.amp) ? r.amp : -1.0); h.updateByte(124);
    h.updateHexDouble(Number.isFinite(r.rmse) ? r.rmse : -1.0); h.updateByte(124);
    h.updateInt(r.validCount); h.updateByte(124);
    h.updateInt(r.fdInvalid); h.updateByte(124);
    h.updateHexDouble(r.hStar); h.updateByte(10);
  }
  return [h.hi, h.lo];
}
