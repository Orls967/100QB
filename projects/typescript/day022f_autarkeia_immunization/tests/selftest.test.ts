import assert from "node:assert/strict";
import test from "node:test";
import { buildAssetProfile } from "../src/assets.js";
import { CurveParams, nsSpotFromForwardQuad, nsSpotRate } from "../src/curve.js";
import { runVacuousDetectorProbes } from "../src/evaluate.js";
import {
  buildFullGridSpecs,
  buildSmallGridSpecs,
  computeGridChecksum,
  evaluateSingleCell,
  findCellByKey,
} from "../src/grid.js";
import { computeRelativeSurplus, taylorSecondOrderBound } from "../src/immunization.js";
import { computeKrdProfile } from "../src/krd.js";
import { buildLiabilityProfile } from "../src/liabilities.js";
import { cholesky3x3, generateSharedMcDraws } from "../src/montecarlo.js";
import { invNormalCdf, Xoshiro256PP } from "../src/rng.js";
import { buildDeterministicShocks } from "../src/shocks.js";
import { runGridWorkers } from "../src/worker.js";

test("Autarkeia Q39 selftest", async () => {
  // 1. PRNG fixed vector & z_crit
  const r1 = new Xoshiro256PP(2026121139);
  const r2 = new Xoshiro256PP(2026121139);
  for (let i = 0; i < 16; i++) assert.equal(r1.uniform01(), r2.uniform01());
  const zCrit = invNormalCdf(1.0 - 0.05 / 20.0);
  assert.ok(Math.abs(zCrit - 2.807) < 1e-3);

  // 2. Nelson-Siegel limit t->0 & forward quadrature
  const curve: CurveParams = { beta0: 0.04, beta1: -0.01, beta2: 0.01 };
  assert.ok(Math.abs(nsSpotRate(1e-9, curve) - 0.03) < 1e-8);
  assert.ok(Math.abs(nsSpotRate(10, curve) - nsSpotFromForwardQuad(10, curve)) < 1e-10);

  // 3. Liabilities, assets, convexity identity, & convex dominance hand fixture (L1 + A3 barbell {1,30})
  const liab1 = buildLiabilityProfile("L1", curve);
  const bar3 = buildAssetProfile("A3", liab1);
  assert.ok(Math.abs(bar3.duration - liab1.duration) < 1e-10);
  assert.ok(Math.abs((bar3.convexity - liab1.convexity) - (bar3.timeVariance - liab1.timeVariance)) < 1e-10);
  for (const d of [-0.04, -0.01, 0.0, 0.01, 0.04]) {
    assert.ok(computeRelativeSurplus(bar3, liab1, d, 0, 0) >= -1e-12);
  }

  // 4. Bullet vs spread liability, cashflow matching S==0, & Taylor bound
  const liab2 = buildLiabilityProfile("L2", curve);
  const bul1 = buildAssetProfile("A1", liab2);
  const match5 = buildAssetProfile("A5", liab2);
  assert.ok(computeRelativeSurplus(bul1, liab2, 0.01, 0, 0) < 0);
  assert.ok(Math.abs(computeRelativeSurplus(match5, liab2, 0.02, -0.01, 0.01)) < 1e-12);
  const s100 = computeRelativeSurplus(bar3, liab1, 0.01, 0, 0);
  const rem = Math.abs(s100 - 0.5 * (bar3.convexity - liab1.convexity) * 1e-4);
  assert.ok(rem <= taylorSecondOrderBound(bar3, liab1, 0.01) + 1e-14);

  // 5. KRD partition sum == D & Cholesky
  const krd = computeKrdProfile(liab2);
  let sumK = 0;
  for (let i = 0; i < krd.krd.length; i++) sumK += krd.krd[i];
  assert.ok(Math.abs(sumK - liab2.duration) < 1e-12);

  const mc = generateSharedMcDraws(200, 2026121139);
  const chol = cholesky3x3(mc.targetCov);
  assert.ok(Math.abs(chol[0] - 0.01) < 1e-14);

  // 6. Worker 1 vs 4 parity, zero-shock placebo, CRN two-path bit-identical, ID lookup, & vacuous probes
  const shocks = buildDeterministicShocks();
  const sSpecs = buildSmallGridSpecs();
  const g1 = await runGridWorkers(sSpecs, shocks, mc, 1, []);
  const g4 = await runGridWorkers(sSpecs, shocks, mc, 4, []);
  assert.equal(computeGridChecksum(g1), computeGridChecksum(g4));
  for (const r of g1) {
    assert.ok(r.zeroShockAbs < 1e-14);
    assert.ok(Number.isFinite(r.mcSurplusMean));
  }
  const cCopy = evaluateSingleCell(sSpecs[0], shocks, mc, false);
  assert.equal(cCopy.mcSurplusMean, g1[0].mcSurplusMean);

  const fullDummy = buildFullGridSpecs().map((spec) => ({ spec } as any));
  assert.equal(fullDummy.length, 720);
  assert.ok(findCellByKey(fullDummy, "L2", "A3", 0.03, 0.0, 0.0) !== undefined);
  assert.equal(runVacuousDetectorProbes(), 3);
});
