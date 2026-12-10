import { Worker } from "node:worker_threads";
import { computeAllAnalytical } from "./analytic_compo.js";
import { simulateGirsanovQfRep } from "./girsanov.js";
import { compoCallGreeks, quantoCallGreeks } from "./greeks.js";
import { simulateQuantoHedgingRep } from "./hedging.js";
import { mean, se, stdDev } from "./math_util.js";
import { simulateMcQdRep } from "./mc2d.js";
import { deriveSeed, fnv1a64Hex, Xoshiro256PP } from "./rng.js";
import { CellResult, QuantoParams, RegimeLabel, TaskSpec } from "./types.js";

const BASE_S0 = 100.0;
const BASE_X0 = 1.25;
const BASE_XFIX = 1.25;
const BASE_RD = 0.05;
const BASE_RF = 0.02;
const BASE_Q = 0.01;
const BASE_SIGMA_S = 0.22;

export function makeParams(task: TaskSpec): QuantoParams {
  return {
    S0: BASE_S0,
    X0: BASE_X0,
    Xfix: BASE_XFIX,
    Kf: task.Kf,
    rd: BASE_RD,
    rf: BASE_RF,
    q: BASE_Q,
    sigmaS: BASE_SIGMA_S,
    sigmaX: task.sigmaX,
    rho: task.rhoReal,
    T: task.T,
  };
}

export function runSingleCell(task: TaskSpec): CellResult {
  const p = makeParams(task);
  const an = computeAllAnalytical(p);
  const gq = quantoCallGreeks(p);
  const gc = compoCallGreeks(p);

  const repMcQuanto: number[] = new Array(task.R);
  const repMcCompo: number[] = new Array(task.R);
  const repMcDigital: number[] = new Array(task.R);
  const repGirsanovLambda: number[] = new Array(task.R);
  const repGirsanovQuanto: number[] = new Array(task.R);
  const repHedgePnl: number[] = new Array(task.R);
  const repHedgeCvar5: number[] = new Array(task.R);
  const repHedgeStd: number[] = new Array(task.R);
  const repHedgeDriftGap: number[] = new Array(task.R);

  for (let rep = 0; rep < task.R; rep++) {
    const rngQd = new Xoshiro256PP(deriveSeed(task.seed, task.cellId, rep, 1));
    const rngQf = new Xoshiro256PP(deriveSeed(task.seed, task.cellId, rep, 2));
    const rngHg = new Xoshiro256PP(deriveSeed(task.seed, task.cellId, rep, 3));

    const mcQd = simulateMcQdRep(p, task.mcPairs, rngQd, an.fwdQuanto, an.fwdCompo);
    const mcQf = simulateGirsanovQfRep(p, task.mcPairs, rngQf);
    const hg = simulateQuantoHedgingRep(p, task.rhoImp, task.hedgePaths, task.hedgeSteps, rngHg);

    repMcQuanto[rep] = mcQd.quantoCall;
    repMcCompo[rep] = mcQd.compoCall;
    repMcDigital[rep] = mcQd.digitalQuantoCall;
    repGirsanovLambda[rep] = mcQf.lambdaMean;
    repGirsanovQuanto[rep] = mcQf.quantoCall;
    repHedgePnl[rep] = hg.meanPnl;
    repHedgeCvar5[rep] = hg.cvar5Pnl;
    repHedgeStd[rep] = hg.stdPnl;
    repHedgeDriftGap[rep] = hg.driftGapMean;
  }

  return {
    cellId: task.cellId,
    sigmaX: task.sigmaX,
    regime: task.regime,
    rhoReal: task.rhoReal,
    rhoImp: task.rhoImp,
    moneyness: task.moneyness,
    Kf: task.Kf,
    T: task.T,
    fwdQuanto: an.fwdQuanto,
    fwdCompo: an.fwdCompo,
    quantoCall: an.quantoCall,
    quantoPut: an.quantoPut,
    compoCall: an.compoCall,
    compoPut: an.compoPut,
    digitalQuantoCall: an.digitalQuantoCall,
    sigmaC: an.sigmaC,
    quantoDriftAdj: an.quantoDriftAdj,
    cegaQuanto: gq.cegaRho,
    cegaCompo: gc.cegaRho,
    mcQuantoMean: mean(repMcQuanto),
    mcQuantoSe: se(repMcQuanto),
    mcCompoMean: mean(repMcCompo),
    mcCompoSe: se(repMcCompo),
    mcDigitalMean: mean(repMcDigital),
    girsanovLambdaMean: mean(repGirsanovLambda),
    girsanovLambdaSe: se(repGirsanovLambda),
    girsanovQuantoMean: mean(repGirsanovQuanto),
    girsanovQuantoSe: se(repGirsanovQuanto),
    hedgeMeanPnl: mean(repHedgePnl),
    hedgeSePnl: se(repHedgePnl),
    hedgeStdPnl: mean(repHedgeStd),
    hedgeCvar5Pnl: mean(repHedgeCvar5),
    hedgeDriftGapMean: mean(repHedgeDriftGap),
    repMcQuanto,
    repMcCompo,
    repMcDigital,
    repGirsanovLambda,
    repGirsanovQuanto,
    repHedgePnl,
    repHedgeCvar5,
  };
}

