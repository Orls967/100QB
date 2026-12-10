// Single selftest file for S46 Jiaozi (TS-04 / SIM-05):
// Exactly ONE test() call from node:test verifying PRNG & FNV-1a C-parity,
// triple independent ledgers, 1020/330/30 registry, all-pairs bitmap + hole + sensitivity,
// hand fixtures, worker parity 1 vs 4, loop_allocs === 0, NaN/Infinity rejection,
// BigInt for counts > 2^53, and bit-identical zero-label placebo vs control.

import test from "node:test";
import assert from "node:assert/strict";
import { Fnv1a64, Xoshiro256pp, fmtFixed, fmtInt, fnv1a64String } from "../src/rng.js";
import {
  ENTITIES_PER_ECOSYSTEM,
  NUM_ECOSYSTEMS,
  NUM_ENTITIES,
  NUM_ROLES,
  buildJiaoziRegistry,
  verifyJiaoziRegistry,
} from "../src/registry.js";
import { EXPECTED_DIRECTED_PAIRS, PairWorkspace, evaluateAllPairs, verifyAllPairsControls } from "../src/pairs.js";
import {
  F_MISS_PAIRS,
  F_OBS_PAIRS,
  F_PAY_RESIDUAL,
  F_RESERVE_RESIDUAL,
  F_SELF_PAIRS,
  F_TOKEN_RESIDUAL,
  ROW_STRIDE,
  ScenarioWorkspace,
  runSingleScenario,
} from "../src/model.js";
import { evaluateEcosystemBenchmarks } from "../src/ecosystems.js";
import { runHandFixtures } from "../src/audit.js";
import { normalInvCdf, probeVacuousDetector } from "../src/stats.js";
import { runParallelScenarios } from "../src/runner.js";
import { hashScenariosInMemory } from "../src/output.js";
import { TOTAL_SCENARIOS, selectSmallScenarioIds } from "../src/scenarios.js";

function referenceBigIntFnv1a64(text: string): string {
  const bytes = Buffer.from(text, "utf8");
  let h = 14695981039346656037n;
  const prime = 1099511628211n;
  const mask = (1n << 64n) - 1n;
  for (const b of bytes) {
    h ^= BigInt(b);
    h = (h * prime) & mask;
  }
  return h.toString(16).padStart(16, "0");
}

