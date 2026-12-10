// CLI entry point for Techne (day021h).

import path from "node:path";
import { fileURLToPath } from "node:url";

import { defaultConfig, runPipeline, smallConfig } from "./grid.js";

async function main(): Promise<void> {
  const args = process.argv.slice(2);
  let mode: "full" | "small" = "full";
  let workers = 4;
  let outDir = "out";
  let seedOverride = 0n;
  let checkParity = false;

  for (let i = 0; i < args.length; i++) {
    const a = args[i];
    if (a === "--mode" && i + 1 < args.length) mode = args[++i] === "small" ? "small" : "full";
    else if (a === "--workers" && i + 1 < args.length) workers = Number(args[++i]);
    else if (a === "--out" && i + 1 < args.length) outDir = args[++i];
    else if (a === "--seed" && i + 1 < args.length) seedOverride = BigInt(args[++i]);
    else if (a === "--check-parity") checkParity = true;
  }

  const thisDir = path.dirname(fileURLToPath(import.meta.url));
  const projDir = path.resolve(thisDir, "../..");
  const docPath = path.resolve(projDir, "../../../docs/project-explanations/day021h_quant_techne-breeden.md");

  if (checkParity) {
    const checksums: Record<number, string> = {};
    for (const w of [1, 2, 4, 8]) {
      const cfg = smallConfig();
      cfg.workers = w;
      cfg.writeOutputs = false;
      cfg.projectDir = projDir;
      cfg.specPath = path.join(projDir, "SPEC.md");
      cfg.docPath = docPath;
      const rep = await runPipeline(cfg);
      checksums[w] = String(rep.grid_checksum_fnv1a);
      const rt = rep.runtime as { seconds: number };
      console.log(`workers=${w} checksum=${checksums[w]} time=${rt.seconds.toFixed(3)}s`);
    }
    const uniq = new Set(Object.values(checksums));
    if (uniq.size !== 1) {
      throw new Error(`PARITY FAILURE: ${JSON.stringify(checksums)}`);
    }
    console.log(`PARITY PASS: all workers (1,2,4,8) identical ${uniq.values().next().value}`);
    return;
  }

  const cfg = mode === "small" ? smallConfig() : defaultConfig();
  cfg.workers = workers;
  cfg.outDir = outDir;
  if (seedOverride !== 0n) cfg.seed = seedOverride;
  cfg.projectDir = projDir;
  cfg.specPath = path.join(projDir, "SPEC.md");
  cfg.docPath = docPath;

  const rep = await runPipeline(cfg);
  const rt = rep.runtime as { seconds: number };
  const cs = rep.criteria_summary as Record<string, number>;
  console.log(
    `Techne (${cfg.mode}) completed in ${rt.seconds.toFixed(3)}s | workers=${rep.workers} | checksum=${rep.grid_checksum_fnv1a}`
  );
  console.log(
    `Criteria summary: total=${cs.total} tercapai=${cs.tercapai} sebagian=${cs.sebagian} belum_tercapai=${cs.belum_tercapai} hampa=${cs.hampa} belum_diketahui=${cs.belum_diketahui}`
  );
}

main().catch((err) => {
  console.error(err);
  process.exit(1);
});
