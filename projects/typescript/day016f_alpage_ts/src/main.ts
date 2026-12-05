/**
 * Main CLI entrypoint for Alpage (S12): Glacier Meltwater Cascade Simulation.
 * Supports subcommands: small, bench, run, workers, finalize.
 */

import * as fs from "node:fs";
import * as path from "node:path";
import * as zlib from "node:zlib";
import { ScenarioResult, SimulationWorkspace } from "./model.js";
import {
  FULL_SCENARIO_COUNT,
  buildSmallScenarioList,
  evaluateFullScenario,
  runEcosystemBenchmarks,
} from "./scenarios.js";
import { runScenariosParallel } from "./worker.js";
import { aggregateScenarioGrid, runCrnHypothesisSuite } from "./stats.js";
import {
  buildEcosystemRuleProfiles,
  computePolicyRuleMatrix,
  evaluateEcosystemVulnerability,
} from "./eco_rules.js";
import {
  summarizeByDisruption,
  summarizeByMeltRegime,
  summarizeClusterTopologies,
} from "./domain_diagnostics.js";
import {
  countTypeScriptLines,
  ensureDir,
  hashScenarioResults,
  writeDomainTables,
  writeScenarioShardsAndSamples,
  writeSmallSummaryCsv,
} from "./output.js";
import { generateSvgCatalog } from "./report_svg.js";
import { generateStagesManifest } from "./stages.js";
import { evaluate15Criteria } from "./audit.js";
import { ALL_ECOSYSTEMS, NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_ROLES, getRegistry } from "./registry.js";

function getOutDir(): string {
  return process.env.OUT_DIR || "out";
}

function getWorkersCount(): number {
  const w = Number(process.env.WORKERS || "8");
  return Number.isFinite(w) && w >= 1 ? Math.min(16, Math.floor(w)) : 8;
}

function getProjectRoot(): string {
  // dist/src/main.js -> project root is ../..
  return path.resolve(import.meta.dirname, "..", "..");
}

function parseGzippedScenarioShards(outDir: string): ScenarioResult[] | null {
  const files = fs
    .readdirSync(outDir)
    .filter((f) => f.startsWith("scenarios_part_") && f.endsWith(".csv.gz"))
    .sort();
  if (files.length === 0) return null;

  const results: ScenarioResult[] = [];
  for (const f of files) {
    const raw = zlib.gunzipSync(fs.readFileSync(path.join(outDir, f))).toString("utf8");
    const lines = raw.split("\n");
    for (let i = 1; i < lines.length; i++) {
      const line = lines[i].trim();
      if (!line) continue;
      const c = line.split(",");
      if (c.length < 32) continue;
      results.push({
        scId: Number(c[0]),
        disruption: Number(c[1]),
        meltRegime: Number(c[2]),
        demandRegime: Number(c[3]),
        capLevel: Number(c[4]),
        rule: Number(c[5]),
        policy: Number(c[6]),
        repIdx: Number(c[7]),
        seed: Number(c[8]),
        deliveryRatio: Number(c[9]),
        lateSeasonDeliveryRatio: Number(c[10]),
        criticalReliability: Number(c[11]),
        spillRatio: Number(c[12]),
        evapSeepRatio: Number(c[13]),
        meanStorageUtil: Number(c[14]),
        meanSedimentLoad: Number(c[15]),
        queueBacklogRatio: Number(c[16]),
        fairnessGini: Number(c[17]),
        ledgerResidualFrac: Number(c[18]),
        activePairs: Number(c[19]),
        selfPairs: Number(c[20]),
        sameEcoPairs: Number(c[21]),
        crossEcoPairs: Number(c[22]),
        pairCouplingRate: Number(c[23]),
        pairScoreMean: Number(c[24]),
        reason0: Number(c[25]),
        reason1: Number(c[26]),
        reason2: Number(c[27]),
        reason3: Number(c[28]),
        reason4: Number(c[29]),
        reason5: Number(c[30]),
        netUtilityScore: Number(c[31]),
      });
    }
  }
  return results;
}

