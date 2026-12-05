/**
 * Single consolidated self-test suite for Alpage (S12) using node:test (TS-03: exactly 1 test()).
 */

import test from "node:test";
import assert from "node:assert/strict";
import { Rng, fnv1a64String, pairHashU32 } from "../src/rng.js";
import {
  ALL_ECOSYSTEMS,
  NUM_CLUSTERS,
  NUM_ECOSYSTEMS,
  NUM_ENTITIES,
  NUM_ROLES,
  getRegistry,
} from "../src/registry.js";
import { SimulationWorkspace, runScenarioModel } from "../src/model.js";
import { EvaluateAllPairs } from "../src/pairs.js";
import { runCrnHypothesisSuite, runLeverSensitivityCheck } from "../src/stats.js";
import { FULL_SCENARIO_COUNT, buildSmallScenarioList, decodeScenarioId } from "../src/scenarios.js";
import { summarizeClusterTopologies } from "../src/domain_diagnostics.js";

test("Alpage S12 consolidated domain, determinism, conservation, and hypothesis self-test", () => {
  // 1. RNG determinism and zero-BigInt pairHashU32
  const r1 = new Rng(123456);
  const r2 = new Rng(123456);
  for (let i = 0; i < 20; i++) {
    assert.equal(r1.nextU32(), r2.nextU32());
  }
  assert.equal(pairHashU32(10, 20, 99), pairHashU32(10, 20, 99));
  assert.equal(fnv1a64String("alpage-s12").length, 16);

  // 2. Registry scale and locked ecosystems
  const reg = getRegistry();
  assert.equal(reg.count, NUM_ENTITIES);
  assert.equal(NUM_ENTITIES, 1020);
  assert.equal(NUM_ECOSYSTEMS, 30);
  assert.equal(NUM_ROLES, 330);
  assert.equal(ALL_ECOSYSTEMS[0], "AlpineBasins");
  assert.equal(ALL_ECOSYSTEMS[1], "ReservoirChains");
  assert.equal(ALL_ECOSYSTEMS[2], "ValleyFarms");
  assert.equal(ALL_ECOSYSTEMS[3], "TownIntakes");

  const clusters = summarizeClusterTopologies(reg);
  assert.equal(clusters.length, NUM_CLUSTERS);
  for (const c of clusters) {
    assert.equal(c.tierCounts[0], 1);
    assert.equal(c.tierCounts[1], 4);
    assert.equal(c.tierCounts[2], 10);
  }

  // 3. Scenario grid decoding
  assert.equal(FULL_SCENARIO_COUNT, 97200);
  const decoded = decodeScenarioId(97199);
  assert.equal(decoded.disruption, 9);
  assert.equal(decoded.meltRegime, 8);
  assert.equal(decoded.demandRegime, 4);
  assert.equal(decoded.capLevel, 3);
  assert.equal(decoded.rule, 5);
  assert.equal(decoded.policy, 8);
  assert.equal(buildSmallScenarioList().length, 540);

  // 4. WaterLedger mass-balance conservation & EvaluateAllPairs self_pairs == 0
  const ws = new SimulationWorkspace();
  const baseParams = decodeScenarioId(0);
  const mRes = runScenarioModel(baseParams, ws);
  assert.ok(Number.isFinite(mRes.deliveryRatio));
  assert.ok(mRes.ledgerResidualFrac < 1e-4, `ledger residual ${mRes.ledgerResidualFrac}`);

  const pRes = EvaluateAllPairs(ws, mRes.seed, baseParams.policy, baseParams.disruption);
  assert.equal(pRes.selfPairs, 0);
  assert.ok(pRes.activePairs > 0);
  assert.equal(pRes.sameEcoPairs + pRes.crossEcoPairs, pRes.activePairs);

  // 5. 8/8 live levers, placebo bit-identicality, and H1-H3 hypotheses
  const levers = runLeverSensitivityCheck(ws);
  assert.equal(levers.filter((l) => l.live).length, 8);

  const crn = runCrnHypothesisSuite(ws, 30);
  assert.equal(crn.placeboBitIdentical, true);
  assert.equal(crn.hypotheses.length, 3);
  for (const h of crn.hypotheses) {
    assert.ok(h.passed, `Hypothesis ${h.id} failed: diff=${h.metricDiff}, p=${h.pValue}`);
  }
});
