import { fillShockAtKeys } from "./immunization.js";
import { KEY_RATES } from "./krd.js";

export interface DeterministicShocks {
  count: number;
  kind: Uint8Array; // 0=par, 1=slope, 2=curv, 3=mix
  db0: Float64Array;
  db1: Float64Array;
  db2: Float64Array;
  dzKeys: Float64Array; // count * 9
}

export function buildDeterministicShocks(): DeterministicShocks {
  const count = 81 + 41 + 41 + 441;
  const kind = new Uint8Array(count);
  const db0 = new Float64Array(count);
  const db1 = new Float64Array(count);
  const db2 = new Float64Array(count);
  const dzKeys = new Float64Array(count * KEY_RATES.length);
  const tmpKeys = new Float64Array(KEY_RATES.length);

  let idx = 0;
  // 1. Parallel: -400..+400 bp step 10 bp
  for (let bp = -400; bp <= 400; bp += 10) {
    kind[idx] = 0;
    db0[idx] = bp * 1e-4;
    db1[idx] = 0.0;
    db2[idx] = 0.0;
    fillShockAtKeys(db0[idx], 0.0, 0.0, tmpKeys);
    dzKeys.set(tmpKeys, idx * KEY_RATES.length);
    idx++;
  }
  // 2. Slope: -200..+200 bp step 10 bp
  for (let bp = -200; bp <= 200; bp += 10) {
    kind[idx] = 1;
    db0[idx] = 0.0;
    db1[idx] = bp * 1e-4;
    db2[idx] = 0.0;
    fillShockAtKeys(0.0, db1[idx], 0.0, tmpKeys);
    dzKeys.set(tmpKeys, idx * KEY_RATES.length);
    idx++;
  }
  // 3. Curvature: -200..+200 bp step 10 bp
  for (let bp = -200; bp <= 200; bp += 10) {
    kind[idx] = 2;
    db0[idx] = 0.0;
    db1[idx] = 0.0;
    db2[idx] = bp * 1e-4;
    fillShockAtKeys(0.0, 0.0, db2[idx], tmpKeys);
    dzKeys.set(tmpKeys, idx * KEY_RATES.length);
    idx++;
  }
  // 4. Mix: (-200..+200 step 20)^2
  for (let b0bp = -200; b0bp <= 200; b0bp += 20) {
    for (let b1bp = -200; b1bp <= 200; b1bp += 20) {
      kind[idx] = 3;
      db0[idx] = b0bp * 1e-4;
      db1[idx] = b1bp * 1e-4;
      db2[idx] = 0.0;
      fillShockAtKeys(db0[idx], db1[idx], 0.0, tmpKeys);
      dzKeys.set(tmpKeys, idx * KEY_RATES.length);
      idx++;
    }
  }

  return { count, kind, db0, db1, db2, dzKeys };
}
