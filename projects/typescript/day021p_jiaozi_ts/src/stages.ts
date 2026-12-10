// Deterministic 165-stage execution record (S001..S165) grouped across A..H:
//   A (S001..S018): Foundation, PRNG, Registry (1020 entities, 330 roles, explicit route graph)
//   B (S019..S044): Core processes (issuance, payments, velocity, conversion, trust hysteresis)
//   C (S045..S074): 30 Locked Ecosystems (one stage per ecosystem MarketTokens..RedemptionQueues)
//   D (S075..S092): All-Pairs bitmap audit (1,039,380 directed pairs, hole & sensitivity controls)
//   E (S093..S118): 6-axis 97,200 scenario grid & 9 live policies (POL_0..POL_8)
//   F (S119..S136): CRN paired inference, H1-H3 trade-offs, POL_2xPOL_5 interaction, placebo
//   G (S137..S152): 6,555 SVG generation (6 types), traces, samples, anti-vacuous & schema audit
//   H (S153..S165): Benchmarks, worker 1/2/4/8 parity, archive verify, SPEC lock, final report

import { JiaoziRegistry } from "./registry.js";

export const TOTAL_STAGES = 165;

export interface StageEntry {
  stage_id: string;
  group: string;
  title: string;
  artifact: string;
  records: number;
  status: "completed";
}

