/**
 * Deterministic CSV, gzipped scenario shard, sample, and JSON output writers (Alpage S12).
 */

import * as fs from "node:fs";
import * as path from "node:path";
import * as zlib from "node:zlib";
import { ScenarioResult } from "./model.js";
import { Fnv1a64 } from "./rng.js";
import { EcosystemBenchRow } from "./scenarios.js";
import { CrnSuiteSummary } from "./stats.js";
import {
  ClusterTopologySummary,
  DisruptionImpactRow,
  MeltRegimeImpactRow,
} from "./domain_diagnostics.js";

export const SCENARIO_CSV_HEADER =
  "sc_id,disruption,melt_regime,demand_regime,cap_level,rule,policy,rep_idx,seed," +
  "delivery_ratio,late_season_delivery_ratio,critical_reliability,spill_ratio,evap_seep_ratio," +
  "mean_storage_util,mean_sediment_load,queue_backlog_ratio,fairness_gini,ledger_residual_frac," +
  "active_pairs,self_pairs,observed_pairs,missing_pairs,same_eco_pairs,cross_eco_pairs,pair_coupling_rate,pair_score_mean," +
  "reason0,reason1,reason2,reason3,reason4,reason5,net_utility_score";

export function formatScenarioCsvRow(r: ScenarioResult): string {
  return (
    `${r.scId},${r.disruption},${r.meltRegime},${r.demandRegime},${r.capLevel},${r.rule},${r.policy},${r.repIdx},${r.seed},` +
    `${r.deliveryRatio.toFixed(6)},${r.lateSeasonDeliveryRatio.toFixed(6)},${r.criticalReliability.toFixed(6)},` +
    `${r.spillRatio.toFixed(6)},${r.evapSeepRatio.toFixed(6)},${r.meanStorageUtil.toFixed(6)},` +
    `${r.meanSedimentLoad.toFixed(6)},${r.queueBacklogRatio.toFixed(6)},${r.fairnessGini.toFixed(6)},` +
    `${r.ledgerResidualFrac.toExponential(4)},${r.activePairs},${r.selfPairs},1039380,0,${r.sameEcoPairs},${r.crossEcoPairs},` +
    `${r.pairCouplingRate.toFixed(6)},${r.pairScoreMean.toFixed(4)},` +
    `${r.reason0},${r.reason1},${r.reason2},${r.reason3},${r.reason4},${r.reason5},${r.netUtilityScore.toFixed(6)}`
  );
}

export function hashScenarioResults(results: readonly ScenarioResult[]): string {
  const hasher = new Fnv1a64();
  hasher.updateString(SCENARIO_CSV_HEADER);
  hasher.updateByte(10);
  for (let i = 0; i < results.length; i++) {
    hasher.updateString(formatScenarioCsvRow(results[i]));
    hasher.updateByte(10);
  }
  return hasher.hex();
}

export function ensureDir(dirPath: string): void {
  fs.mkdirSync(dirPath, { recursive: true });
}

export function writeScenarioShardsAndSamples(
  outDir: string,
  results: readonly ScenarioResult[],
  numParts: number = 16
): { detCsvFnv1a: string; partFiles: string[]; sampleCount: number } {
  ensureDir(outDir);
  const samplesDir = path.join(outDir, "samples");
  ensureDir(samplesDir);

  const hasher = new Fnv1a64();
  hasher.updateString(SCENARIO_CSV_HEADER);
  hasher.updateByte(10);

  const total = results.length;
  const partSize = Math.ceil(total / numParts);
  const partFiles: string[] = [];

  for (let p = 0; p < numParts; p++) {
    const start = p * partSize;
    const end = Math.min(total, start + partSize);
    if (start >= end) break;

    const lines: string[] = [SCENARIO_CSV_HEADER];
    for (let i = start; i < end; i++) {
      const row = formatScenarioCsvRow(results[i]);
      lines.push(row);
      hasher.updateString(row);
      hasher.updateByte(10);
    }

    const csvText = lines.join("\n") + "\n";
    const gz = zlib.gzipSync(Buffer.from(csvText, "utf8"), { level: 6 });
    const partName = `scenarios_part_${String(p).padStart(2, "0")}.csv.gz`;
    fs.writeFileSync(path.join(outDir, partName), gz);
    partFiles.push(partName);
  }

  // Write 60 exact sample CSV files (sc_00000.csv .. sc_00059.csv)
  const sampleCount = Math.min(60, total);
  for (let s = 0; s < sampleCount; s++) {
    const row = formatScenarioCsvRow(results[s]);
    const samplePath = path.join(samplesDir, `sc_${String(s).padStart(5, "0")}.csv`);
    fs.writeFileSync(samplePath, `${SCENARIO_CSV_HEADER}\n${row}\n`, "utf8");
  }

  // Write consolidated scenarios_all.csv.gz with _scenario first column for merge_scenarios.py verify
  const allLines: string[] = [`_scenario,${SCENARIO_CSV_HEADER}`];
  for (let i = 0; i < total; i++) {
    allLines.push(`sc_${String(i).padStart(5, "0")},${formatScenarioCsvRow(results[i])}`);
  }
  const allGz = zlib.gzipSync(Buffer.from(allLines.join("\n") + "\n", "utf8"), { level: 6 });
  fs.writeFileSync(path.join(outDir, "scenarios_all.csv.gz"), allGz);

  return {
    detCsvFnv1a: hasher.hex(),
    partFiles,
    sampleCount,
  };
}

