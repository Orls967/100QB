import { Worker } from "node:worker_threads";
import { fileURLToPath } from "node:url";
import { runMCSet, truncationHorizon } from "./montecarlo.js";
import { solveODESurface } from "./ode.js";
import { NUM_BARRIERS, NUM_SURPLUS, ParamSet } from "./params.js";
import { FNV1a64, formatFixed } from "./rng.js";
import { solveRoots } from "./roots.js";
import { evalClosedDeriv2, evalClosedValue, ideResidualSimpson, maxBCResidual } from "./value.js";

export const LOCKED_SEED = 2026121138n;

export interface SetResult {
  idx: number;
  id: string;
  lambda: number;
  beta: number;
  theta: number;
  delta: number;
  c: number;
  bStar: number;
  vAtZero: number;
  vAtBStar: number;
  vAtZeroCorner: number;
  cornerFlag: boolean;
  rootPos: number;
  rootNeg: number;
  condQ: number;
  smoothfitResid: number;
  bcResid: number;
  odeResid: number;
  odeVsClosedErr: number;
  optGapOverBGrid: number;
  scaleInvErr: number;
  mcValue: number;
  mcSE: number;
  mcZ: number;
  a1CornerErr: number;
  vietaErr: number;
  linAboveErr: number;
  truncRem: number;
  h2SignChangeOK: boolean;
  h6MonoOK: boolean;
  h6BoundsOK: boolean;
  h9DomOK: boolean;
  ideResid: number;
}

export interface ScratchBuffers {
  closedSurf: Float64Array;
  odeSurf: Float64Array;
  vRawAtX: Float64Array;
  vRawAtB: Float64Array;
  vpRawAtB: Float64Array;
}

export function allocScratch(): ScratchBuffers {
  return {
    closedSurf: new Float64Array(NUM_BARRIERS * NUM_SURPLUS),
    odeSurf: new Float64Array(NUM_BARRIERS * NUM_SURPLUS),
    vRawAtX: new Float64Array(NUM_SURPLUS),
    vRawAtB: new Float64Array(NUM_BARRIERS),
    vpRawAtB: new Float64Array(NUM_BARRIERS),
  };
}

export function processParamSet(p: ParamSet, mcReps: number, seed: bigint, sc: ScratchBuffers): SetResult {
  const rt = solveRoots(p);
  const odeResid = solveODESurface(p, sc.odeSurf, sc.vRawAtX, sc.vRawAtB, sc.vpRawAtB);

  const s = p.s;
  let maxOdeClosedErr = 0.0;
  let maxBCResid = 0.0;
  let maxLinErr = 0.0;

  for (let j = 0; j < NUM_BARRIERS; j++) {
    const b = j * (s * 0.25);
    const bcr = maxBCResidual(p, rt, b);
    if (bcr > maxBCResid) {
      maxBCResid = bcr;
    }
    const vb = evalClosedValue(p, rt, b, b);
    for (let i = 0; i < NUM_SURPLUS; i++) {
      const x = i * (s * 0.5);
      const vc = evalClosedValue(p, rt, x, b);
      sc.closedSurf[j * NUM_SURPLUS + i] = vc;
      const vo = sc.odeSurf[j * NUM_SURPLUS + i];
      const rel = Math.abs(vo - vc) / Math.max(1.0, Math.abs(vc));
      if (rel > maxOdeClosedErr) {
        maxOdeClosedErr = rel;
      }
      if (x > b + 1e-12) {
        const le = Math.abs(vc - (x - b + vb)) / Math.max(1.0, Math.abs(vc));
        if (le > maxLinErr) {
          maxLinErr = le;
        }
      }
    }
  }

  const vAtZeroCorner = p.c / (p.lambda + p.delta);
  const a1CornerErr = Math.abs(evalClosedValue(p, rt, 0, 0) - vAtZeroCorner) / vAtZeroCorner;
  const vAtZero = evalClosedValue(p, rt, 0, rt.bStar);
  const vAtBStar = evalClosedValue(p, rt, rt.bStar, rt.bStar);

  // Smooth-fit residual at b*
  const smoothfitResid = rt.corner ? 0.0 : Math.abs(evalClosedDeriv2(p, rt, rt.bStar, rt.bStar));

  // H2 sign change check: V''(b; b) < 0 for b < b* and > 0 for b > b*
  let h2SignChangeOK = true;
  if (!rt.corner) {
    const d2Lo = evalClosedDeriv2(p, rt, Math.max(1e-6, rt.bStar * 0.5), Math.max(1e-6, rt.bStar * 0.5));
    const d2Hi = evalClosedDeriv2(p, rt, rt.bStar + 0.25 * s, rt.bStar + 0.25 * s);
    if (!(d2Lo < 0 && d2Hi > 0)) {
      h2SignChangeOK = false;
    }
  }

  // H1 & H9: optimality over grid and dominance over b=0
  let maxOptGap = 0.0;
  let h9DomOK = true;
  let h6MonoOK = true;
  let prevV = -Infinity;
  for (let i = 0; i < NUM_SURPLUS; i++) {
    const x = i * (s * 0.5);
    const vOpt = evalClosedValue(p, rt, x, rt.bStar);
    if (vOpt < prevV - 1e-12) {
      h6MonoOK = false;
    }
    prevV = vOpt;
    const vZero = sc.closedSurf[i]; // j = 0 -> b = 0
    if (vOpt < vZero - 1e-12) {
      h9DomOK = false;
    }
    for (let j = 0; j < NUM_BARRIERS; j++) {
      const gap = sc.closedSurf[j * NUM_SURPLUS + i] - vOpt;
      if (gap > maxOptGap) {
        maxOptGap = gap;
      }
    }
  }

  const upperBound = p.c / p.delta;
  const h6BoundsOK =
    vAtZero >= vAtZeroCorner - 1e-12 &&
    vAtZero <= upperBound + 1e-12 &&
    (rt.corner ? Math.abs(vAtZero - vAtZeroCorner) <= 1e-12 : vAtZero > vAtZeroCorner + 1e-12);

  // H10: Scale invariance kappa in {2, 0.5}
  let scaleInvErr = 0.0;
  for (const kappa of [2.0, 0.5]) {
    const ps: ParamSet = {
      ...p,
      beta: p.beta / kappa,
      c: kappa * p.c,
      s: kappa * p.s,
    };
    const rts = solveRoots(ps);
    const errB = Math.abs(rts.bStar - kappa * rt.bStar) / Math.max(1.0, kappa * rt.bStar);
    const vs0 = evalClosedValue(ps, rts, 0, rts.bStar);
    const errV = Math.abs(vs0 - kappa * vAtZero) / Math.max(1.0, kappa * vAtZero);
    if (errB > scaleInvErr) scaleInvErr = errB;
    if (errV > scaleInvErr) scaleInvErr = errV;
  }

  // A4: IDE residual at x = 0.5 * b* (or 0.5 * s if corner, using b = s)
  const ideB = rt.corner ? s : rt.bStar;
  const ideResid = ideResidualSimpson(p, rt, 0.5 * ideB, ideB);

  // MC on (b = b*, x = b*/2) or (b = 0, x = s/2)
  const mcX0 = rt.corner ? 0.5 * s : 0.5 * rt.bStar;
  const mc = runMCSet(p, mcX0, rt.bStar, mcReps, seed, p.idx);
  const closedAtMcX0 = evalClosedValue(p, rt, mcX0, rt.bStar);
  const mcZ = mc.se > 0 ? (mc.mean - closedAtMcX0) / mc.se : 0.0;
  const horizonT = truncationHorizon(p);
  const truncRem = (p.c * Math.exp(-p.delta * horizonT)) / p.delta;

  return {
    idx: p.idx,
    id: p.id,
    lambda: p.lambda,
    beta: p.beta,
    theta: p.theta,
    delta: p.delta,
    c: p.c,
    bStar: rt.bStar,
    vAtZero,
    vAtBStar,
    vAtZeroCorner,
    cornerFlag: rt.corner,
    rootPos: rt.r1,
    rootNeg: rt.r2,
    condQ: rt.q,
    smoothfitResid,
    bcResid: maxBCResid,
    odeResid,
    odeVsClosedErr: maxOdeClosedErr,
    optGapOverBGrid: maxOptGap,
    scaleInvErr,
    mcValue: mc.mean,
    mcSE: mc.se,
    mcZ,
    a1CornerErr,
    vietaErr: Math.max(rt.vietaProdErr, rt.vietaSumErr),
    linAboveErr: maxLinErr,
    truncRem,
    h2SignChangeOK,
    h6MonoOK,
    h6BoundsOK,
    h9DomOK,
    ideResid,
  };
}