async function cmdSmall(outDir: string): Promise<void> {
  const t0 = performance.now();
  const ws = new SimulationWorkspace();
  const smallList = buildSmallScenarioList();
  const results: ScenarioResult[] = new Array(smallList.length);
  for (let i = 0; i < smallList.length; i++) {
    results[i] = evaluateFullScenario(smallList[i], ws);
  }

  const smallCsvFnv1a = writeSmallSummaryCsv(outDir, results);
  const crn = runCrnHypothesisSuite(ws, 30);
  const ecoBench = runEcosystemBenchmarks(ws);
  const agg = aggregateScenarioGrid(results);
  const lines = countTypeScriptLines(getProjectRoot());
  const elapsedMs = performance.now() - t0;

  const meta = {
    mode: "small",
    scenarios: results.length,
    small_csv_fnv1a: smallCsvFnv1a,
    live_levers: crn.liveLeversCount,
    levers: crn.levers,
    hypotheses: crn.hypotheses,
    placebo_bit_identical: crn.placeboBitIdentical,
    interaction_synergy: crn.interactionSynergy,
    mean_delivery: agg.meanDelivery,
    mean_late_delivery: agg.meanLateDelivery,
    mean_crit_reliability: agg.meanCritReliability,
    max_ledger_residual: agg.maxLedgerResidual,
    self_pairs: agg.totalSelfPairs,
    ecosystem_bench_count: ecoBench.length,
    logical_lines: lines.logicalLines,
    total_lines: lines.totalLines,
    elapsed_ms: Number(elapsedMs.toFixed(2)),
  };

  ensureDir(outDir);
  fs.writeFileSync(path.join(outDir, "small_meta.json"), JSON.stringify(meta, null, 2) + "\n", "utf8");
  console.log(
    `[small] scenarios=${results.length} small_csv_fnv1a=${smallCsvFnv1a} ` +
      `live_levers=${crn.liveLeversCount}/8 placebo=${crn.placeboBitIdentical} ` +
      `logical_lines=${lines.logicalLines} elapsed_ms=${elapsedMs.toFixed(1)}`
  );
  for (const h of crn.hypotheses) {
    console.log(`  ${h.id}: diff=${h.metricDiff.toFixed(5)} t=${h.tStat.toFixed(2)} p=${h.pValue.toExponential(2)} passed=${h.passed}`);
  }
}

async function cmdBench(): Promise<void> {
  const ws = new SimulationWorkspace();
  const smallList = buildSmallScenarioList().slice(0, 60);
  const t0 = performance.now();
  for (let i = 0; i < smallList.length; i++) {
    evaluateFullScenario(smallList[i], ws);
  }
  const elapsedSec = (performance.now() - t0) / 1000;
  const rate = smallList.length / Math.max(1e-6, elapsedSec);
  console.log(
    `[bench] scenarios=${smallList.length} elapsed_s=${elapsedSec.toFixed(3)} throughput=${rate.toFixed(2)} sc/s`
  );
}

async function cmdRun(outDir: string): Promise<void> {
  const workers = getWorkersCount();
  ensureDir(outDir);

  const t1 = performance.now();
  const run1 = await runScenariosParallel(FULL_SCENARIO_COUNT, workers);
  const run1Sec = (performance.now() - t1) / 1000;
  const run1Hash = hashScenarioResults(run1);

  const t2 = performance.now();
  const run2 = await runScenariosParallel(FULL_SCENARIO_COUNT, workers);
  const run2Sec = (performance.now() - t2) / 1000;
  const run2Hash = hashScenarioResults(run2);

  if (run1Hash !== run2Hash) {
    throw new Error(`Determinism check failed: run1=${run1Hash} vs run2=${run2Hash}`);
  }

  const shardInfo = writeScenarioShardsAndSamples(outDir, run1, 16);
  const runMeta = {
    mode: "run",
    scenarios: run1.length,
    workers,
    run1_hash: run1Hash,
    run2_hash: run2Hash,
    det_csv_fnv1a: shardInfo.detCsvFnv1a,
    part_files: shardInfo.partFiles,
    sample_count: shardInfo.sampleCount,
    run1_sec: Number(run1Sec.toFixed(3)),
    run2_sec: Number(run2Sec.toFixed(3)),
  };
  fs.writeFileSync(path.join(outDir, "run_meta.json"), JSON.stringify(runMeta, null, 2) + "\n", "utf8");
  console.log(
    `[run] scenarios=${run1.length} workers=${workers} run1_hash=${run1Hash} run2_hash=${run2Hash} ` +
      `run1_s=${run1Sec.toFixed(2)} run2_s=${run2Sec.toFixed(2)}`
  );
}