export function buildTasks(smallMode: boolean, seed = 2026121013): TaskSpec[] {
  const sigmaXs = [0.0, 0.12, 0.25];
  const regimes: Array<{ label: RegimeLabel; rhoReal: number; rhoImp: number }> = [
    { label: "-0.8", rhoReal: -0.8, rhoImp: -0.8 },
    { label: "-0.4", rhoReal: -0.4, rhoImp: -0.4 },
    { label: "0.0", rhoReal: 0.0, rhoImp: 0.0 },
    { label: "0.4", rhoReal: 0.4, rhoImp: 0.4 },
    { label: "0.8", rhoReal: 0.8, rhoImp: 0.8 },
    { label: "FLIP", rhoReal: 0.6, rhoImp: -0.6 },
  ];
  const moneynesses = [0.85, 1.0, 1.15];
  const tenors = [0.5, 2.0];

  const R = smallMode ? 8 : 96;
  const mcPairs = smallMode ? 16 : 64;
  const hedgePaths = smallMode ? 8 : 32;
  const hedgeSteps = smallMode ? 13 : 52;

  const tasks: TaskSpec[] = [];
  let cid = 0;
  for (const sigmaX of sigmaXs) {
    for (const reg of regimes) {
      for (const m of moneynesses) {
        for (const T of tenors) {
          tasks.push({
            cellId: cid++,
            sigmaX,
            regime: reg.label,
            rhoReal: reg.rhoReal,
            rhoImp: reg.rhoImp,
            moneyness: m,
            Kf: BASE_S0 * m,
            T,
            R,
            mcPairs,
            hedgePaths,
            hedgeSteps,
            seed,
          });
        }
      }
    }
  }
  return tasks;
}

export async function runGrid(
  smallMode: boolean,
  workers: number,
  seed = 2026121013
): Promise<CellResult[]> {
  const tasks = buildTasks(smallMode, seed);
  const wCount = Math.max(1, Math.min(workers, tasks.length));

  if (wCount === 1) {
    return tasks.map((t) => runSingleCell(t));
  }

  const buckets: TaskSpec[][] = Array.from({ length: wCount }, () => []);
  for (let i = 0; i < tasks.length; i++) {
    buckets[i % wCount].push(tasks[i]);
  }

  const workerUrl = new URL("./worker.js", import.meta.url);
  const promises = buckets.map(
    (b) =>
      new Promise<CellResult[]>((resolve, reject) => {
        const w = new Worker(workerUrl, { workerData: { tasks: b } });
        w.on("message", (msg: CellResult[]) => resolve(msg));
        w.on("error", reject);
        w.on("exit", (code) => {
          if (code !== 0) reject(new Error(`Worker exited with code ${code}`));
        });
      })
  );

  const chunks = await Promise.all(promises);
  const all = chunks.flat();
  all.sort((a, b) => a.cellId - b.cellId);
  return all;
}

export function computeGridChecksum(cells: CellResult[]): string {
  const lines: string[] = [];
  for (const c of cells) {
    lines.push(
      [
        c.cellId,
        c.sigmaX.toFixed(2),
        c.regime,
        c.moneyness.toFixed(2),
        c.T.toFixed(1),
        c.fwdQuanto.toExponential(12),
        c.quantoCall.toExponential(12),
        c.compoCall.toExponential(12),
        c.mcQuantoMean.toExponential(12),
        c.girsanovQuantoMean.toExponential(12),
        c.hedgeMeanPnl.toExponential(12),
      ].join("|")
    );
  }
  return fnv1a64Hex(lines.join("\n") + "\n");
}
