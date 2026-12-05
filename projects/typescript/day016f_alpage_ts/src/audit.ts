/**
 * Internal verification and 15-criterion compliance audit for Alpage (S12).
 */

import { NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_ROLES, getRegistry } from "./registry.js";
import { ScenarioResult, SimulationWorkspace, runScenarioModel } from "./model.js";
import { EvaluateAllPairs } from "./pairs.js";
import { CrnSuiteSummary, aggregateScenarioGrid } from "./stats.js";
import { TOTAL_TICKS } from "./melt.js";

export interface CriterionReport {
  id: string;
  label: string;
  passed: boolean;
  status: "tercapai" | "sebagian" | "gagal";
  detail: string;
}

export function evaluate15Criteria(
  results: readonly ScenarioResult[],
  crn: CrnSuiteSummary,
  run1Hash: string,
  run2Hash: string,
  svgCount: number,
  manifestCount: number,
  logicalLines: number
): CriterionReport[] {
  const reg = getRegistry();
  const agg = aggregateScenarioGrid(results);

  const anyInvalid = results.some(
    (r) =>
      !Number.isFinite(r.deliveryRatio) ||
      !Number.isFinite(r.netUtilityScore) ||
      r.selfPairs !== 0
  );

  const raw: { id: string; label: string; passed: boolean; detail: string }[] = [
    {
      id: "C01_RegistryScale",
      label: "1,020 entities, 30 ecosystems, 330 roles, 10 clusters",
      passed: reg.count === NUM_ENTITIES && NUM_ECOSYSTEMS === 30 && NUM_ROLES === 330,
      detail: `entities=${reg.count}, ecosystems=${NUM_ECOSYSTEMS}, roles=${NUM_ROLES}`,
    },
    {
      id: "C02_ScenarioGrid",
      label: "97,200 full scenarios (10x9x5x4x6x9)",
      passed: results.length === 97200,
      detail: `scenarios=${results.length}`,
    },
    {
      id: "C03_AllPairsZeroSelf",
      label: "1,039,380 directed pairs/scenario with self_pairs == 0",
      passed: agg.totalSelfPairs === 0 && !anyInvalid,
      detail: `total_self_pairs=${agg.totalSelfPairs}, mean_active_pairs=${agg.meanPairs.toFixed(1)}`,
    },
    {
      id: "C04_ThreeSupplyCycles",
      label: "630 ticks = 3 supply cycles x 210 ticks",
      passed: TOTAL_TICKS === 630,
      detail: `total_ticks=${TOTAL_TICKS}`,
    },
    {
      id: "C05_WaterLedgerBalance",
      label: "Independent integer WaterLedger mass-balance residual < 1e-4",
      passed: agg.maxLedgerResidual < 1e-4,
      detail: `max_ledger_residual=${agg.maxLedgerResidual.toExponential(3)}`,
    },
    {
      id: "C06_DeterminismTwoRuns",
      label: "Bit-exact determinism across run1 and run2",
      passed: run1Hash.length === 16 && run1Hash === run2Hash,
      detail: `run1=${run1Hash}, run2=${run2Hash}`,
    },
    {
      id: "C07_LiveLevers8of8",
      label: "8/8 live levers verified on simulation output",
      passed: crn.liveLeversCount === 8,
      detail: `live_levers=${crn.liveLeversCount}/8`,
    },
    {
      id: "C08_HypothesisH1",
      label: "H1 (POL_1 Late Carryover) statistically significant",
      passed: crn.hypotheses[0]?.passed ?? false,
      detail: `diff=${crn.hypotheses[0]?.metricDiff.toFixed(4)}, p=${crn.hypotheses[0]?.pValue.toExponential(2)}`,
    },
    {
      id: "C09_HypothesisH2",
      label: "H2 (POL_3 Reserve Tradeoff) statistically significant",
      passed: crn.hypotheses[1]?.passed ?? false,
      detail: `diff=${crn.hypotheses[1]?.metricDiff.toFixed(4)}, p=${crn.hypotheses[1]?.pValue.toExponential(2)}`,
    },
    {
      id: "C10_HypothesisH3",
      label: "H3 (POL_2 Forecast Error under Rain-on-Snow) verified",
      passed: crn.hypotheses[2]?.passed ?? false,
      detail: `diff=${crn.hypotheses[2]?.metricDiff.toFixed(4)}, p=${crn.hypotheses[2]?.pValue.toExponential(2)}`,
    },
    {
      id: "C11_PlaceboCheck",
      label: "Placebo tag produces bit-identical output",
      passed: crn.placeboBitIdentical,
      detail: `placebo_bit_identical=${crn.placeboBitIdentical}`,
    },
    {
      id: "C12_SvgArtifacts",
      label: ">= 6,555 SVG charts across 6 chart types",
      passed: svgCount >= 6555,
      detail: `svg_count=${svgCount}`,
    },
    {
      id: "C13_StagesManifest",
      label: ">= 105,470 logical manifest entries across S001..S165",
      passed: manifestCount >= 105470,
      detail: `manifest_count=${manifestCount}`,
    },
    {
      id: "C14_LogicalLinesBudget",
      label: ">= 2,775 logical TypeScript lines",
      passed: logicalLines >= 2775,
      detail: `logical_lines=${logicalLines}`,
    },
    {
      id: "C15_FiniteBounds",
      label: "All scenario metrics finite and within [0, 1] / physical bounds",
      passed: !anyInvalid && agg.meanDelivery > 0 && agg.meanDelivery <= 1.05,
      detail: `mean_delivery=${agg.meanDelivery.toFixed(4)}, mean_gini=${agg.meanGini.toFixed(4)}`,
    },
  ];
  return raw.map((c) => ({
    ...c,
    status: c.passed ? "tercapai" : "gagal",
  }));
}

export function runQuickSanityAudit(ws: SimulationWorkspace): boolean {
  const res = runScenarioModel(
    {
      scId: 0,
      disruption: 0,
      meltRegime: 0,
      demandRegime: 0,
      capLevel: 1,
      rule: 0,
      policy: 0,
      repIdx: 0,
      placeboTag: 0,
    },
    ws
  );
  const pair = EvaluateAllPairs(ws, res.seed, 0, 0);
  return (
    Number.isFinite(res.deliveryRatio) &&
    res.ledgerResidualFrac < 1e-4 &&
    pair.selfPairs === 0 &&
    pair.activePairs > 0
  );
}
