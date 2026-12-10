// Deterministic streaming output writers for S46 Jiaozi:
// - scenarios_all.csv (40 domain columns, _scenario first, exact C FNV-1a 64-bit hash over UTF-8 bytes)
// - 60 sample CSVs (samples/sc_00000.csv..sc_00059.csv matching scripts/merge_scenarios.py verify)
// - sentinel trace CSV (traces/trace_sentinel_021p.csv -> 23,040 records)
// - stages_summary.json (S001..S165)
// - manifest_summary.json (logical manifest entry count = 97200 + 6555 + 165 + 23040 + 60 = 127,020)
// - results.json (SIM-06 compliant, <= 200 KB)

import { createWriteStream, mkdirSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { Fnv1a64, fmtFixed, fmtInt } from "./rng.js";
import {
  CSV_COLUMNS,
  F_CAP_CLASS,
  F_CONV_FEE_UNIT,
  F_CROSS_ACCEPT,
  F_DISRUPTION,
  F_EXPIRED_TOKEN,
  F_FEE_RETAINED,
  F_FINAL_RESERVE,
  F_FINAL_SUPPLY,
  F_HOARD_RATIO,
  F_INIT_RESERVE,
  F_INIT_SUPPLY,
  F_ISSUED_TOKEN,
  F_ISSUE_RULE,
  F_MED_RECOVERY,
  F_MISS_PAIRS,
  F_OBS_PAIRS,
  F_PAY_ACCEPTED,
  F_PAY_ATTEMPT,
  F_PAY_PENDING,
  F_PAY_REFUSED,
  F_PAY_RESIDUAL,
  F_POLICY,
  F_RED_FAIL_RATIO,
  F_REDEEMED_TOKEN,
  F_REFUSED_RATIO,
  F_RESERVE_COV,
  F_RESERVE_INFLOW,
  F_RESERVE_OUTFLOW,
  F_RESERVE_RESIDUAL,
  F_RUN_PEAK,
  F_SCENARIO_ID,
  F_SELF_PAIRS,
  F_SETTLE_LAG,
  F_SMALL_DISC,
  F_SPEND_REGIME,
  F_TOKEN_RESIDUAL,
  F_TRUST_INDEX,
  F_TRUST_REGIME,
  F_VELOCITY,
  ROW_STRIDE,
  TraceRecord,
} from "./model.js";
import {
  CAPACITY_CODES,
  DISRUPTION_CODES,
  ISSUE_RULE_CODES,
  POLICY_CODES,
  SPEND_REGIME_CODES,
  TRUST_REGIME_CODES,
} from "./scenarios.js";
import type { StageEntry } from "./stages.js";

export const SAMPLE_COUNT = 60;

// Format one scenario row (without the leading _scenario column) deterministically.
export function formatScenarioBody(rows: Float64Array, rowIdx: number): string {
  const b = rowIdx * ROW_STRIDE;
  const scId = Math.round(rows[b + F_SCENARIO_ID]);
  const dis = DISRUPTION_CODES[Math.round(rows[b + F_DISRUPTION])];
  const spd = SPEND_REGIME_CODES[Math.round(rows[b + F_SPEND_REGIME])];
  const tru = TRUST_REGIME_CODES[Math.round(rows[b + F_TRUST_REGIME])];
  const cap = CAPACITY_CODES[Math.round(rows[b + F_CAP_CLASS])];
  const rule = ISSUE_RULE_CODES[Math.round(rows[b + F_ISSUE_RULE])];
  const pol = POLICY_CODES[Math.round(rows[b + F_POLICY])];

  return [
    fmtInt(scId),
    dis,
    spd,
    tru,
    cap,
    rule,
    pol,
    fmtInt(rows[b + F_INIT_SUPPLY]),
    fmtInt(rows[b + F_ISSUED_TOKEN]),
    fmtInt(rows[b + F_REDEEMED_TOKEN]),
    fmtInt(rows[b + F_EXPIRED_TOKEN]),
    fmtInt(rows[b + F_FINAL_SUPPLY]),
    fmtInt(rows[b + F_TOKEN_RESIDUAL]),
    fmtInt(rows[b + F_INIT_RESERVE]),
    fmtInt(rows[b + F_RESERVE_INFLOW]),
    fmtInt(rows[b + F_RESERVE_OUTFLOW]),
    fmtInt(rows[b + F_FEE_RETAINED]),
    fmtInt(rows[b + F_FINAL_RESERVE]),
    fmtInt(rows[b + F_RESERVE_RESIDUAL]),
    fmtInt(rows[b + F_PAY_ATTEMPT]),
    fmtInt(rows[b + F_PAY_ACCEPTED]),
    fmtInt(rows[b + F_PAY_REFUSED]),
    fmtInt(rows[b + F_PAY_PENDING]),
    fmtInt(rows[b + F_PAY_RESIDUAL]),
    fmtFixed(rows[b + F_VELOCITY], 6),
    fmtFixed(rows[b + F_TRUST_INDEX], 6),
    fmtInt(rows[b + F_RUN_PEAK]),
    fmtFixed(rows[b + F_RED_FAIL_RATIO], 6),
    fmtFixed(rows[b + F_SMALL_DISC], 6),
    fmtFixed(rows[b + F_CROSS_ACCEPT], 6),
    fmtFixed(rows[b + F_SETTLE_LAG], 4),
    fmtFixed(rows[b + F_RESERVE_COV], 6),
    fmtFixed(rows[b + F_HOARD_RATIO], 6),
    fmtInt(rows[b + F_CONV_FEE_UNIT]),
    fmtFixed(rows[b + F_REFUSED_RATIO], 6),
    fmtFixed(rows[b + F_MED_RECOVERY], 4),
    fmtInt(rows[b + F_OBS_PAIRS]),
    fmtInt(rows[b + F_MISS_PAIRS]),
    fmtInt(rows[b + F_SELF_PAIRS]),
  ].join(",");
}

export async function writeScenariosCsvAndSamples(
  csvPath: string,
  samplesDir: string | null,
  rows: Float64Array,
  count: number,
): Promise<{ csvFnv1a: string; bytesWritten: number; samplesWritten: number }> {
  mkdirSync(dirname(csvPath), { recursive: true });
  if (samplesDir !== null) {
    mkdirSync(samplesDir, { recursive: true });
  }

  const fullHeader = CSV_COLUMNS.join(",") + "\n";
  const sampleHeader = CSV_COLUMNS.slice(1).join(",") + "\n";

  const hasher = new Fnv1a64();
  const stream = createWriteStream(csvPath, { encoding: "utf8" });

  let bytesWritten = 0;
  let samplesWritten = 0;

  const writeChunk = async (chunk: string): Promise<void> => {
    hasher.updateAscii(chunk);
    bytesWritten += chunk.length;
    if (!stream.write(chunk)) {
      await new Promise<void>((resolve) => stream.once("drain", resolve));
    }
  };

  await writeChunk(fullHeader);

  let batch = "";
  const BATCH_ROWS = 512;
  for (let i = 0; i < count; i++) {
    const scId = Math.round(rows[i * ROW_STRIDE + F_SCENARIO_ID]);
    const label = `sc_${String(scId).padStart(5, "0")}`;
    const body = formatScenarioBody(rows, i);
    batch += `${label},${body}\n`;

    if (samplesDir !== null && i < SAMPLE_COUNT) {
      const sampleContent = sampleHeader + body + "\n";
      writeFileSync(join(samplesDir, `sc_${String(i).padStart(5, "0")}.csv`), sampleContent, "utf8");
      samplesWritten++;
    }

    if ((i + 1) % BATCH_ROWS === 0 || i === count - 1) {
      await writeChunk(batch);
      batch = "";
    }
  }

  await new Promise<void>((resolve, reject) => {
    stream.once("error", reject);
    stream.end(() => resolve());
  });

  return {
    csvFnv1a: hasher.digestHex(),
    bytesWritten,
    samplesWritten,
  };
}

// Compute CSV FNV-1a hash in memory without writing to disk (fast worker parity check).
export function hashScenariosInMemory(rows: Float64Array, count: number): string {
  const hasher = new Fnv1a64();
  hasher.updateAscii(CSV_COLUMNS.join(",") + "\n");
  for (let i = 0; i < count; i++) {
    const scId = Math.round(rows[i * ROW_STRIDE + F_SCENARIO_ID]);
    const label = `sc_${String(scId).padStart(5, "0")}`;
    const body = formatScenarioBody(rows, i);
    hasher.updateAscii(`${label},${body}\n`);
  }
  return hasher.digestHex();
}

export function writeSentinelTracesCsv(traceCsvPath: string, traces: TraceRecord[]): number {
  mkdirSync(dirname(traceCsvPath), { recursive: true });
  const lines: string[] = new Array<string>(traces.length + 1);
  lines[0] = "scenario_id,tick,event,token_supply_unit,reserve_vault_unit,trust_bps,redemption_queue_unit,accepted_payment_unit,refused_payment_unit";
  for (let i = 0; i < traces.length; i++) {
    const t = traces[i];
    lines[i + 1] = `${t.scenarioId},${t.tick},${t.event},${t.tokenSupply},${t.reserveVault},${t.trustBps},${t.redemptionQueue},${t.acceptedPayments},${t.refusedPayments}`;
  }
  writeFileSync(traceCsvPath, lines.join("\n") + "\n", "utf8");
  return traces.length;
}

export function writeStagesSummary(stagesDir: string, stages: StageEntry[]): void {
  mkdirSync(stagesDir, { recursive: true });
  writeFileSync(join(stagesDir, "stages_summary.json"), JSON.stringify(stages, null, 2) + "\n", "utf8");
}

export function writeLogicalManifest(
  outDir: string,
  scenarioCount: number,
  svgCount: number,
  stageCount: number,
  traceCount: number,
  sampleCount: number,
): number {
  const total = scenarioCount + svgCount + stageCount + traceCount + sampleCount;
  const doc = {
    scenario_rows: scenarioCount,
    svg_files: svgCount,
    stages_completed: stageCount,
    trace_records: traceCount,
    sample_files: sampleCount,
    logical_manifest_entries: total,
  };
  writeFileSync(join(outDir, "manifest_summary.json"), JSON.stringify(doc, null, 2) + "\n", "utf8");
  return total;
}

export function writeJsonArtifact(path: string, payload: unknown): void {
  mkdirSync(dirname(path), { recursive: true });
  writeFileSync(path, JSON.stringify(payload, null, 2) + "\n", "utf8");
}
