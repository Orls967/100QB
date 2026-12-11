import { NUM_BARRIERS, NUM_SURPLUS, ParamSet } from "./params.js";

// Solves c V'' + (c beta - lambda - delta) V' - beta delta V = 0 on (0, b_max]
// via fixed-step RK4 (h = 1e-3 * s) starting from V(0) = 1, V'(0) = (lambda+delta)/c,
// and fills outSurface[j * NUM_SURPLUS + i] = V_ODE(x_i; b_j) and maxODEResidual.
export function solveODESurface(
  p: ParamSet,
  outSurface: Float64Array,
  vRawAtX: Float64Array,
  vRawAtB: Float64Array,
  vpRawAtB: Float64Array
): number {
  const s = p.s;
  const h = 1e-3 * s; // exactly 250 RK4 steps per b-grid step (s/4) and 500 per x-grid step (s/2)
  const a1 = -(p.c * p.beta - p.lambda - p.delta) / p.c;
  const a0 = (p.beta * p.delta) / p.c;

  let v = 1.0;
  let vp = (p.lambda + p.delta) / p.c;
  let maxResid = 0.0;

  vRawAtX[0] = v;
  vRawAtB[0] = v;
  vpRawAtB[0] = vp;

  const totalSteps = (NUM_BARRIERS - 1) * 250; // 60 * 250 = 15,000 steps
  for (let step = 1; step <= totalSteps; step++) {
    const k1v = vp;
    const k1p = a1 * vp + a0 * v;

    const vm1 = v + 0.5 * h * k1v;
    const pm1 = vp + 0.5 * h * k1p;
    const k2v = pm1;
    const k2p = a1 * pm1 + a0 * vm1;

    const vm2 = v + 0.5 * h * k2v;
    const pm2 = vp + 0.5 * h * k2p;
    const k3v = pm2;
    const k3p = a1 * pm2 + a0 * vm2;

    const vm3 = v + h * k3v;
    const pm3 = vp + h * k3p;
    const k4v = pm3;
    const k4p = a1 * pm3 + a0 * vm3;

    v += (h / 6.0) * (k1v + 2.0 * k2v + 2.0 * k3v + k4v);
    vp += (h / 6.0) * (k1p + 2.0 * k2p + 2.0 * k3p + k4p);

    if (step % 250 === 0) {
      const j = step / 250;
      vRawAtB[j] = v;
      vpRawAtB[j] = vp;
      const vpp = a1 * vp + a0 * v;
      const res = Math.abs(p.c * vpp + (p.c * p.beta - p.lambda - p.delta) * vp - p.beta * p.delta * v) / Math.max(1.0, Math.abs(vp));
      if (res > maxResid) {
        maxResid = res;
      }
    }
    if (step % 500 === 0) {
      const i = step / 500;
      if (i < NUM_SURPLUS) {
        vRawAtX[i] = v;
      }
    }
  }

  for (let j = 0; j < NUM_BARRIERS; j++) {
    const b = j * (s * 0.25);
    const vb = j === 0 ? p.c / (p.lambda + p.delta) : vRawAtB[j] / vpRawAtB[j];
    const scale = j === 0 ? 0.0 : 1.0 / vpRawAtB[j];
    for (let i = 0; i < NUM_SURPLUS; i++) {
      const x = i * (s * 0.5);
      if (j === 0) {
        outSurface[j * NUM_SURPLUS + i] = x + vb;
      } else if (x <= b + 1e-12) {
        outSurface[j * NUM_SURPLUS + i] = vRawAtX[i] * scale;
      } else {
        outSurface[j * NUM_SURPLUS + i] = x - b + vb;
      }
    }
  }
  return maxResid;
}
