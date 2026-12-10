// Multi-worker parallel coordinator (node:worker_threads, 1/2/4/8 workers),
// static contiguous slicing with deterministic scenario-ID ordering,
// single-scenario timing benchmark (median & MAD), and POL_2 x POL_5 interaction runner.

import { Worker } from "node:worker_threads";
import { fileURLToPath } from "node:url";
import { dirname, join } from "node:path";
import { JiaoziRegistry } from "./registry.js";
import { PairWorkspace } from "./pairs.js";
import {
  F_ISSUED_TOKEN,
  F_MED_RECOVERY,
  F_RED_FAIL_RATIO,
  F_RESERVE_COV,
  ROW_STRIDE,
  ScenarioWorkspace,
  TraceRecord,
  runSingleScenario,
} from "./model.js";
import { selectSentinelScenarioSet } from "./scenarios.js";
import type { WorkerRequest, WorkerResponse } from "./worker.js";

export interface ParallelRunResult {
  rows: Float64Array;
  count: number;
  traces: TraceRecord[];
  workersUsed: number;
  elapsedSec: number;
}

export async function runParallelScenarios(
  reg: JiaoziRegistry,
  scenarioIds: number[],
  workers: number,
  captureTraces: boolean,
): Promise<ParallelRunResult> {
  const t0 = performance.now();
  const wCount = Math.max(1, Math.min(workers, scenarioIds.length));
  const sentinelSet = captureTraces ? selectSentinelScenarioSet() : new Set<number>();

  if (wCount === 1) {
    const pairWs = new PairWorkspace();
    const scWs = new ScenarioWorkspace();
    const rows = new Float64Array(scenarioIds.length * ROW_STRIDE);
    const traces: TraceRecord[] = [];
    for (let i = 0; i < scenarioIds.length; i++) {
      const scId = scenarioIds[i];
      runSingleScenario(reg, pairWs, scWs, scId, rows, i * ROW_STRIDE, {
        captureTrace: captureTraces && sentinelSet.has(scId),
        traceOut: traces,
      });
    }
    const elapsedSec = (performance.now() - t0) / 1000.0;
    return { rows, count: scenarioIds.length, traces, workersUsed: 1, elapsedSec };
  }

  const here = dirname(fileURLToPath(import.meta.url));
  const workerPath = join(here, "worker.js");
  const sentinelArr = Array.from(sentinelSet);

  const slices: number[][] = [];
  const baseSize = Math.floor(scenarioIds.length / wCount);
  const extra = scenarioIds.length % wCount;
  let cursor = 0;
  for (let w = 0; w < wCount; w++) {
    const len = baseSize + (w < extra ? 1 : 0);
    slices.push(scenarioIds.slice(cursor, cursor + len));
    cursor += len;
  }

  const promises = slices.map(
    (slice) =>
      new Promise<WorkerResponse>((resolve, reject) => {
        const req: WorkerRequest = {
          scenarioIds: slice,
          sentinelIds: sentinelArr,
          captureTraces,
        };
        const worker = new Worker(workerPath, { workerData: req });
        worker.once("message", (msg: WorkerResponse) => resolve(msg));
        worker.once("error", (err) => reject(err));
        worker.once("exit", (code) => {
          if (code !== 0) {
            reject(new Error(`Worker exited with non-zero code ${code}`));
          }
        });
      }),
  );

  const responses = await Promise.all(promises);

  // Merge strictly in deterministic slice order (= ascending scenario ID order)
  const totalRows = new Float64Array(scenarioIds.length * ROW_STRIDE);
  const allTraces: TraceRecord[] = [];
  let rowOffset = 0;
  for (let w = 0; w < responses.length; w++) {
    const resp = responses[w];
    const chunk = new Float64Array(resp.buffer);
    totalRows.set(chunk, rowOffset * ROW_STRIDE);
    rowOffset += resp.count;
    for (let t = 0; t < resp.traces.length; t++) {
      allTraces.push(resp.traces[t]);
    }
  }

  // Explicit deterministic sort on traces by (scenarioId, tick)
  allTraces.sort((a, b) => (a.scenarioId !== b.scenarioId ? a.scenarioId - b.scenarioId : a.tick - b.tick));

  const elapsedSec = (performance.now() - t0) / 1000.0;
  return {
    rows: totalRows,
    count: scenarioIds.length,
    traces: allTraces,
    workersUsed: wCount,
    elapsedSec,
  };
}

export interface Pol2Pol5Interaction {
  sentinelCells: number;
  metric: string;
  pol0Mean: number;
  pol2Effect: number;
  pol5Effect: number;
  comboEffect: number;
  interactionTerm: number;
  classification: string;
  recoveryComboMean: number;
  reserveCovComboMean: number;
  redFailComboMean: number;
}

