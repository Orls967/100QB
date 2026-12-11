import { parentPort, workerData } from "node:worker_threads";
import { allocScratch, processParamSet } from "./grid.js";
import { ParamSet } from "./params.js";

interface WorkerInput {
  chunk: ParamSet[];
  mcReps: number;
  seed: string;
}

const data = workerData as WorkerInput;
const seed = BigInt(data.seed);
const sc = allocScratch();
const out = data.chunk.map((p) => processParamSet(p, data.mcReps, seed, sc));
parentPort?.postMessage(out);
