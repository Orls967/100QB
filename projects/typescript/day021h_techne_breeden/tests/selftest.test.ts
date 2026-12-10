// Single node:test function for Techne (day021h) per TS-04 / QNT-08.

import assert from "node:assert/strict";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

import { integrateMoments, modelCall, reconstructCallFromDensity } from "../src/analytic.js";
import { checkVacuous, evaluateCriterion } from "../src/eval.js";
import { runPipeline, smallConfig } from "../src/grid.js";
import { Xoshiro256PP } from "../src/rng.js";

test("Techne selftest: PRNG, anchors, vacuous detector, and worker parity", async () => {
  // 1. PRNG determinism
  const g1 = new Xoshiro256PP(2026121061n);
  const g2 = new Xoshiro256PP(2026121061n);
  for (let i = 0; i < 16; i++) {
    assert.equal(g1.nextU64(), g2.nextU64());
  }

  // 2. Analytic moments & Simpson call reconstruction
  const mom = integrateMoments("LOGNORMAL", 100.0, 0.05, 1.0);
  assert.ok(Math.abs(mom.mass - 1.0) <= 1e-4);
  assert.ok(Math.abs(mom.forward - 100.0 * Math.exp(0.05)) <= 1e-2);

  for (const m of ["LOGNORMAL", "MIX_LN"] as const) {
    const cAn = modelCall(m, 100.0, 100.0, 0.05, 1.0);
    const cSi = reconstructCallFromDensity(m, 100.0, 100.0, 0.05, 1.0);
    assert.ok(Math.abs(cAn - cSi) <= 5e-3);
  }

  // 3. Vacuousness detector (K12 / QNT-14)
  assert.equal(checkVacuous(1e-13, 1e-12, 1.0, 0.2).vacuous, true);
  assert.equal(checkVacuous(1e-3, 1e-12, 1.5e3, 0.2).vacuous, true);
  assert.equal(checkVacuous(1e-3, 1e-12, 1.0, 60.0).vacuous, true);
  assert.equal(evaluateCriterion(0.5, 1.0, "le", { isVacuous: true }), "hampa");

  // 4. Worker parity 1 vs 4 on small mode
  const thisDir = path.dirname(fileURLToPath(import.meta.url));
  const projDir = path.resolve(thisDir, "../..");

  const c1 = smallConfig();
  c1.workers = 1;
  c1.writeOutputs = false;
  c1.projectDir = projDir;
  const r1 = await runPipeline(c1);

  const c4 = smallConfig();
  c4.workers = 4;
  c4.writeOutputs = false;
  c4.projectDir = projDir;
  const r4 = await runPipeline(c4);

  assert.equal(r1.grid_checksum_fnv1a, r4.grid_checksum_fnv1a);
});
