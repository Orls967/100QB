import { CashflowProfile } from "./liabilities.js";

export const KEY_RATES = [1, 2, 3, 5, 7, 10, 15, 20, 30] as const;

export function hatLoading(kIdx: number, t: number): number {
  const tk = KEY_RATES[kIdx];
  if (kIdx === 0) {
    if (t <= tk) return 1.0;
    const tNext = KEY_RATES[1];
    return t < tNext ? (tNext - t) / (tNext - tk) : 0.0;
  }
  if (kIdx === KEY_RATES.length - 1) {
    if (t >= tk) return 1.0;
    const tPrev = KEY_RATES[kIdx - 1];
    return t > tPrev ? (t - tPrev) / (tk - tPrev) : 0.0;
  }
  const tPrev = KEY_RATES[kIdx - 1];
  const tNext = KEY_RATES[kIdx + 1];
  if (t <= tPrev || t >= tNext) return 0.0;
  if (t <= tk) return (t - tPrev) / (tk - tPrev);
  return (tNext - t) / (tNext - tk);
}

export interface KrdProfile {
  krd: Float64Array;
  krc: Float64Array;
}

export function computeKrdProfile(prof: CashflowProfile): KrdProfile {
  const m = KEY_RATES.length;
  const krd = new Float64Array(m);
  const krc = new Float64Array(m);
  for (let i = 0; i < prof.times.length; i++) {
    const t = prof.times[i];
    const w = prof.weights[i];
    for (let k = 0; k < m; k++) {
      const h = hatLoading(k, t);
      if (h > 0.0) {
        krd[k] += w * t * h;
        krc[k] += w * t * t * h;
      }
    }
  }
  return { krd, krc };
}
