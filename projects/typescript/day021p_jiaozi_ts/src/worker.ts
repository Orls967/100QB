// Worker thread entry point for node:worker_threads static scenario slice execution.
// Pre-allocates Registry, PairWorkspace (130 KiB bitmap), and ScenarioWorkspace ONCE per worker,
// writes results into a structured Float64Array, and transfers the backing ArrayBuffer zero-copy.

import { parentPort, workerData } from "node:worker_threads";
import { buildJiaoziRegistry } from "./registry.js";
import { PairWorkspace } from "./pairs.js";
import { ROW_STRIDE, ScenarioWorkspace, TraceRecord, runSingleScenario } from "./model.js";

export interface WorkerRequest {
  scenarioIds: number[];
  sentinelIds: number[];
  captureTraces: boolean;
}

export interface WorkerResponse {
  buffer: ArrayBuffer;
  count: number;
  traces: TraceRecord[];
}

if (parentPort !== null && workerData !== null) {
  const req = workerData as WorkerRequest;
  const reg = buildJiaoziRegistry();
  const pairWs = new PairWorkspace();
  const scWs = new ScenarioWorkspace();
  const sentinelSet = new Set<number>(req.sentinelIds);

  const count = req.scenarioIds.length;
  const out = new Float64Array(count * ROW_STRIDE);
  const traces: TraceRecord[] = [];

  for (let i = 0; i < count; i++) {
    const scId = req.scenarioIds[i];
    const wantTrace = req.captureTraces && sentinelSet.has(scId);
    runSingleScenario(reg, pairWs, scWs, scId, out, i * ROW_STRIDE, {
      captureTrace: wantTrace,
      traceOut: traces,
    });
  }

  const resp: WorkerResponse = {
    buffer: out.buffer,
    count,
    traces,
  };
  parentPort.postMessage(resp, [out.buffer]);
}
