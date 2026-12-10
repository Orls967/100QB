import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { evaluateAll, evaluateCriterion, SE_FLOOR } from "./eval.js";
import { computeGridChecksum, runGrid } from "./grid.js";
import { computeSpecSha256, countLogicLines, writeOutputs } from "./io_out.js";
import { VacuousFlag } from "./types.js";

function parseArgs(argv: string[]): {
  mode: "small" | "full";
  workers: number;
  outDir: string;
  checkParity: boolean;
} {
  let mode: "small" | "full" = "full";
  let workers = 4;
  let outDir = "out";
  let checkParity = false;

  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === "--mode" && i + 1 < argv.length) {
      const v = argv[++i];
      if (v === "small" || v === "full") mode = v;
    } else if (a === "--workers" && i + 1 < argv.length) {
      workers = Number(argv[++i]);
    } else if (a === "--out" && i + 1 < argv.length) {
      outDir = argv[++i];
    } else if (a === "--check-parity") {
      checkParity = true;
    }
  }
  return { mode, workers, outDir, checkParity };
}

async function main(): Promise<void> {
  const args = parseArgs(process.argv.slice(2));
  const here = dirname(fileURLToPath(import.meta.url));
  const projectDir = resolve(here, "../..");
  const seed = 2026121013;

  if (args.checkParity) {
    let ref: string | null = null;
    for (const w of [1, 2, 4, 8]) {
      const cells = await runGrid(true, w, seed);
      const ck = computeGridChecksum(cells);
      console.log(`workers=${w} checksum=${ck}`);
      if (ref === null) {
        ref = ck;
      } else if (ck !== ref) {
        console.error(`PARITY MISMATCH on workers=${w}: ${ck} != ${ref}`);
        process.exit(1);
      }
    }
    console.log("PARITY OK: bit-identical across 1/2/4/8 workers");
    return;
  }

  const t0 = performance.now();
  const cells = await runGrid(args.mode === "small", args.workers, seed);
  const checksum = computeGridChecksum(cells);
  const elapsedSec = (performance.now() - t0) / 1000.0;

  const specSha = computeSpecSha256(projectDir);
  const logicLines = countLogicLines(projectDir);

  // Real runtime checks (QNT-18): 1 vs 4 small-mode worker parity & 3-trigger vacuous detector
  const ckP1 = computeGridChecksum(await runGrid(true, 1, seed));
  const ckP4 = computeGridChecksum(await runGrid(true, 4, seed));
  const parityVerified = Boolean(ckP1) && ckP1 === ckP4;

  const tmpFlags: VacuousFlag[] = [];
  const v1 = evaluateCriterion(true, false, true, 1e-13, SE_FLOOR, 5.0, 1.0, "T1", tmpFlags);
  const v2 = evaluateCriterion(true, false, true, 1e-3, SE_FLOOR, 1500.0, 1.0, "T2", tmpFlags);
  const v3 = evaluateCriterion(true, false, true, 1e-3, SE_FLOOR, 5.0, 60.0, "T3", tmpFlags);
  const vacuousVerified = v1 === "hampa" && v2 === "hampa" && v3 === "hampa" && tmpFlags.length === 3;

  const evalBundle = evaluateAll(
    cells,
    parityVerified,
    vacuousVerified,
    Boolean(specSha),
    logicLines.total,
    logicLines.nonCatalog
  );

  writeOutputs(
    args.outDir,
    projectDir,
    cells,
    evalBundle,
    args.workers,
    seed,
    checksum,
    elapsedSec,
    args.mode,
    logicLines
  );

  const sm = evalBundle.criteriaSummary;
  console.log(
    `Oikos (${args.mode}, workers=${args.workers}) done in ${elapsedSec.toFixed(3)}s | ` +
      `checksum=${checksum} | tercapai=${sm.tercapai} sebagian=${sm.sebagian} ` +
      `belum=${sm.belum_tercapai} hampa=${sm.hampa}`
  );
}

main().catch((err) => {
  console.error(err);
  process.exit(1);
});