// Evaluate genuine POL_2 x POL_5 interaction on the 40 sentinel CRN cells with identical seeds.
export function evaluatePol2Pol5Interaction(reg: JiaoziRegistry): Pol2Pol5Interaction {
  const sentinelIds = Array.from(selectSentinelScenarioSet()).sort((a, b) => a - b);
  // Filter to POL_0 scenarios (40 unique CRN cells)
  const crnBaseIds = sentinelIds.filter((id) => id % 9 === 0);
  const pairWs = new PairWorkspace();
  const scWs = new ScenarioWorkspace();
  const buf = new Float64Array(ROW_STRIDE);

  let sum0 = 0;
  let sum2 = 0;
  let sum5 = 0;
  let sum25 = 0;
  let sumRec25 = 0;
  let sumCov25 = 0;
  let sumFail25 = 0;

  for (let i = 0; i < crnBaseIds.length; i++) {
    const scId = crnBaseIds[i];

    runSingleScenario(reg, pairWs, scWs, scId, buf, 0, { overridePolicy: 0, skipPairs: true });
    sum0 += buf[F_ISSUED_TOKEN];

    runSingleScenario(reg, pairWs, scWs, scId, buf, 0, { overridePolicy: 2, skipPairs: true });
    sum2 += buf[F_ISSUED_TOKEN];

    runSingleScenario(reg, pairWs, scWs, scId, buf, 0, { overridePolicy: 5, skipPairs: true });
    sum5 += buf[F_ISSUED_TOKEN];

    runSingleScenario(reg, pairWs, scWs, scId, buf, 0, { overridePolicy: 0, pol2Pol5Combo: true, skipPairs: true });
    sum25 += buf[F_ISSUED_TOKEN];
    sumRec25 += buf[F_MED_RECOVERY];
    sumCov25 += buf[F_RESERVE_COV];
    sumFail25 += buf[F_RED_FAIL_RATIO];
  }

  const n = Math.max(1, crnBaseIds.length);
  const m0 = sum0 / n;
  const eff2 = sum2 / n - m0;
  const eff5 = sum5 / n - m0;
  const eff25 = sum25 / n - m0;
  // Positive interaction when both suppress issuance -> sub-additive substitution (|eff25| < |eff2 + eff5|)
  const inter = eff25 - (eff2 + eff5);
  const classification =
    Math.abs(eff25) < Math.abs(eff2 + eff5)
      ? "sub_additive_substitution"
      : Math.abs(eff25) > Math.abs(eff2 + eff5)
        ? "super_additive_complement"
        : "additive";

  return {
    sentinelCells: n,
    metric: "issued_token_unit",
    pol0Mean: m0,
    pol2Effect: eff2,
    pol5Effect: eff5,
    comboEffect: eff25,
    interactionTerm: inter,
    classification,
    recoveryComboMean: sumRec25 / n,
    reserveCovComboMean: sumCov25 / n,
    redFailComboMean: sumFail25 / n,
  };
}

export interface SingleBenchResult {
  runs: number;
  timesMs: number[];
  medianMs: number;
  madMs: number;
  extrapolated97200On8WorkersSec: number;
}

export function benchmarkSingleScenario(reg: JiaoziRegistry, runs = 5): SingleBenchResult {
  const pairWs = new PairWorkspace();
  const scWs = new ScenarioWorkspace();
  const buf = new Float64Array(ROW_STRIDE);

  // Warmup JIT
  runSingleScenario(reg, pairWs, scWs, 0, buf, 0);
  runSingleScenario(reg, pairWs, scWs, 1, buf, 0);

  const timesMs: number[] = [];
  for (let r = 0; r < runs; r++) {
    const t0 = performance.now();
    runSingleScenario(reg, pairWs, scWs, r * 9 + (r % 9), buf, 0);
    timesMs.push(performance.now() - t0);
  }

  const sorted = [...timesMs].sort((a, b) => a - b);
  const mid = sorted.length >>> 1;
  const medianMs = sorted.length % 2 === 1 ? sorted[mid] : 0.5 * (sorted[mid - 1] + sorted[mid]);
  const absDevs = sorted.map((v) => Math.abs(v - medianMs)).sort((a, b) => a - b);
  const madMs = absDevs.length % 2 === 1 ? absDevs[mid] : 0.5 * (absDevs[mid - 1] + absDevs[mid]);

  return {
    runs,
    timesMs,
    medianMs,
    madMs,
    extrapolated97200On8WorkersSec: (medianMs * 97200) / (8 * 1000.0),
  };
}
