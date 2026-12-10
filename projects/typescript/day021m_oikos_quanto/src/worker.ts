import { parentPort, workerData } from "node:worker_threads";
import { runSingleCell } from "./grid.js";
import { TaskSpec } from "./types.js";

if (parentPort && workerData) {
  const tasks = workerData.tasks as TaskSpec[];
  const out = tasks.map((t) => runSingleCell(t));
  parentPort.postMessage(out);
}
