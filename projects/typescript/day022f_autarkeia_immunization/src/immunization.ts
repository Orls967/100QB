import { nsShockAt } from "./curve.js";
import { KEY_RATES, KrdProfile } from "./krd.js";
import { CashflowProfile } from "./liabilities.js";

export function computeRelativeSurplus(
  asset: CashflowProfile,
  liab: CashflowProfile,
  db0: number,
  db1: number,
  db2: number,
): number {
  let pvA = 0.0;
  for (let i = 0; i < asset.times.length; i++) {
    const t = asset.times[i];
    pvA += asset.weights[i] * Math.exp(-nsShockAt(t, db0, db1, db2) * t);
  }
  let pvL = 0.0;
  for (let i = 0; i < liab.times.length; i++) {
    const s = liab.times[i];
    pvL += liab.weights[i] * Math.exp(-nsShockAt(s, db0, db1, db2) * s);
  }
  return pvA - pvL;
}

export function computeQuadraticSurplusPred(
  dKrd: Float64Array,
  dKrc: Float64Array,
  dzKeys: Float64Array,
): number {
  let sHat = 0.0;
  for (let k = 0; k < KEY_RATES.length; k++) {
    const dz = dzKeys[k];
    sHat += -dKrd[k] * dz + 0.5 * dKrc[k] * dz * dz;
  }
  return sHat;
}

export function fillShockAtKeys(db0: number, db1: number, db2: number, out: Float64Array): void {
  for (let k = 0; k < KEY_RATES.length; k++) {
    out[k] = nsShockAt(KEY_RATES[k], db0, db1, db2);
  }
}

export function taylorSecondOrderBound(asset: CashflowProfile, liab: CashflowProfile, delta: number): number {
  const absD = Math.abs(delta);
  let sumA = 0.0;
  for (let i = 0; i < asset.times.length; i++) {
    const t = asset.times[i];
    sumA += asset.weights[i] * t * t * t * Math.exp(absD * t);
  }
  let sumL = 0.0;
  for (let i = 0; i < liab.times.length; i++) {
    const s = liab.times[i];
    sumL += liab.weights[i] * s * s * s * Math.exp(absD * s);
  }
  return ((absD * absD * absD) / 6.0) * (sumA + sumL);
}

export function diffKrd(aKrd: KrdProfile, lKrd: KrdProfile): { dKrd: Float64Array; dKrc: Float64Array; l1: number } {
  const m = KEY_RATES.length;
  const dKrd = new Float64Array(m);
  const dKrc = new Float64Array(m);
  let l1 = 0.0;
  for (let k = 0; k < m; k++) {
    dKrd[k] = aKrd.krd[k] - lKrd.krd[k];
    dKrc[k] = aKrd.krc[k] - lKrd.krc[k];
    l1 += Math.abs(dKrd[k]);
  }
  return { dKrd, dKrc, l1 };
}