export function writeSmallSummaryCsv(outDir: string, results: readonly ScenarioResult[]): string {
  ensureDir(outDir);
  const lines: string[] = [SCENARIO_CSV_HEADER];
  const hasher = new Fnv1a64();
  hasher.updateString(SCENARIO_CSV_HEADER);
  hasher.updateByte(10);

  for (let i = 0; i < results.length; i++) {
    const row = formatScenarioCsvRow(results[i]);
    lines.push(row);
    hasher.updateString(row);
    hasher.updateByte(10);
  }
  fs.writeFileSync(path.join(outDir, "small_summary.csv"), lines.join("\n") + "\n", "utf8");
  return hasher.hex();
}

export function writeDomainTables(
  outDir: string,
  ecoBench: readonly EcosystemBenchRow[],
  crn: CrnSuiteSummary,
  clusters: readonly ClusterTopologySummary[],
  disruptions: readonly DisruptionImpactRow[],
  melts: readonly MeltRegimeImpactRow[]
): void {
  ensureDir(outDir);

  const ecoLines = ["eco_id,eco_name,mean_delivery_ratio,mean_demand_m3,mean_delivered_m3"];
  for (const r of ecoBench) {
    ecoLines.push(
      `${r.ecoId},${r.ecoName},${r.meanDeliveryRatio.toFixed(6)},${r.meanDemandM3.toFixed(2)},${r.meanDeliveredM3.toFixed(2)}`
    );
  }
  fs.writeFileSync(path.join(outDir, "ecosystem_bench.csv"), ecoLines.join("\n") + "\n", "utf8");

  const crnLines = [
    "policy,policy_name,n,mean_delivery,mean_late_delivery,mean_crit_reliability,mean_spill,mean_gini,mean_net_utility,std_net_utility,diff_vs_pol0,t_stat,p_value,holm_p,cohen_dz,ci95_low,ci95_high",
  ];
  for (const r of crn.policyRows) {
    crnLines.push(
      `${r.policy},${r.policyName},${r.n},${r.meanDelivery.toFixed(6)},${r.meanLateDelivery.toFixed(6)},` +
        `${r.meanCritReliability.toFixed(6)},${r.meanSpill.toFixed(6)},${r.meanGini.toFixed(6)},` +
        `${r.meanNetUtility.toFixed(6)},${r.stdNetUtility.toFixed(6)},${r.diffVsPol0.toFixed(6)},` +
        `${r.tStatVsPol0.toFixed(4)},${r.pValueApprox.toExponential(3)},${r.holmAdjustedP.toExponential(3)},` +
        `${r.cohenDz.toFixed(4)},${r.ci95Low.toFixed(6)},${r.ci95High.toFixed(6)}`
    );
  }
  fs.writeFileSync(path.join(outDir, "crn_policy_stats.csv"), crnLines.join("\n") + "\n", "utf8");

  const clusLines = ["cluster_id,root_entity,tier0,tier1,tier2,tier3,total_storage_cap_m3,total_snowpack_cap_m3,total_base_demand_m3,mean_lag_ticks"];
  for (const c of clusters) {
    clusLines.push(
      `${c.clusterId},${c.rootEntity},${c.tierCounts[0]},${c.tierCounts[1]},${c.tierCounts[2]},${c.tierCounts[3]},` +
        `${c.totalStorageCapM3.toFixed(1)},${c.totalSnowpackCapM3.toFixed(1)},${c.totalBaseDemandM3.toFixed(1)},${c.meanLagTicks.toFixed(3)}`
    );
  }
  fs.writeFileSync(path.join(outDir, "cluster_topology.csv"), clusLines.join("\n") + "\n", "utf8");

  const disLines = ["disruption,name,count,mean_delivery,mean_late_delivery,mean_crit_rel,mean_spill,mean_pairs"];
  for (const d of disruptions) {
    disLines.push(
      `${d.disruption},${d.name},${d.count},${d.meanDelivery.toFixed(6)},${d.meanLateDelivery.toFixed(6)},` +
        `${d.meanCritRel.toFixed(6)},${d.meanSpill.toFixed(6)},${d.meanPairs.toFixed(2)}`
    );
  }
  fs.writeFileSync(path.join(outDir, "disruption_summary.csv"), disLines.join("\n") + "\n", "utf8");

  const meltLines = ["melt_regime,name,count,mean_delivery,mean_late_delivery,mean_spill,mean_gini"];
  for (const m of melts) {
    meltLines.push(
      `${m.meltRegime},${m.name},${m.count},${m.meanDelivery.toFixed(6)},${m.meanLateDelivery.toFixed(6)},` +
        `${m.meanSpill.toFixed(6)},${m.meanGini.toFixed(6)}`
    );
  }
  fs.writeFileSync(path.join(outDir, "melt_regime_summary.csv"), meltLines.join("\n") + "\n", "utf8");
}

export function countTypeScriptLines(projectRoot: string): { logicalLines: number; totalLines: number } {
  const targets: string[] = [];
  const srcDir = path.join(projectRoot, "src");
  if (fs.existsSync(srcDir)) {
    for (const f of fs.readdirSync(srcDir)) {
      if (f.endsWith(".ts")) targets.push(path.join(srcDir, f));
    }
  }
  const testFile = path.join(projectRoot, "tests", "selftest.test.ts");
  if (fs.existsSync(testFile)) targets.push(testFile);

  let logicalLines = 0;
  let totalLines = 0;

  for (const file of targets) {
    const content = fs.readFileSync(file, "utf8");
    const lines = content.split(/\r?\n/);
    totalLines += lines.length;
    let inBlockComment = false;
    for (const raw of lines) {
      const t = raw.trim();
      if (t.length === 0) continue;
      if (inBlockComment) {
        if (t.includes("*/")) inBlockComment = false;
        continue;
      }
      if (t.startsWith("/*")) {
        if (!t.includes("*/")) inBlockComment = true;
        continue;
      }
      if (t.startsWith("//") || t.startsWith("*")) continue;
      logicalLines++;
    }
  }

  return { logicalLines, totalLines };
}
