/**
 * Multi-threaded worker pool using node:worker_threads with static chunking
 * and deterministic ordered merge by scId (Alpage S12).
 */

import { Worker, isMainThread, parentPort, workerData } from "node:worker_threads";
import { fileURLToPath } from "node:url";
import { ScenarioResult, SimulationWorkspace } from "./model.js";
import { decodeScenarioId, evaluateFullScenario } from "./scenarios.js";

export interface WorkerChunkTask {
  workerId: number;
  startScId: number;
  endScId: number;
  baseSeed: number;
}

if (!isMainThread && parentPort !== null) {
  const task = workerData as WorkerChunkTask;
  const ws = new SimulationWorkspace();
  const count = task.endScId - task.startScId;
  const results: ScenarioResult[] = new Array(count);
  for (let i = 0; i < count; i++) {
    const params = decodeScenarioId(task.startScId + i);
    results[i] = evaluateFullScenario(params, ws, task.baseSeed);
  }
  parentPort.postMessage(results);
}

export async function runScenariosParallel(
  totalScenarios: number,
  numWorkers: number,
  baseSeed: number = 0x512a19a6
): Promise<ScenarioResult[]> {
  if (numWorkers <= 1) {
    const ws = new SimulationWorkspace();
    const out: ScenarioResult[] = new Array(totalScenarios);
    for (let i = 0; i < totalScenarios; i++) {
      out[i] = evaluateFullScenario(decodeScenarioId(i), ws, baseSeed);
    }
    return out;
  }

  const workerFile = fileURLToPath(import.meta.url);
  const chunkSize = Math.ceil(totalScenarios / numWorkers);
  const promises: Promise<ScenarioResult[]>[] = [];

  for (let w = 0; w < numWorkers; w++) {
    const startScId = w * chunkSize;
    const endScId = Math.min(totalScenarios, startScId + chunkSize);
    if (startScId >= endScId) break;

    const p = new Promise<ScenarioResult[]>((resolve, reject) => {
      const worker = new Worker(workerFile, {
        workerData: {
          workerId: w,
          startScId,
          endScId,
          baseSeed,
        } satisfies WorkerChunkTask,
      });
      worker.on("message", (msg: ScenarioResult[]) => resolve(msg));
      worker.on("error", (err) => reject(err));
      worker.on("exit", (code) => {
        if (code !== 0) {
          reject(new Error(`Worker ${w} exited with code ${code}`));
        }
      });
    });
    promises.push(p);
  }

  const chunks = await Promise.all(promises);
  const merged: ScenarioResult[] = new Array(totalScenarios);
  let cursor = 0;
  for (const chunk of chunks) {
    for (let i = 0; i < chunk.length; i++) {
      merged[cursor++] = chunk[i];
    }
  }
  return merged;
}