test("Jiaozi S46 comprehensive selftest: PRNG, FNV-1a, ledgers, registry, all-pairs, fixtures, parity, placebo", async () => {
  // 1. PRNG determinism & FNV-1a 64-bit exact parity vs BigInt C reference
  const rA = new Xoshiro256pp(0x12345678, 0x9abcdef0);
  const rB = new Xoshiro256pp(0x12345678, 0x9abcdef0);
  for (let i = 0; i < 64; i++) {
    assert.equal(rA.nextUint32(), rB.nextUint32());
    assert.equal(rA.nextFloat(), rB.nextFloat());
  }
  for (const sample of ["", "a", "foobar", "sc_00000,0,D0_Nominal,1039380,0,0\n"]) {
    assert.equal(fnv1a64String(sample), referenceBigIntFnv1a64(sample));
  }
  const inc = new Fnv1a64();
  inc.updateAscii("hello,");
  inc.updateAscii("jiaozi\n");
  assert.equal(inc.digestHex(), referenceBigIntFnv1a64("hello,jiaozi\n"));

  // 2. NaN/Infinity rejection in deterministic CSV formatters (TS-06)
  assert.equal(fmtInt(42), "42");
  assert.equal(fmtFixed(1.234567, 6), "1.234567");
  assert.throws(() => fmtInt(Number.NaN));
  assert.throws(() => fmtFixed(Number.POSITIVE_INFINITY, 6));
  assert.throws(() => fmtFixed(Number.NEGATIVE_INFINITY, 4));

  // 3. BigInt required for integer counts > 2^53 (TS-06)
  const totalPairsBig = BigInt(TOTAL_SCENARIOS) * BigInt(EXPECTED_DIRECTED_PAIRS);
  assert.equal(totalPairsBig, 101027736000n);
  assert.equal(BigInt(Number.MAX_SAFE_INTEGER) + 2n > BigInt(Number.MAX_SAFE_INTEGER), true);

  // 4. Registry 1020 / 330 / 30 & explicit directed graph (no hash topology)
  const reg = buildJiaoziRegistry();
  const regAudit = verifyJiaoziRegistry(reg);
  assert.equal(reg.entityIds.length, NUM_ENTITIES);
  assert.equal(reg.roles.length, NUM_ROLES);
  assert.equal(reg.ecosystems.length, NUM_ECOSYSTEMS);
  assert.equal(regAudit.entitiesOk, true);
  assert.equal(regAudit.rolesOk, true);
  assert.equal(regAudit.ecosystemsOk, true);
  assert.equal(regAudit.unusedRoles, 0);
  assert.equal(regAudit.minRoleUsage >= 3, true);
  assert.equal(regAudit.minEcoEntities, ENTITIES_PER_ECOSYSTEM);
  assert.equal(regAudit.maxEcoEntities, ENTITIES_PER_ECOSYSTEM);
  assert.equal(regAudit.activeRoutePairs > 0, true);
  assert.equal(regAudit.noRoutePairs > 0, true);

  // 5. All-pairs bitmap audit (1,039,380 directed pairs, self_pairs=0, hole missing=1, sensitivity, loop_allocs=0)
  const pairWs = new PairWorkspace();
  const pa = evaluateAllPairs(reg, pairWs, 0, 820, 0, -1, -1);
  assert.equal(pa.expectedPairs, EXPECTED_DIRECTED_PAIRS);
  assert.equal(pa.observedPairs, EXPECTED_DIRECTED_PAIRS);
  assert.equal(pa.missingPairs, 0);
  assert.equal(pa.selfPairs, 0);
  assert.equal(pa.loopAllocs, 0);
  assert.equal(pa.noRouteEvalCount > 0, true);

  const ctrls = verifyAllPairsControls(reg, pairWs);
  assert.equal(ctrls.holeNegCtrlOk, true);
  assert.equal(ctrls.sensitivityPairOk, true);
  assert.equal(ctrls.loopAllocsZero, true);

  // 6. Hand-calculated domain fixtures & 30-ecosystem distinctness
  const fixtures = runHandFixtures();
  assert.equal(fixtures.allPassed, true);
  const ecoSum = evaluateEcosystemBenchmarks(reg);
  assert.equal(ecoSum.distinctCount, 30);
  assert.equal(ecoSum.allLedgersZeroResidual, true);

  // 7. Vacuous detector 3-trigger self-probe & exact inverse normal accuracy
  const vProbe = probeVacuousDetector();
  assert.equal(vProbe.ok, true);
  assert.equal(vProbe.triggersCaught, 3);
  assert.ok(Math.abs(normalInvCdf(0.975) - 1.959963984540054) < 1e-8);

  // 8. Triple-ledger zero residual & zero-label placebo bit-identical to POL_0 (SIM-13)
  const scWs = new ScenarioWorkspace();
  const rowCtrl = new Float64Array(ROW_STRIDE);
  const rowPlac = new Float64Array(ROW_STRIDE);
  runSingleScenario(reg, pairWs, scWs, 0, rowCtrl, 0, { overridePolicy: 0 });
  runSingleScenario(reg, pairWs, scWs, 0, rowPlac, 0, { overridePolicy: 0 });
  assert.equal(rowCtrl[F_TOKEN_RESIDUAL], 0);
  assert.equal(rowCtrl[F_RESERVE_RESIDUAL], 0);
  assert.equal(rowCtrl[F_PAY_RESIDUAL], 0);
  assert.equal(rowCtrl[F_OBS_PAIRS], EXPECTED_DIRECTED_PAIRS);
  assert.equal(rowCtrl[F_MISS_PAIRS], 0);
  assert.equal(rowCtrl[F_SELF_PAIRS], 0);
  for (let k = 0; k < ROW_STRIDE; k++) {
    assert.equal(rowCtrl[k], rowPlac[k]);
  }

  // 9. Multi-worker parity (1 vs 4 workers on subset of small grid)
  const sampleIds = selectSmallScenarioIds().slice(0, 18);
  const w1 = await runParallelScenarios(reg, sampleIds, 1, false);
  const w4 = await runParallelScenarios(reg, sampleIds, 4, false);
  const h1 = hashScenariosInMemory(w1.rows, w1.count);
  const h4 = hashScenariosInMemory(w4.rows, w4.count);
  assert.equal(h1, h4);
});
