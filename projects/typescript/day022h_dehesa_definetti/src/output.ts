import fs from "node:fs";
import path from "node:path";
import zlib from "node:zlib";
import { SetResult } from "./grid.js";
import { solveODESurface } from "./ode.js";
import { NUM_BARRIERS, NUM_SURPLUS, ParamSet } from "./params.js";
import { FNV1a64, formatFixed } from "./rng.js";
import { solveRoots } from "./roots.js";
import { evalClosedValue } from "./value.js";

function gzipDeterministic(buf: Buffer): Buffer {
  const gz = zlib.gzipSync(buf, { level: 6 });
  // Patch gzip header mtime (bytes 4..7) = 0 and OS (byte 9) = 255
  gz[4] = 0;
  gz[5] = 0;
  gz[6] = 0;
  gz[7] = 0;
  gz[9] = 255;
  return gz;
}

export function writeResultsJSON(outDir: string, report: unknown): void {
  fs.mkdirSync(outDir, { recursive: true });
  const json = JSON.stringify(report, null, 2) + "\n";
  fs.writeFileSync(path.join(outDir, "results.json"), json, "utf8");
}

export function writeGridCSVGZ(outDir: string, results: SetResult[]): void {
  const lines: string[] = [
    "set_id,lambda,beta,theta,delta,c,b_star,v_at_zero,v_at_bstar,corner_flag,root_pos,root_neg,cond_q,smoothfit_resid,bc_resid,ode_resid,ode_vs_closed_err,opt_gap_over_b_grid,scale_inv_err,mc_value,mc_se,mc_z\n",
  ];
  for (const r of results) {
    lines.push(
      `${r.id},${formatFixed(r.lambda, 4)},${formatFixed(r.beta, 4)},${formatFixed(r.theta, 4)},${formatFixed(r.delta, 4)},` +
        `${formatFixed(r.c)},${formatFixed(r.bStar)},${formatFixed(r.vAtZero)},${formatFixed(r.vAtBStar)},${r.cornerFlag},` +
        `${formatFixed(r.rootPos)},${formatFixed(r.rootNeg)},${formatFixed(r.condQ)},${formatFixed(r.smoothfitResid)},` +
        `${formatFixed(r.bcResid)},${formatFixed(r.odeResid)},${formatFixed(r.odeVsClosedErr)},` +
        `${formatFixed(r.optGapOverBGrid)},${formatFixed(r.scaleInvErr)},${formatFixed(r.mcValue)},${formatFixed(r.mcSE)},${formatFixed(r.mcZ)}\n`
    );
  }
  const gz = gzipDeterministic(Buffer.from(lines.join(""), "utf8"));
  fs.writeFileSync(path.join(outDir, "grid.csv.gz"), gz);
}

export function writeValueSurfaceCSVGZ(outDir: string, sets: ParamSet[]): { bytes: number; fnv1a: string; rows: number } {
  fs.mkdirSync(outDir, { recursive: true });
  const odeSurf = new Float64Array(NUM_BARRIERS * NUM_SURPLUS);
  const vRawAtX = new Float64Array(NUM_SURPLUS);
  const vRawAtB = new Float64Array(NUM_BARRIERS);
  const vpRawAtB = new Float64Array(NUM_BARRIERS);

  const chunks: Buffer[] = [Buffer.from("set_id,b_j,x_i,v_closed,v_ode\n", "utf8")];
  const h = new FNV1a64();
  h.updateString("set_id,b_j,x_i,v_closed,v_ode\n");

  let rows = 0;
  for (const p of sets) {
    const rt = solveRoots(p);
    solveODESurface(p, odeSurf, vRawAtX, vRawAtB, vpRawAtB);
    const s = p.s;
    let block = "";
    for (let j = 0; j < NUM_BARRIERS; j++) {
      const b = j * (s * 0.25);
      const bStr = formatFixed(b, 6);
      for (let i = 0; i < NUM_SURPLUS; i++) {
        const x = i * (s * 0.5);
        const vc = evalClosedValue(p, rt, x, b);
        const vo = odeSurf[j * NUM_SURPLUS + i];
        const line = `${p.id},${bStr},${formatFixed(x, 6)},${formatFixed(vc, 8)},${formatFixed(vo, 8)}\n`;
        block += line;
        rows++;
      }
    }
    h.updateString(block);
    chunks.push(Buffer.from(block, "utf8"));
  }
  const gz = gzipDeterministic(Buffer.concat(chunks));
  fs.writeFileSync(path.join(outDir, "value_surface.csv.gz"), gz);
  return { bytes: gz.length, fnv1a: h.hex(), rows };
}
