import { Pde2DResult, QuantoParams } from "./types.js";

function solveThomas(
  a: Float64Array,
  b: Float64Array,
  c: Float64Array,
  rhs: Float64Array,
  out: Float64Array,
  cPrime: Float64Array,
  dPrime: Float64Array,
  n: number
): void {
  cPrime[0] = c[0] / b[0];
  dPrime[0] = rhs[0] / b[0];
  for (let i = 1; i < n; i++) {
    const denom = b[i] - a[i] * cPrime[i - 1];
    cPrime[i] = i < n - 1 ? c[i] / denom : 0.0;
    dPrime[i] = (rhs[i] - a[i] * dPrime[i - 1]) / denom;
  }
  out[n - 1] = dPrime[n - 1];
  for (let i = n - 2; i >= 0; i--) {
    out[i] = dPrime[i] - cPrime[i] * out[i + 1];
  }
}

export function solvePde2DAdi(
  p: QuantoParams,
  kind: "quanto" | "compo",
  isCall: boolean,
  nu = 129,
  nv = 81,
  nTau = 64
): number {
  const sqrtT = Math.sqrt(p.T);
  const uMax = Math.max(4.5 * p.sigmaS * sqrtT, 0.95);
  const vMax = Math.max(4.5 * Math.max(p.sigmaX, 0.05) * sqrtT, 0.95);
  const du = (2.0 * uMax) / (nu - 1);
  const dv = (2.0 * vMax) / (nv - 1);
  const dtau = p.T / nTau;
  const theta = 0.5;

  const u = new Float64Array(nu);
  const v = new Float64Array(nv);
  for (let i = 0; i < nu; i++) u[i] = -uMax + i * du;
  for (let j = 0; j < nv; j++) v[j] = -vMax + j * dv;

  const size = nu * nv;
  let V = new Float64Array(size);
  const Y0 = new Float64Array(size);
  const Y1 = new Float64Array(size);
  const Y2 = new Float64Array(size);
  const Y0tilde = new Float64Array(size);
  const Y1tilde = new Float64Array(size);
  const Vnext = new Float64Array(size);
  const A0V = new Float64Array(size);
  const A1V = new Float64Array(size);
  const A2V = new Float64Array(size);
  const A0Y2 = new Float64Array(size);

  const Kd = p.Kf * p.X0;
  for (let i = 0; i < nu; i++) {
    const S = p.S0 * Math.exp(u[i]);
    for (let j = 0; j < nv; j++) {
      const X = p.X0 * Math.exp(v[j]);
      let pay = 0.0;
      if (kind === "quanto") {
        pay = p.Xfix * (isCall ? Math.max(S - p.Kf, 0.0) : Math.max(p.Kf - S, 0.0));
      } else {
        const SX = S * X;
        pay = isCall ? Math.max(SX - Kd, 0.0) : Math.max(Kd - SX, 0.0);
      }
      V[i * nv + j] = pay;
    }
  }

  const muU = p.rf - p.q - p.rho * p.sigmaS * p.sigmaX - 0.5 * p.sigmaS * p.sigmaS;
  const muV = p.rd - p.rf - 0.5 * p.sigmaX * p.sigmaX;
  const diffU = 0.5 * p.sigmaS * p.sigmaS;
  const diffV = 0.5 * p.sigmaX * p.sigmaX;
  const cross = p.rho * p.sigmaS * p.sigmaX;

  const luLow = diffU / (du * du) - muU / (2.0 * du);
  const luMid = (-2.0 * diffU) / (du * du) - 0.5 * p.rd;
  const luUp = diffU / (du * du) + muU / (2.0 * du);

  const lvLow = diffV / (dv * dv) - muV / (2.0 * dv);
  const lvMid = (-2.0 * diffV) / (dv * dv) - 0.5 * p.rd;
  const lvUp = diffV / (dv * dv) + muV / (2.0 * dv);

  const nIntU = nu - 2;
  const nIntV = nv - 2;

  const aU = new Float64Array(nIntU);
  const bU = new Float64Array(nIntU);
  const cU = new Float64Array(nIntU);
  const rhsU = new Float64Array(nIntU);
  const solU = new Float64Array(nIntU);
  const cpU = new Float64Array(nIntU);
  const dpU = new Float64Array(nIntU);

  for (let i = 0; i < nIntU; i++) {
    aU[i] = -theta * dtau * luLow;
    bU[i] = 1.0 - theta * dtau * luMid;
    cU[i] = -theta * dtau * luUp;
  }

  const aV = new Float64Array(nIntV);
  const bV = new Float64Array(nIntV);
  const cV = new Float64Array(nIntV);
  const rhsV = new Float64Array(nIntV);
  const solV = new Float64Array(nIntV);
  const cpV = new Float64Array(nIntV);
  const dpV = new Float64Array(nIntV);

  for (let j = 0; j < nIntV; j++) {
    aV[j] = -theta * dtau * lvLow;
    bV[j] = 1.0 - theta * dtau * lvMid;
    cV[j] = -theta * dtau * lvUp;
  }

  const boundaryVal = (ui: number, vj: number, tau: number): number => {
    const S = p.S0 * Math.exp(ui);
    const X = p.X0 * Math.exp(vj);
    const discRd = Math.exp(-p.rd * tau);
    if (kind === "quanto") {
      const fq = S * Math.exp((p.rf - p.q - p.rho * p.sigmaS * p.sigmaX) * tau);
      if (isCall) return Math.max(0.0, p.Xfix * discRd * (fq - p.Kf));
      return Math.max(0.0, p.Xfix * discRd * (p.Kf - fq));
    }
    const fc = S * X * Math.exp((p.rd - p.q) * tau);
    if (isCall) return Math.max(0.0, discRd * (fc - Kd));
    return Math.max(0.0, discRd * (Kd - fc));
  };

  const applyBoundaries = (arr: Float64Array, tau: number): void => {
    for (let j = 0; j < nv; j++) {
      arr[0 * nv + j] = boundaryVal(u[0], v[j], tau);
      arr[(nu - 1) * nv + j] = boundaryVal(u[nu - 1], v[j], tau);
    }
    for (let i = 0; i < nu; i++) {
      arr[i * nv + 0] = boundaryVal(u[i], v[0], tau);
      arr[i * nv + (nv - 1)] = boundaryVal(u[i], v[nv - 1], tau);
    }
  };

  const computeA0 = (arr: Float64Array, out: Float64Array): void => {
    out.fill(0.0);
    const scale = cross / (4.0 * du * dv);
    for (let i = 1; i < nu - 1; i++) {
      for (let j = 1; j < nv - 1; j++) {
        out[i * nv + j] =
          scale *
          (arr[(i + 1) * nv + (j + 1)] -
            arr[(i + 1) * nv + (j - 1)] -
            arr[(i - 1) * nv + (j + 1)] +
            arr[(i - 1) * nv + (j - 1)]);
      }
    }
  };

  const computeA1 = (arr: Float64Array, out: Float64Array): void => {
    out.fill(0.0);
    for (let i = 1; i < nu - 1; i++) {
      for (let j = 1; j < nv - 1; j++) {
        out[i * nv + j] =
          luLow * arr[(i - 1) * nv + j] +
          luMid * arr[i * nv + j] +
          luUp * arr[(i + 1) * nv + j];
      }
    }
  };

  const computeA2 = (arr: Float64Array, out: Float64Array): void => {
    out.fill(0.0);
    for (let i = 1; i < nu - 1; i++) {
      for (let j = 1; j < nv - 1; j++) {
        out[i * nv + j] =
          lvLow * arr[i * nv + (j - 1)] +
          lvMid * arr[i * nv + j] +
          lvUp * arr[i * nv + (j + 1)];
      }
    }
  };

  const solveImplicitU = (rhsGrid: Float64Array, outGrid: Float64Array, tauNext: number): void => {
    applyBoundaries(outGrid, tauNext);
    for (let j = 1; j < nv - 1; j++) {
      for (let ii = 0; ii < nIntU; ii++) {
        const i = ii + 1;
        rhsU[ii] = rhsGrid[i * nv + j] - theta * dtau * A1V[i * nv + j];
      }
      rhsU[0] += theta * dtau * luLow * outGrid[0 * nv + j];
      rhsU[nIntU - 1] += theta * dtau * luUp * outGrid[(nu - 1) * nv + j];
      solveThomas(aU, bU, cU, rhsU, solU, cpU, dpU, nIntU);
      for (let ii = 0; ii < nIntU; ii++) {
        outGrid[(ii + 1) * nv + j] = solU[ii];
      }
    }
  };

  const solveImplicitV = (rhsGrid: Float64Array, outGrid: Float64Array, tauNext: number): void => {
    applyBoundaries(outGrid, tauNext);
    for (let i = 1; i < nu - 1; i++) {
      for (let jj = 0; jj < nIntV; jj++) {
        const j = jj + 1;
        rhsV[jj] = rhsGrid[i * nv + j] - theta * dtau * A2V[i * nv + j];
      }
      rhsV[0] += theta * dtau * lvLow * outGrid[i * nv + 0];
      rhsV[nIntV - 1] += theta * dtau * lvUp * outGrid[i * nv + (nv - 1)];
      solveThomas(aV, bV, cV, rhsV, solV, cpV, dpV, nIntV);
      for (let jj = 0; jj < nIntV; jj++) {
        outGrid[i * nv + (jj + 1)] = solV[jj];
      }
    }
  };

  for (let step = 0; step < nTau; step++) {
    const tauNext = (step + 1) * dtau;
    computeA0(V, A0V);
    computeA1(V, A1V);
    computeA2(V, A2V);

    for (let k = 0; k < size; k++) {
      Y0[k] = V[k] + dtau * (A0V[k] + A1V[k] + A2V[k]);
    }
    solveImplicitU(Y0, Y1, tauNext);
    solveImplicitV(Y1, Y2, tauNext);

    computeA0(Y2, A0Y2);
    for (let k = 0; k < size; k++) {
      Y0tilde[k] = Y0[k] + 0.5 * dtau * (A0Y2[k] - A0V[k]);
    }
    solveImplicitU(Y0tilde, Y1tilde, tauNext);
    solveImplicitV(Y1tilde, Vnext, tauNext);

    V.set(Vnext);
  }

  const iu = Math.floor((nu - 1) / 2);
  const iv = Math.floor((nv - 1) / 2);
  return V[iu * nv + iv];
}

export function pde2DAdiAll(p: QuantoParams): Pde2DResult {
  return {
    quantoCall: solvePde2DAdi(p, "quanto", true),
    quantoPut: solvePde2DAdi(p, "quanto", false),
    compoCall: solvePde2DAdi(p, "compo", true),
    compoPut: solvePde2DAdi(p, "compo", false),
  };
}
