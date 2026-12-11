import assert from "node:assert/strict";
import test from "node:test";
import { checkVacuous } from "../src/evaluate.js";
import { computeGridChecksum, LOCKED_SEED, runGridParallel } from "../src/grid.js";
import { simulatePath, truncationHorizon } from "../src/montecarlo.js";
import { solveODESurface } from "../src/ode.js";
import { buildAllParamSets, buildMiniParamSets, NUM_BARRIERS, NUM_SURPLUS, ParamSet } from "../src/params.js";
import { formatFixed, invNormCDF, Xoshiro256PP } from "../src/rng.js";
import { solveRoots } from "../src/roots.js";
import { evalClosedDeriv1, evalClosedDeriv2, evalClosedValue, ideResidualSimpson, maxBCResidual } from "../src/value.js";

test("Dehesa Q38 selftest", async () => {
  // 1. PRNG fixed vectors
  const r1 = new Xoshiro256PP(123456789n);
  const r2 = new Xoshiro256PP(123456789n);
  const p1 = new Uint32Array(2);
  const p2 = new Uint32Array(2);
  for (let i = 0; i < 8; i++) {
    r1.nextU64Pair(p1);
    r2.nextU64Pair(p2);
    assert.equal(p1[0], p2[0]);
    assert.equal(p1[1], p2[1]);
  }

  // 2. z_crit for m=10
  const zCrit = invNormCDF(1.0 - 0.05 / 20.0);
  assert.ok(Math.abs(zCrit - 2.8070337683438) < 1e-6);

  // 3. Characteristic roots (Vieta), V(0;0), and boundary conditions
  const pRef: ParamSet = { idx: 0, id: "L1_B1_T0.2_D0.05", lambda: 1, beta: 1, theta: 0.2, delta: 0.05, c: 1.2, s: 1 };
  const rt = solveRoots(pRef);
  assert.ok(rt.r1 > 0 && rt.r2 < 0);
  assert.ok(rt.vietaProdErr < 1e-12 && rt.vietaSumErr < 1e-12);
  assert.ok(Math.abs(evalClosedValue(pRef, rt, 0, 0) - pRef.c / (pRef.lambda + pRef.delta)) < 1e-12);
  assert.ok(maxBCResidual(pRef, rt, rt.bStar) < 1e-10);
  assert.ok(Math.abs(evalClosedDeriv1(pRef, rt, rt.bStar, rt.bStar) - 1.0) < 1e-12);

  // 4. Integro-differential equation residual (Simpson)
  assert.ok(ideResidualSimpson(pRef, rt, 0.5 * rt.bStar, rt.bStar) < 1e-7);

  // 5. ODE RK4 vs closed-form
  const odeSurf = new Float64Array(NUM_BARRIERS * NUM_SURPLUS);
  solveODESurface(
    pRef,
    odeSurf,
    new Float64Array(NUM_SURPLUS),
    new Float64Array(NUM_BARRIERS),
    new Float64Array(NUM_BARRIERS)
  );
  for (let j = 0; j < NUM_BARRIERS; j++) {
    const b = j * 0.25;
    for (let i = 0; i < NUM_SURPLUS; i++) {
      const x = i * 0.5;
      const vc = evalClosedValue(pRef, rt, x, b);
      const vo = odeSurf[j * NUM_SURPLUS + i];
      assert.ok(Math.abs(vo - vc) / Math.max(1, vc) < 1e-8);
    }
  }

  // 6. Linearity above barrier
  assert.ok(Math.abs(evalClosedValue(pRef, rt, 5.0, rt.bStar) - (5.0 - rt.bStar + evalClosedValue(pRef, rt, rt.bStar, rt.bStar))) < 1e-12);

  // 7. Smooth-fit at b*, corner case b*=0, and optimality over b grid
  assert.ok(Math.abs(evalClosedDeriv2(pRef, rt, rt.bStar, rt.bStar)) < 1e-10);
  const pCorner: ParamSet = { idx: 1, id: "CORNER", lambda: 1, beta: 1, theta: 0.05, delta: 0.2, c: 1.05, s: 1 };
  const rtC = solveRoots(pCorner);
  assert.equal(rtC.bStar, 0);
  assert.equal(rtC.corner, true);
  const vOpt = evalClosedValue(pRef, rt, 1.0, rt.bStar);
  for (let j = 0; j < NUM_BARRIERS; j++) {
    assert.ok(vOpt >= evalClosedValue(pRef, rt, 1.0, j * 0.25) - 1e-12);
  }

  // 8. Scale invariance kappa=2
  const pScaled: ParamSet = { idx: 2, id: "SCALED", lambda: 1, beta: 0.5, theta: 0.2, delta: 0.05, c: 2.4, s: 2 };
  const rtS = solveRoots(pScaled);
  assert.ok(Math.abs(rtS.bStar - 2.0 * rt.bStar) < 1e-10);

  // 9. Limit lambda -> 0
  const pLim: ParamSet = { idx: 3, id: "LIM", lambda: 1e-9, beta: 1, theta: 0.2, delta: 0.05, c: 1.2, s: 1 };
  const rtL = solveRoots(pLim);
  const vLim = evalClosedValue(pLim, rtL, 1.0, 3.0);
  const vAnnuity = (1.2 / 0.05) * Math.exp((-0.05 * 2.0) / 1.2);
  assert.ok(Math.abs(vLim - vAnnuity) / vAnnuity < 1e-6);

  // 10. Exponential sampler & MC vs closed-form
  const rngExp = new Xoshiro256PP(987654321n);
  let sum = 0;
  let sum2 = 0;
  const nExp = 4000;
  for (let i = 0; i < nExp; i++) {
    const e = rngExp.exp(2.0);
    sum += e;
    sum2 += e * e;
  }
  const mean = sum / nExp;
  const varEmp = (sum2 / nExp - mean * mean) * (nExp / (nExp - 1));
  assert.ok(Math.abs(mean - 0.5) / Math.sqrt(0.25 / nExp) < 3.5);
  assert.ok(Math.abs(varEmp - 0.25) / (0.25 * Math.sqrt(8 / nExp)) < 3.5);

  const hT = truncationHorizon(pRef);
  let mcSum = 0;
  let mcSum2 = 0;
  const rMC = 2000;
  for (let r = 0; r < rMC; r++) {
    const val = simulatePath(pRef, 1.0, rt.bStar, hT, Xoshiro256PP.fromCell(LOCKED_SEED, 0, r));
    mcSum += val;
    mcSum2 += val * val;
  }
  const mcMean = mcSum / rMC;
  const mcSE = Math.sqrt(((mcSum2 / rMC - mcMean * mcMean) * (rMC / (rMC - 1))) / rMC);
  assert.ok(Math.abs(mcMean - vOpt) / mcSE < 3.5);

  // 11. CRN bit-exact & worker parity 1 vs 4 on mini grid
  const mini = buildMiniParamSets();
  const m1 = await runGridParallel(mini, 20, 1, LOCKED_SEED);
  const m4 = await runGridParallel(mini, 20, 4, LOCKED_SEED);
  assert.equal(computeGridChecksum(m1), computeGridChecksum(m4));

  // 12. All 720 sets & REF ID found
  const all = buildAllParamSets();
  assert.equal(all.length, 720);
  assert.ok(all.some((s) => s.id === "L1_B1_T0.2_D0.05"));

  // 13. NaN/Infinity rejection & vacuous detector
  assert.throws(() => formatFixed(Number.NaN));
  assert.throws(() => formatFixed(Number.POSITIVE_INFINITY));
  assert.equal(checkVacuous(1e-15, 2, 0.5).vacuous, true);
  assert.equal(checkVacuous(0.01, 1500, 0.5).vacuous, true);
  assert.equal(checkVacuous(0.01, 2, 60).vacuous, true);
});
