import { Xoshiro256PP } from "./rng.js";

export interface McDraws {
  count: number;
  db0: Float64Array;
  db1: Float64Array;
  db2: Float64Array;
  chol: Float64Array; // 3x3 row-major
  targetCov: Float64Array; // 3x3 row-major
}

export function cholesky3x3(cov: Float64Array): Float64Array {
  const L = new Float64Array(9);
  for (let i = 0; i < 3; i++) {
    for (let j = 0; j <= i; j++) {
      let sum = cov[i * 3 + j];
      for (let k = 0; k < j; k++) {
        sum -= L[i * 3 + k] * L[j * 3 + k];
      }
      if (i === j) {
        L[i * 3 + j] = Math.sqrt(Math.max(0.0, sum));
      } else {
        L[i * 3 + j] = sum / L[j * 3 + j];
      }
    }
  }
  return L;
}

export function generateSharedMcDraws(count: number, seedLo: number): McDraws {
  const sd = [0.01, 0.007, 0.006];
  const corr = [
    [1.0, -0.4, 0.2],
    [-0.4, 1.0, -0.3],
    [0.2, -0.3, 1.0],
  ];
  const targetCov = new Float64Array(9);
  for (let i = 0; i < 3; i++) {
    for (let j = 0; j < 3; j++) {
      targetCov[i * 3 + j] = sd[i] * sd[j] * corr[i][j];
    }
  }
  const chol = cholesky3x3(targetCov);

  const db0 = new Float64Array(count);
  const db1 = new Float64Array(count);
  const db2 = new Float64Array(count);
  const rng = new Xoshiro256PP(seedLo, 0x20261239);

  for (let r = 0; r < count; r++) {
    const z0 = rng.normal01();
    const z1 = rng.normal01();
    const z2 = rng.normal01();
    db0[r] = chol[0] * z0;
    db1[r] = chol[3] * z0 + chol[4] * z1;
    db2[r] = chol[6] * z0 + chol[7] * z1 + chol[8] * z2;
  }

  return { count, db0, db1, db2, chol, targetCov };
}
