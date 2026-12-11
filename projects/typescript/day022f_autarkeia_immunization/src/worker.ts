import { Worker, isMainThread, parentPort, workerData } from "node:worker_threads";
import { CellResult, CellSpec, evaluateSingleCell } from "./grid.js";
import { McDraws } from "./montecarlo.js";
import { DeterministicShocks } from "./shocks.js";

interface WorkerPayload {
  specs: CellSpec[];
  shocks: DeterministicShocks;
  mc: McDraws;
  keepCellIds: number[];
}

if (!isMainThread && parentPort) {
  const { specs, shocks, mc, keepCellIds } = workerData as WorkerPayload;
  const keepSet = new Set(keepCellIds);
  const out: CellResult[] = [];
  for (const sp of specs) {
    out.push(evaluateSingleCell(sp, shocks, mc, keepSet.has(sp.cellId)));
  }
  parentPort.postMessage(out);
}

export async function runGridWorkers(
  specs: CellSpec[],
  shocks: DeterministicShocks,
  mc: McDraws,
  workers: number,
  keepCellIds: number[],
): Promise<CellResult[]> {
  const w = Math.max(1, Math.min(workers, specs.length));
  if (w === 1) {
    const keepSet = new Set(keepCellIds);
    return specs.map((sp) => evaluateSingleCell(sp, shocks, mc, keepSet.has(sp.cellId)));
  }

  const workerFile = new URL("./worker.js", import.meta.url);
  const promises: Promise<CellResult[]>[] = [];
  for (let i = 0; i < w; i++) {
    const start = Math.floor((specs.length * i) / w);
    const end = Math.floor((specs.length * (i + 1)) / w);
    const chunk = specs.slice(start, end);
    promises.push(
      new Promise<CellResult[]>((resolve, reject) => {
        const wk = new Worker(workerFile, {
          workerData: { specs: chunk, shocks, mc, keepCellIds },
        });
        wk.on("message", (msg: CellResult[]) => resolve(msg));
        wk.on("error", reject);
        wk.on("exit", (code) => {
          if (code !== 0) reject(new Error(`Worker exited with ${code}`));
        });
      }),
    );
  }

  const parts = await Promise.all(promises);
  const merged = parts.flat();
  merged.sort((a, b) => a.spec.cellId - b.spec.cellId);
  return merged;
}
