import assert from "node:assert/strict";
import { test } from "node:test";
import { compoParityError, forwardCompo } from "../src/analytic_compo.js";
import { quantoCallPrice, quantoParityError } from "../src/analytic_quanto.js";
import { evaluateCriterion, SE_FLOOR } from "../src/eval.js";
import { verifyGreeksFiniteDiff } from "../src/greeks.js";
import { computeGridChecksum, runGrid } from "../src/grid.js";
import { solvePde2DAdi } from "../src/pde2d_adi.js";
import { Xoshiro256PP } from "../src/rng.js";
import { verifyOppositeCorrelationSign } from "../src/sensitivity.js";
import { verifyDigitalGreeksFd } from "../src/digital_greeks.js";
import {
  estimateQuantoCarrySensitivity,
  impliedCorrelationFromPrice,
  verifyCrossCurrencyParitySurface,
} from "../src/cross_currency.js";
import { evaluateAdiConvergence } from "../src/diagnostics.js";
import { analyzeCrossCurrencyBook, solveBreakevenCorrelation } from "../src/multi_currency.js";
import { runQuantoStressSuite, verifyCegaMonotonicityAcrossFxVol } from "../src/stress_quanto.js";
import { QuantoParams, VacuousFlag } from "../src/types.js";

test("Oikos selftest: PRNG, anchors, Greeks, PDE 2D ADI, hampa, parity", async () => {
  // 1. PRNG determinism
  const r1 = new Xoshiro256PP(2026121013);
  const r2 = new Xoshiro256PP(2026121013);
  for (let i = 0; i < 32; i++) {
    assert.equal(r1.nextU64(), r2.nextU64());
  }

  // 2. Forward Compo invariance & Put-Call Parity
  const baseP: QuantoParams = {
    S0: 100.0,
    X0: 1.25,
    Xfix: 1.25,
    Kf: 100.0,
    rd: 0.05,
    rf: 0.02,
    q: 0.01,
    sigmaS: 0.22,
    sigmaX: 0.25,
    rho: 0.6,
    T: 1.0,
  };
  const fc0 = forwardCompo({ ...baseP, rho: 0.0 });
  assert.ok(Math.abs(forwardCompo({ ...baseP, rho: 0.8 }) - fc0) <= 1e-12);
  assert.ok(quantoParityError(baseP) <= 1e-11);
  assert.ok(compoParityError(baseP) <= 1e-11);

  // 3. Greeks vs finite diff & opposite cega sign (European & Digital)
  assert.ok(verifyGreeksFiniteDiff(baseP, "quanto", true).maxRelErr <= 1e-5);
  assert.ok(verifyGreeksFiniteDiff(baseP, "compo", true).maxRelErr <= 1e-5);
  assert.ok(verifyDigitalGreeksFd(baseP, "quanto", true).maxRelErr <= 1e-4);
  assert.ok(verifyDigitalGreeksFd(baseP, "compo", true).maxRelErr <= 1e-4);
  assert.ok(verifyOppositeCorrelationSign(baseP).valid);

  // 3b. Implied correlation inversion & ADI convergence
  const invQ = impliedCorrelationFromPrice(baseP, quantoCallPrice(baseP), "quanto");
  assert.ok(Math.abs(invQ.rhoImplied - baseP.rho) <= 1e-8);
  const adiConv = evaluateAdiConvergence(baseP);
  assert.ok(adiConv[2].quantoErr <= 2e-2 && adiConv[2].compoErr <= 2e-2);
  const book = analyzeCrossCurrencyBook(baseP);
  assert.ok(book.hedgedFxVariance <= book.unhedgedFxVariance);
  const be = solveBreakevenCorrelation(baseP);
  assert.ok(be.converged && be.spread <= 1e-8);
  const stress = runQuantoStressSuite(baseP);
  assert.ok(stress.every((s) => s.maxParityErr <= 1e-11));
  const mono = verifyCegaMonotonicityAcrossFxVol(baseP, [0.05, 0.15, 0.25, 0.35]);
  assert.ok(mono.monotoneQuantoAbsCega && mono.monotoneCompoCega);
  const surf = verifyCrossCurrencyParitySurface(baseP, [85, 100, 115], [-0.5, 0.0, 0.5], [0.5, 2.0]);
  assert.equal(surf.checkedPoints, 18);
  const carry = estimateQuantoCarrySensitivity(baseP);
  assert.ok(carry.dQuantoDrf > 0 && Math.abs(carry.dCompoDrf) <= 1e-10);

  // 4. PDE 2D ADI Craig-Sneyd vs closed-form Quanto Call
  const pdeQ = solvePde2DAdi(baseP, "quanto", true, 97, 65, 48);
  assert.ok(Math.abs(pdeQ - quantoCallPrice(baseP)) <= 2e-2);

  // 5. Vacuous (hampa) detector
  const flags: VacuousFlag[] = [];
  assert.equal(evaluateCriterion(true, false, true, 1e-13, SE_FLOOR, 5, 1, "T1", flags), "hampa");
  assert.equal(evaluateCriterion(true, false, true, 1e-3, SE_FLOOR, 1500, 1, "T2", flags), "hampa");
  assert.equal(evaluateCriterion(true, false, true, 1e-3, SE_FLOOR, 5, 60, "T3", flags), "hampa");
  assert.equal(flags.length, 3);

  // 6. Multi-worker parity (1 vs 4 workers on small mode)
  const ck1 = computeGridChecksum(await runGrid(true, 1));
  const ck4 = computeGridChecksum(await runGrid(true, 4));
  assert.equal(ck1, ck4);
});