export async function runGridParallel(sets: ParamSet[], mcReps: number, workers: number, seed: bigint): Promise<SetResult[]> {
  if (workers <= 1 || sets.length <= 1) {
    const sc = allocScratch();
    return sets.map((p) => processParamSet(p, mcReps, seed, sc));
  }
  const wCount = Math.min(workers, sets.length);
  const workerPath = fileURLToPath(new URL("./worker.js", import.meta.url));
  const results = new Array<SetResult>(sets.length);

  const chunks: ParamSet[][] = Array.from({ length: wCount }, () => []);
  for (let i = 0; i < sets.length; i++) {
    chunks[i % wCount].push(sets[i]);
  }

  await Promise.all(
    chunks.map(
      (chunk) =>
        new Promise<void>((resolve, reject) => {
          const w = new Worker(workerPath, {
            workerData: { chunk, mcReps, seed: seed.toString() },
          });
          w.on("message", (res: SetResult[]) => {
            for (const r of res) {
              results[r.idx] = r;
            }
            resolve();
          });
          w.on("error", reject);
          w.on("exit", (code) => {
            if (code !== 0) reject(new Error(`Worker exited with code ${code}`));
          });
        })
    )
  );
  // Normalize index-based array (for mini grid where p.idx is non-contiguous)
  return sets.map((p) => results[p.idx]);
}

export function computeGridChecksum(results: SetResult[]): string {
  const h = new FNV1a64();
  for (const r of results) {
    const line =
      `${r.id},${formatFixed(r.bStar)},${formatFixed(r.vAtZero)},${formatFixed(r.vAtBStar)},` +
      `${r.cornerFlag},${formatFixed(r.rootPos)},${formatFixed(r.rootNeg)},${formatFixed(r.condQ)},` +
      `${formatFixed(r.smoothfitResid)},${formatFixed(r.bcResid)},${formatFixed(r.odeResid)},` +
      `${formatFixed(r.odeVsClosedErr)},${formatFixed(r.optGapOverBGrid)},${formatFixed(r.scaleInvErr)},` +
      `${formatFixed(r.mcValue)},${formatFixed(r.mcSE)},${formatFixed(r.mcZ)}\n`;
    h.updateString(line);
  }
  return h.hex();
}
