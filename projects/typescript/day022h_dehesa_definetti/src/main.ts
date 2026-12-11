import { performance } from "node:perf_hooks";
import { evaluateAll } from "./evaluate.js";
import { computeGridChecksum, LOCKED_SEED, runGridParallel } from "./grid.js";
import { writeGridCSVGZ, writeResultsJSON, writeValueSurfaceCSVGZ } from "./output.js";
import { buildAllParamSets, buildMiniParamSets } from "./params.js";

function parseArgs(argv: string[]) {
  let mode = "full";
  let workers = 2;
  let outDir = "out";
  let checkParity = false;
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === "--mode" && i + 1 < argv.length) mode = argv[++i];
    else if (a === "--workers" && i + 1 < argv.length) workers = Number(argv[++i]);
    else if (a === "--out" && i + 1 < argv.length) outDir = argv[++i];
    else if (a === "--check-parity") checkParity = true;
  }
  return { mode, workers, outDir, checkParity };
}

async function main() {
  const args = parseArgs(process.argv.slice(2));

  if (args.checkParity) {
    const mini = buildMiniParamSets();
    let base = "";
    for (const w of [1, 2, 4, 8]) {
      const res = await runGridParallel(mini, 40, w, LOCKED_SEED);
      const cs = computeGridChecksum(res);
      console.log(`parity workers=${w} checksum=${cs}`);
      if (base === "") base = cs;
      else if (cs !== base) {
        console.error(`PARITY MISMATCH at workers=${w}: ${cs} !== ${base}`);
        process.exit(1);
      }
    }
    console.log(`PARITY OK checksum=${base}`);
    return;
  }

  if (args.mode === "small") {
    const t0 = performance.now();
    const mini = buildMiniParamSets();
    const res = await runGridParallel(mini, 40, Math.min(4, Math.max(1, args.workers)), LOCKED_SEED);
    const cs = computeGridChecksum(res);
    const elapsed = (performance.now() - t0) / 1000;
    console.log(`small mode: sets=${res.length} checksum=${cs} elapsed=${elapsed.toFixed(3)}s`);
    return;
  }

  const w = Math.min(4, Math.max(1, args.workers));
  const t0 = performance.now();
  const sets = buildAllParamSets();
  const results = await runGridParallel(sets, 400, w, LOCKED_SEED);
  const checksum = computeGridChecksum(results);
  const surfaceInfo = writeValueSurfaceCSVGZ(args.outDir, sets);
  const elapsed = (performance.now() - t0) / 1000;
  const peakRSSMB = process.memoryUsage().rss / (1024 * 1024);

  const report = await evaluateAll(results, surfaceInfo, checksum, elapsed, peakRSSMB, w);
  writeResultsJSON(args.outDir, report);
  writeGridCSVGZ(args.outDir, results);

  console.log(
    `Dehesa full run complete: sets=${results.length} checksum=${checksum} surface_bytes=${surfaceInfo.bytes} elapsed=${elapsed.toFixed(3)}s rss=${peakRSSMB.toFixed(2)}MB criteria=${JSON.stringify(report.criteria_summary)}`
  );
}

main().catch((err) => {
  console.error(err);
  process.exit(1);
});