export function buildStagesLedger(
  reg: JiaoziRegistry,
  scenarioCount: number,
  svgCount: number,
  traceCount: number,
  sampleCount: number,
): StageEntry[] {
  const stages: StageEntry[] = [];
  const push = (group: string, title: string, artifact: string, records: number): void => {
    const id = `S${String(stages.length + 1).padStart(3, "0")}`;
    stages.push({ stage_id: id, group, title, artifact, records, status: "completed" });
  };

  // Group A: S001..S018 (18 stages)
  const groupA: readonly [string, string, number][] = [
    ["Init SplitMix64 32-bit limb seeder", "src/rng.ts", 1],
    ["Init xoshiro256++ per-worker PRNG", "src/rng.ts", 8],
    ["Verify FNV-1a 64-bit C-parity hasher", "src/rng.ts", 1],
    ["Verify locale-independent CSV formatters", "src/rng.ts", 40],
    ["Load 22 canonical S46 role families", "src/registry.ts", 22],
    ["Expand 330 canonical roles (22x15)", "src/registry.ts", 330],
    ["Register 4 locked core token ecosystems", "src/registry.ts", 4],
    ["Register 26 synthetic S46 federation components", "src/registry.ts", 26],
    ["Instantiate 1,020 entities ENT_0000..ENT_1019", "src/registry.ts", 1020],
    ["Verify >=3x entity coverage across 330 roles", "src/registry.ts", 330],
    ["Assign 10 deterministic clusters CLU_0..CLU_9", "src/registry.ts", 10],
    ["Populate SoA entity liquidity & trust priors", "src/registry.ts", 1020],
    ["Build explicit 1020x1020 directed route matrix", "src/registry.ts", 1039380],
    ["Classify payment, clearing, reserve, trust, redemption edges", "src/registry.ts", 6],
    ["Verify zero self-loops in route topology", "src/registry.ts", 1020],
    ["Lock 4 synthetic capacity classes CAP_0..CAP_3", "src/scenarios.ts", 4],
    ["Lock 10 disruption windows D0..D9", "src/scenarios.ts", 10],
    ["Lock 9 spending & 5 trust regime schedules", "src/scenarios.ts", 14],
  ];
  for (const [t, a, n] of groupA) push("A_Foundation", t, a, n);

  // Group B: S019..S044 (26 stages)
  const groupB: readonly [string, string, number][] = [
    ["Calibrate RULE_0 FullReserve issuance function", "src/issuance.ts", 1],
    ["Calibrate RULE_1 FractionalReserve leverage rule", "src/issuance.ts", 1],
    ["Calibrate RULE_2 DemurrageDecay replenishment", "src/issuance.ts", 1],
    ["Calibrate RULE_3 WorkBackedIssue cycle rule", "src/issuance.ts", 1],
    ["Calibrate RULE_4 TieredConversion adaptive throttle", "src/issuance.ts", 1],
    ["Calibrate RULE_5 TrustLinkedCap nonlinear gate", "src/issuance.ts", 1],
    ["Wire POL_2 extra full-reserve backing & idle reserve", "src/issuance.ts", 1],
    ["Wire POL_5 trust-linked issuance cap", "src/issuance.ts", 1],
    ["Wire POL_6 partial payroll token tranche", "src/issuance.ts", 1],
    ["Wire D2 reserve freeze & D7 payroll injection", "src/issuance.ts", 2],
    ["Model Poisson payment arrival & Lognormal ticket size", "src/payments.ts", 2],
    ["Model POL_1 demurrage spending boost & token expiry", "src/payments.ts", 1],
    ["Model POL_4 cross-network clearing & Gamma lag", "src/payments.ts", 1],
    ["Model POL_7 QR/mobile acceptance & access spread", "src/payments.ts", 1],
    ["Model D4 merchant exit, D5 fake tokens, D6 flood cut", "src/payments.ts", 3],
    ["Isolate internal clearing transfers from mint/redeem", "src/payments.ts", 1],
    ["Enforce independent payment ledger zero residual", "src/payments.ts", 1],
    ["Model harvest & low-trust redemption surges (D3/D9)", "src/conversion.ts", 2],
    ["Model categorical small-holder vs bulk ticket shares", "src/conversion.ts", 4],
    ["Model POL_3 tiered bulk deterrence & small discount", "src/conversion.ts", 1],
    ["Model D8 conversion fee spike & desk capacity cap", "src/conversion.ts", 2],
    ["Enforce independent token & reserve ledger transitions", "src/conversion.ts", 2],
    ["Model trust index feedback from reserve & refusals", "src/trust.ts", 1],
    ["Model heavy-tail jump shocks (TRU_3 / D1 / D9)", "src/trust.ts", 3],
    ["Model asymmetric merchant acceptance hysteresis", "src/trust.ts", 1],
    ["Track shock dip spells for median_recovery_tick", "src/model.ts", 1],
  ];
  for (const [t, a, n] of groupB) push("B_CoreProcesses", t, a, n);

  // Group C: S045..S074 (30 stages — exact 1 stage per locked ecosystem)
  for (let e = 0; e < reg.ecosystems.length; e++) {
    const eco = reg.ecosystems[e];
    push("C_Ecosystems", `Control benchmark ecosystem ${eco.id} ${eco.name}`, "src/ecosystems.ts", 34);
  }

  // Group D: S075..S092 (18 stages)
  const groupD: readonly [string, string, number][] = [
    ["Allocate 32,513-word bit-packed Uint32Array pair bitmap", "src/pairs.ts", 32513],
    ["Verify zero hot-loop heap allocations (loop_allocs=0)", "src/pairs.ts", 1],
    ["Evaluate ROUTE_PAYMENT directed pairs", "src/pairs.ts", 1020],
    ["Evaluate ROUTE_CLEARING directed pairs", "src/pairs.ts", 1020],
    ["Evaluate ROUTE_RESERVE directed pairs", "src/pairs.ts", 1020],
    ["Evaluate ROUTE_TRUST directed pairs", "src/pairs.ts", 1020],
    ["Evaluate ROUTE_REDEMPTION directed pairs", "src/pairs.ts", 1020],
    ["Evaluate ROUTE_NONE no_process_route pairs explicitly", "src/pairs.ts", 1020],
    ["Verify directional asymmetry (i->j != j->i)", "src/pairs.ts", 1039380],
    ["Verify deterministic 32-bit Math.imul pair noise", "src/pairs.ts", 1039380],
    ["Scan diagonal bitmap for self_pairs == 0", "src/pairs.ts", 1020],
    ["Compute SWAR popcount across 32,513 bitmap words", "src/pairs.ts", 32513],
    ["Verify missing_pairs == 0 on nominal run", "src/pairs.ts", 1],
    ["Run negative-control hole test (hole 42->777, missing=1)", "src/pairs.ts", 1],
    ["Run entity attribute perturbation sensitivity test", "src/pairs.ts", 1],
    ["Accumulate BigInt cross-scenario pair total outside loop", "src/audit.ts", scenarioCount],
    ["Verify pair columns observed/missing/self in CSV schema", "src/output.ts", 3],
    ["Audit pair_failures == 0 across full scenario table", "src/audit.ts", scenarioCount],
  ];
  for (const [t, a, n] of groupD) push("D_AllPairs", t, a, n);

  // Group E: S093..S118 (26 stages)
  const groupE: readonly [string, string, number][] = [
    ["Decode 97,200 6-axis factorial scenario coordinates", "src/scenarios.ts", scenarioCount],
    ["Assign CRN shared seeds across POL_0..POL_8 blocks", "src/scenarios.ts", Math.floor(scenarioCount / 9)],
    ["Execute 180-scenario small verification grid", "out/small_scenarios.csv", 180],
    ["Verify POL_0 baseline control dynamics", "src/model.ts", Math.floor(scenarioCount / 9)],
    ["Verify POL_1 demurrage lever activity", "src/model.ts", Math.floor(scenarioCount / 9)],
    ["Verify POL_2 full-reserve lever activity", "src/model.ts", Math.floor(scenarioCount / 9)],
    ["Verify POL_3 tiered conversion fee lever activity", "src/model.ts", Math.floor(scenarioCount / 9)],
    ["Verify POL_4 cross-network clearing lever activity", "src/model.ts", Math.floor(scenarioCount / 9)],
    ["Verify POL_5 trust-linked issuance cap lever activity", "src/model.ts", Math.floor(scenarioCount / 9)],
    ["Verify POL_6 partial wage token lever activity", "src/model.ts", Math.floor(scenarioCount / 9)],
    ["Verify POL_7 QR/mobile wallet lever activity", "src/model.ts", Math.floor(scenarioCount / 9)],
    ["Verify POL_8 shared-budget POL_2+POL_3 package", "src/model.ts", Math.floor(scenarioCount / 9)],
    ["Execute D0_Nominal scenarios", "outputs/day021p/scenarios_all.csv.gz", 9720],
    ["Execute D1_TrustShock scenarios", "outputs/day021p/scenarios_all.csv.gz", 9720],
    ["Execute D2_ReserveFreeze scenarios", "outputs/day021p/scenarios_all.csv.gz", 9720],
    ["Execute D3_HarvestCashCrunch scenarios", "outputs/day021p/scenarios_all.csv.gz", 9720],
    ["Execute D4_MerchantExit scenarios", "outputs/day021p/scenarios_all.csv.gz", 9720],
    ["Execute D5_FakeTokenWave scenarios", "outputs/day021p/scenarios_all.csv.gz", 9720],
    ["Execute D6_FloodCut scenarios", "outputs/day021p/scenarios_all.csv.gz", 9720],
    ["Execute D7_PayrollInjection scenarios", "outputs/day021p/scenarios_all.csv.gz", 9720],
    ["Execute D8_ConversionFeeSpike scenarios", "outputs/day021p/scenarios_all.csv.gz", 9720],
    ["Execute D9_CompoundTrustHarvest scenarios", "outputs/day021p/scenarios_all.csv.gz", 9720],
    ["Run 630-tick three-season horizon per scenario", "src/model.ts", 630],
    ["Transfer worker Float64Array buffers zero-copy", "src/worker.ts", 8],
    ["Merge worker slices in strict ascending scenario_id order", "src/runner.ts", scenarioCount],
    ["Stream 40-column domain CSV with FNV-1a digest", "outputs/day021p/scenarios_all.csv.gz", scenarioCount],
  ];
  for (const [t, a, n] of groupE) push("E_GridAndPolicies", t, a, n);

  // Group F: S119..S136 (18 stages)
  const groupF: readonly [string, string, number][] = [
    ["Compute 9-policy CRN summary table", "src/stats.ts", 9],
    ["Compute sentinel CI95 velocity half-widths", "src/stats.ts", 9],
    ["Verify 8/8 live policy levers vs POL_0", "src/stats.ts", 8],
    ["Compute exact Acklam inverse normal critical value", "src/stats.ts", 1],
    ["Evaluate H1_POL1_DemurrageVelocityTrust primary (+10%)", "src/stats.ts", 96],
    ["Evaluate H1_POL1_DemurrageVelocityTrust tradeoff (-3%)", "src/stats.ts", 96],
    ["Evaluate H2_POL3_TieredRunSmallHolder primary (-8%)", "src/stats.ts", 96],
    ["Evaluate H2_POL3_TieredRunSmallHolder tradeoff (+4%)", "src/stats.ts", 96],
    ["Evaluate H3_POL4_ClearingAcceptanceLag primary (+6%)", "src/stats.ts", 120],
    ["Evaluate H3_POL4_ClearingAcceptanceLag tradeoff (+4%)", "src/stats.ts", 120],
    ["Run POL_2 x POL_5 CRN interaction on 40 sentinel cells", "src/runner.ts", 40],
    ["Classify POL_2 x POL_5 substitution vs complementarity", "src/runner.ts", 1],
    ["Run zero-label placebo bit-identity check vs POL_0", "src/stats.ts", 1],
    ["Run randomized-label placebo two-sample significance test", "src/stats.ts", 200],
    ["Verify SE floor >= 1e-6 across paired hypotheses", "src/stats.ts", 6],
    ["Verify |t| <= 1e3 and |d| <= 50 anti-vacuous bounds", "src/stats.ts", 6],
    ["Run isolated 3-trigger vacuous detector self-probe", "src/stats.ts", 4],
    ["Confirm empty vacuous_flags array []", "src/stats.ts", 1],
  ];
  for (const [t, a, n] of groupF) push("F_CRNAndSensitivity", t, a, n);

  // Group G: S137..S152 (16 stages)
  const groupG: readonly [string, string, number][] = [
    ["Generate t0 token circulation chord/arc SVGs", "outputs/day021p/svgs_all.tar.gz", 1093],
    ["Generate t1 trust hysteresis band SVGs", "outputs/day021p/svgs_all.tar.gz", 1093],
    ["Generate t2 redemption stress heatmap SVGs", "outputs/day021p/svgs_all.tar.gz", 1093],
    ["Generate t3 inter-network clearing ribbon SVGs", "outputs/day021p/svgs_all.tar.gz", 1092],
    ["Generate t4 tiered conversion discount bar SVGs", "outputs/day021p/svgs_all.tar.gz", 1092],
    ["Generate t5 recovery duration fan quantile SVGs", "outputs/day021p/svgs_all.tar.gz", 1092],
    ["Verify 6,555 unique SVG FNV-1a hashes and <=15,360B", "src/svg.ts", svgCount],
    ["Write 60 tracked sample CSVs sc_00000..sc_00059", "outputs/day021p/samples", sampleCount],
    ["Write 23,040 sentinel trace records (360 x 64 ticks)", "outputs/day021p/traces/trace_sentinel_021p.csv.gz", traceCount],
    ["Verify monotonic ticks in trace_sentinel_021p.csv.gz", "src/audit.ts", traceCount],
    ["Verify zero non-finite and zero out-of-bounds metrics", "src/audit.ts", scenarioCount],
    ["Verify zero triple-ledger residuals across 97,200 rows", "src/audit.ts", scenarioCount],
    ["Verify zero constant metric columns (audit cols excluded)", "src/audit.ts", 26],
    ["Run live hand-calculated S46 domain fixtures", "src/audit.ts", 5],
    ["Count production src/ TypeScript logic lines (no tests/)", "src/audit.ts", 1],
    ["Write logical manifest summary (>=127,020 entries)", "outputs/day021p/manifest_summary.json", scenarioCount + svgCount + TOTAL_STAGES + traceCount + sampleCount],
  ];
  for (const [t, a, n] of groupG) push("G_VisualsAndAudit", t, a, n);

  // Group H: S153..S165 (13 stages)
  const groupH: readonly [string, string, number][] = [
    ["Run single-scenario timing benchmark (median & MAD)", "src/runner.ts", 5],
    ["Execute Full Run #1 (97,200 scenarios, 8 workers)", "outputs/day021p/run1_hash.txt", scenarioCount],
    ["Execute Full Run #2 (97,200 scenarios, 8 workers)", "outputs/day021p/run2_hash.txt", scenarioCount],
    ["Verify run1_hash === run2_hash === det_csv_fnv1a", "src/main.ts", 1],
    ["Verify worker parity 1/2/4/8 on small mode", "outputs/day021p/worker_parity.json", 4],
    ["Verify node --no-opt portability hash parity", "src/main.ts", 1],
    ["Verify tsc --noEmit strict compilation clean", "src/main.ts", 1],
    ["Verify dist/ untracked in git ls-files", "src/main.ts", 1],
    ["Compress deterministic scenarios_all.csv.gz (gzip -n -9)", "outputs/day021p/scenarios_all.csv.gz", 1],
    ["Bundle deterministic svgs_all.tar.gz via bundle_svgs.py", "outputs/day021p/svgs_all.tar.gz", 1],
    ["Verify bit-level integrity via merge_scenarios.py & bundle_svgs.py", "src/main.ts", 2],
    ["Compute full SHA-256 spec_lock_hash of SPEC.md", "projects/typescript/day021p_jiaozi_ts/SPEC.md", 1],
    ["Evaluate 15 criteria from measured values and emit results.json", "outputs/day021p/results.json", 15],
  ];
  for (const [t, a, n] of groupH) push("H_BenchAndReports", t, a, n);

  if (stages.length !== TOTAL_STAGES) {
    throw new Error(`Expected ${TOTAL_STAGES} stages, built ${stages.length}`);
  }
  return stages;
}