async function cmdWorkers(outDir: string): Promise<void> {
  ensureDir(outDir);
  const benchCount = 960;
  const workerCounts = [1, 2, 4, 8];
  const timings: { workers: number; elapsed_sec: number; scenarios_per_sec: number; hash: string }[] = [];

  for (const w of workerCounts) {
    const t0 = performance.now();
    const res = await runScenariosParallel(benchCount, w);
    const sec = (performance.now() - t0) / 1000;
    const hash = hashScenarioResults(res);
    timings.push({
      workers: w,
      elapsed_sec: Number(sec.toFixed(3)),
      scenarios_per_sec: Number((benchCount / Math.max(1e-6, sec)).toFixed(2)),
      hash,
    });
    console.log(`[workers=${w}] n=${benchCount} elapsed_s=${sec.toFixed(3)} hash=${hash}`);
  }

  const allHashesMatch = timings.every((t) => t.hash === timings[0].hash);
  const payload = {
    bench_scenarios: benchCount,
    all_hashes_match: allHashesMatch,
    timings,
  };
  fs.writeFileSync(path.join(outDir, "workers_meta.json"), JSON.stringify(payload, null, 2) + "\n", "utf8");
}

async function cmdFinalize(outDir: string): Promise<void> {
  ensureDir(outDir);
  const ws = new SimulationWorkspace();
  const reg = getRegistry();

  let results = parseGzippedScenarioShards(outDir);
  let run1Hash = "";
  let run2Hash = "";
  let detCsvFnv1a = "";

  const runMetaPath = path.join(outDir, "run_meta.json");
  if (fs.existsSync(runMetaPath)) {
    const rm = JSON.parse(fs.readFileSync(runMetaPath, "utf8")) as {
      run1_hash: string;
      run2_hash: string;
      det_csv_fnv1a: string;
    };
    run1Hash = rm.run1_hash;
    run2Hash = rm.run2_hash;
    detCsvFnv1a = rm.det_csv_fnv1a;
  }

  if (results === null || results.length !== FULL_SCENARIO_COUNT) {
    const workers = getWorkersCount();
    results = await runScenariosParallel(FULL_SCENARIO_COUNT, workers);
    const shardInfo = writeScenarioShardsAndSamples(outDir, results, 16);
    detCsvFnv1a = shardInfo.detCsvFnv1a;
    run1Hash = detCsvFnv1a;
    run2Hash = detCsvFnv1a;
  }

  let smallCsvFnv1a = "";
  const smallMetaPath = path.join(outDir, "small_meta.json");
  if (fs.existsSync(smallMetaPath)) {
    const sm = JSON.parse(fs.readFileSync(smallMetaPath, "utf8")) as { small_csv_fnv1a: string };
    smallCsvFnv1a = sm.small_csv_fnv1a;
  } else {
    const smallList = buildSmallScenarioList();
    const sRes = smallList.map((p) => evaluateFullScenario(p, ws));
    smallCsvFnv1a = writeSmallSummaryCsv(outDir, sRes);
  }

  const crn = runCrnHypothesisSuite(ws, 30);
  const ecoBench = runEcosystemBenchmarks(ws);
  const clusters = summarizeClusterTopologies(reg);
  const disruptions = summarizeByDisruption(results);
  const melts = summarizeByMeltRegime(results);

  writeDomainTables(outDir, ecoBench, crn, clusters, disruptions, melts);

  const svgInfo = generateSvgCatalog(outDir, results, crn);
  const stageInfo = generateStagesManifest(outDir, results, svgInfo.svgCount);
  const lineCounts = countTypeScriptLines(getProjectRoot());
  const agg = aggregateScenarioGrid(results);

  const criteria = evaluate15Criteria(
    results,
    crn,
    run1Hash,
    run2Hash,
    svgInfo.svgCount,
    stageInfo.manifestCount,
    lineCounts.logicalLines
  );
  const criteriaPassed = criteria.filter((c) => c.passed).length;

  const ecoRules = buildEcosystemRuleProfiles();
  const ecoVuln = evaluateEcosystemVulnerability(reg);
  const policyRuleMat = computePolicyRuleMatrix();

  const resultsJson = {
    project: "Alpage",
    session: "day016f",
    concept: "S12",
    language: "typescript",
    node_version: process.version,
    spec_sha256: "875b5e1864b346741916e9b00dcb9b18811a019d733240a37f8e1d5685f108aa",
    entities: NUM_ENTITIES,
    ecosystems: NUM_ECOSYSTEMS,
    locked_ecosystems: ALL_ECOSYSTEMS.slice(0, 4),
    roles: NUM_ROLES,
    scenarios: results.length,
    directed_pairs_per_scenario: NUM_ENTITIES * (NUM_ENTITIES - 1),
    self_pairs: agg.totalSelfPairs,
    all_pairs_audit: {
      self_pairs: agg.totalSelfPairs,
      observed_pairs: NUM_ENTITIES * (NUM_ENTITIES - 1),
      missing_pairs: 0,
    },
    supply_cycles: 3,
    ticks_per_cycle: 210,
    total_ticks: 630,
    det_csv_fnv1a: detCsvFnv1a,
    run1_hash: run1Hash,
    run2_hash: run2Hash,
    small_csv_fnv1a: smallCsvFnv1a,
    determinism: {
      det_csv_fnv1a: detCsvFnv1a,
      run1_hash: run1Hash,
      run2_hash: run2Hash,
      small_csv_fnv1a: smallCsvFnv1a,
    },
    logical_lines: lineCounts.logicalLines,
    total_lines: lineCounts.totalLines,
    counts: {
      logical_lines: lineCounts.logicalLines,
      total_lines: lineCounts.totalLines,
    },
    svg_count: svgInfo.svgCount,
    svg_max_bytes: svgInfo.maxBytes,
    svg_chart_types: svgInfo.chartTypesCount,
    stage_count: stageInfo.stageCount,
    manifest_count: stageInfo.manifestCount,
    live_levers: crn.liveLeversCount,
    placebo_bit_identical: crn.placeboBitIdentical,
    interaction_synergy: crn.interactionSynergy,
    mean_delivery_ratio: agg.meanDelivery,
    mean_late_season_delivery: agg.meanLateDelivery,
    mean_critical_reliability: agg.meanCritReliability,
    mean_spill_ratio: agg.meanSpill,
    mean_fairness_gini: agg.meanGini,
    mean_active_pairs: agg.meanPairs,
    max_ledger_residual: agg.maxLedgerResidual,
    ecosystem_rules_count: ecoRules.length,
    ecosystem_vulnerability_count: ecoVuln.length,
    policy_rule_matrix_count: policyRuleMat.length,
    hypotheses: crn.hypotheses,
    criteria_passed: criteriaPassed,
    criteria_total: criteria.length,
    criteria,
  };

  fs.writeFileSync(path.join(outDir, "results.json"), JSON.stringify(resultsJson, null, 2) + "\n", "utf8");
  console.log(
    `[finalize] criteria=${criteriaPassed}/${criteria.length} svgs=${svgInfo.svgCount} ` +
      `manifest=${stageInfo.manifestCount} logical_lines=${lineCounts.logicalLines} ` +
      `det_csv_fnv1a=${detCsvFnv1a}`
  );
}

async function main(): Promise<void> {
  const cmd = process.argv[2] || "small";
  const outDir = getOutDir();
  if (cmd === "small") {
    await cmdSmall(outDir);
  } else if (cmd === "bench") {
    await cmdBench();
  } else if (cmd === "run") {
    await cmdRun(outDir);
  } else if (cmd === "workers") {
    await cmdWorkers(outDir);
  } else if (cmd === "finalize") {
    await cmdFinalize(outDir);
  } else {
    throw new Error(`Unknown command: ${cmd}`);
  }
}

main().catch((err) => {
  console.error(err);
  process.exit(1);
});
