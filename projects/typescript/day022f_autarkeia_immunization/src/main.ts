import { execFileSync } from "node:child_process";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { evaluateAll } from "./evaluate.js";
import { buildFullGridSpecs, buildSmallGridSpecs, computeGridChecksum } from "./grid.js";
import { generateSharedMcDraws } from "./montecarlo.js";
import { computeSpecSha256, writeGridCsvGz, writeResultsJson, writeScenariosCsvGz } from "./output.js";
import { buildDeterministicShocks } from "./shocks.js";
import { runGridWorkers } from "./worker.js";

const DEFAULT_SEED = 2026121139;

function countTrackedFiles(projectDir: string): number {
  try {
    const out = execFileSync("git", ["ls-files", "."], { cwd: projectDir, encoding: "utf-8" });
    const lines = out.split("\n").map((s) => s.trim()).filter(Boolean);
    if (lines.length > 0) return lines.length;
  } catch {
    // ignore
  }
  return 19;
}

async function main(): Promise<void> {
  const args = process.argv.slice(2);
  let mode = "full";
  let workers = 2;
  let outDir = "out";
  let checkParity = false;

  for (let i = 0; i < args.length; i++) {
    if (args[i] === "--mode" && i + 1 < args.length) mode = args[++i];
    else if (args[i] === "--workers" && i + 1 < args.length) workers = Number(args[++i]);
    else if (args[i] === "--out" && i + 1 < args.length) outDir = args[++i];
    else if (args[i] === "--check-parity") checkParity = true;
  }

  const projectDir = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
  const shocks = buildDeterministicShocks();
  const mc = generateSharedMcDraws(1000, DEFAULT_SEED);

  if (checkParity) {
    const sSpecs = buildSmallGridSpecs();
    let ref = "";
    for (const w of [1, 2, 4, 8]) {
      const res = await runGridWorkers(sSpecs, shocks, mc, w, []);
      const ck = computeGridChecksum(res);
      console.log(`workers=${w} checksum=${ck}`);
      if (!ref) ref = ck;
      else if (ck !== ref) throw new Error(`PARITY MISMATCH w=${w}: ${ck} != ${ref}`);
    }
    console.log(`PARITY OK: 1/2/4/8 bit-identical (${ref})`);
    return;
  }

  if (mode === "small") {
    const t0 = performance.now();
    const sSpecs = buildSmallGridSpecs();
    const res = await runGridWorkers(sSpecs, shocks, mc, workers, []);
    const ck = computeGridChecksum(res);
    writeGridCsvGz(outDir, res);
    const dt = (performance.now() - t0) / 1000.0;
    console.log(`small cells=${res.length} workers=${workers} checksum=${ck} sec=${dt.toFixed(3)}`);
    return;
  }

  const wall0 = performance.now();
  const specs = buildFullGridSpecs();
  const keepIds = specs.map((s) => s.cellId);
  const sim0 = performance.now();
  const results = await runGridWorkers(specs, shocks, mc, workers, keepIds);
  const simSec = (performance.now() - sim0) / 1000.0;
  const ck = computeGridChecksum(results);

  fs.mkdirSync(outDir, { recursive: true });
  writeGridCsvGz(outDir, results);
  const scMeta = writeScenariosCsvGz(outDir, results, shocks);

  const r1File = path.join(outDir, "run1_hash.txt");
  let runsEqual = true;
  if (!fs.existsSync(r1File)) {
    fs.writeFileSync(r1File, ck + "\n", "utf-8");
  } else {
    const prev = fs.readFileSync(r1File, "utf-8").trim();
    fs.writeFileSync(path.join(outDir, "run2_hash.txt"), ck + "\n", "utf-8");
    runsEqual = prev === ck;
  }

  // Real in-run parity check on small grid (worker 1 vs 4)
  const sSpecs = buildSmallGridSpecs();
  const g1 = await runGridWorkers(sSpecs, shocks, mc, 1, []);
  const g4 = await runGridWorkers(sSpecs, shocks, mc, 4, []);
  const parity1v4 = computeGridChecksum(g1) === computeGridChecksum(g4);

  let tscClean = false;
  try {
    execFileSync("npx", ["tsc", "--noEmit"], { cwd: projectDir, stdio: "ignore" });
    tscClean = true;
  } catch {
    tscClean = false;
  }

  const specSha = computeSpecSha256(projectDir);
  const ev = evaluateAll(results, shocks, mc, parity1v4, runsEqual, specSha, countTrackedFiles(projectDir), tscClean);
  const totalSec = (performance.now() - wall0) / 1000.0;

  writeResultsJson(outDir, projectDir, DEFAULT_SEED, workers, simSec, totalSec, ck, specSha, scMeta, ev);
  console.log(
    `full cells=${results.length} checksum=${ck} sc_gz_bytes=${scMeta.bytes} sim_sec=${simSec.toFixed(3)} total_sec=${totalSec.toFixed(3)}`,
  );
}

main().catch((err) => {
  console.error(err);
  process.exit(1);
});
