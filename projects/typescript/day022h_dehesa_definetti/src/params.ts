export interface ParamSet {
  idx: number;
  id: string;
  lambda: number;
  beta: number;
  theta: number;
  delta: number;
  c: number;
  s: number; // 1 / beta
}

export const LAMBDAS = [0.5, 1.0, 2.0] as const;
export const BETAS = [0.5, 1.0, 2.0] as const;
export const THETAS = [0.05, 0.1, 0.2, 0.35, 0.5, 1.0, 2.0, 4.0] as const;
export const DELTAS = [0.01, 0.02, 0.03, 0.05, 0.075, 0.1, 0.15, 0.2, 0.3, 0.5] as const;

export const NUM_BARRIERS = 61;
export const NUM_SURPLUS = 21;

export function makeSetID(lambda: number, beta: number, theta: number, delta: number): string {
  return `L${lambda}_B${beta}_T${theta}_D${delta}`;
}

export function buildAllParamSets(): ParamSet[] {
  const sets: ParamSet[] = [];
  let idx = 0;
  for (const lambda of LAMBDAS) {
    for (const beta of BETAS) {
      for (const theta of THETAS) {
        for (const delta of DELTAS) {
          const c = ((1.0 + theta) * lambda) / beta;
          sets.push({
            idx,
            id: makeSetID(lambda, beta, theta, delta),
            lambda,
            beta,
            theta,
            delta,
            c,
            s: 1.0 / beta,
          });
          idx++;
        }
      }
    }
  }
  return sets;
}

export function buildMiniParamSets(): ParamSet[] {
  const all = buildAllParamSets();
  const mini: ParamSet[] = [];
  for (let i = 0; i < all.length; i += 45) {
    mini.push(all[i]);
  }
  return mini;
}
