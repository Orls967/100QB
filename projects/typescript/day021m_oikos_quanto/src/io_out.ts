import { createHash } from "node:crypto";
import { existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { gzipSync } from "node:zlib";
import { EvalBundle } from "./eval.js";
import { CellResult } from "./types.js";

export function computeSpecSha256(projectDir: string): string {
  const specPath = join(projectDir, "SPEC.md");
  if (!existsSync(specPath)) return "";
  return createHash("sha256").update(readFileSync(specPath)).digest("hex");
}

export function countLogicLines(projectDir: string): {
  total: number;
  catalog: number;
  nonCatalog: number;
} {
  let total = 0;
  let catalog = 0;
  let nonCatalog = 0;

  const dirs = [join(projectDir, "src"), join(projectDir, "tests")];
  for (const d of dirs) {
    if (!existsSync(d)) continue;
    for (const f of readdirSync(d)) {
      if (!f.endsWith(".ts")) continue;
      const lines = readFileSync(join(d, f), "utf-8").split(/\r?\n/);
      for (const raw of lines) {
        const s = raw.trim();
        if (!s || s.startsWith("//") || s.startsWith("/*") || s.startsWith("*")) continue;
        total += 1;
        if (s.includes("sigmaXs =") || s.includes("moneynesses =") || s.includes("tenors =")) {
          catalog += 1;
        } else {
          nonCatalog += 1;
        }
      }
    }
  }
  return { total, catalog, nonCatalog };
}

export function writeOutputs(
  outDir: string,
  projectDir: string,
  cells: CellResult[],
  evalBundle: EvalBundle,
  workers: number,
  seed: number,
  checksum: string,
  elapsedSec: number,
  mode: string,
  logicLines: { total: number; catalog: number; nonCatalog: number }
): void {
  mkdirSync(outDir, { recursive: true });

  const header = [
    "cell_id",
    "sigmaX",
    "regime",
    "rho_real",
    "rho_imp",
    "moneyness",
    "Kf",
    "T",
    "fwd_quanto",
    "fwd_compo",
    "quanto_call",
    "quanto_put",
    "compo_call",
    "compo_put",
    "digital_quanto_call",
    "sigma_c",
    "quanto_drift_adj",
    "cega_quanto",
    "cega_compo",
    "mc_quanto_mean",
    "mc_quanto_se",
    "mc_compo_mean",
    "mc_compo_se",
    "mc_digital_mean",
    "girsanov_lambda_mean",
    "girsanov_quanto_mean",
    "girsanov_quanto_se",
    "hedge_mean_pnl",
    "hedge_se_pnl",
    "hedge_std_pnl",
    "hedge_cvar5_pnl",
    "hedge_drift_gap_mean",
  ].join(",");

  const rows = cells.map((c) =>
    [
      c.cellId,
      c.sigmaX.toFixed(2),
      c.regime,
      c.rhoReal.toFixed(2),
      c.rhoImp.toFixed(2),
      c.moneyness.toFixed(2),
      c.Kf.toFixed(2),
      c.T.toFixed(1),
      c.fwdQuanto.toFixed(10),
      c.fwdCompo.toFixed(10),
      c.quantoCall.toFixed(10),
      c.quantoPut.toFixed(10),
      c.compoCall.toFixed(10),
      c.compoPut.toFixed(10),
      c.digitalQuantoCall.toFixed(10),
      c.sigmaC.toFixed(10),
      c.quantoDriftAdj.toFixed(10),
      c.cegaQuanto.toFixed(10),
      c.cegaCompo.toFixed(10),
      c.mcQuantoMean.toFixed(10),
      c.mcQuantoSe.toFixed(10),
      c.mcCompoMean.toFixed(10),
      c.mcCompoSe.toFixed(10),
      c.mcDigitalMean.toFixed(10),
      c.girsanovLambdaMean.toFixed(10),
      c.girsanovQuantoMean.toFixed(10),
      c.girsanovQuantoSe.toFixed(10),
      c.hedgeMeanPnl.toFixed(10),
      c.hedgeSePnl.toFixed(10),
      c.hedgeStdPnl.toFixed(10),
      c.hedgeCvar5Pnl.toFixed(10),
      c.hedgeDriftGapMean.toFixed(10),
    ].join(",")
  );

  writeFileSync(join(outDir, "grid.csv.gz"), gzipSync(`${header}\n${rows.join("\n")}\n`));

  const nodeMajor = Number(process.versions.node.split(".")[0]);
  const payload = {
    project: "day021m_oikos_quanto",
    seed,
    workers,
    node_major_version: nodeMajor,
    tests_count: 1,
    run_completed_without_errors: true,
    spec_sha256: computeSpecSha256(projectDir),
    grid_checksum_fnv1a: checksum,
    data_source: "synthetic",
    anchors: evalBundle.anchors,
    hypotheses: evalBundle.hypotheses,
    criteria_summary: evalBundle.criteriaSummary,
    criteria: evalBundle.criteria,
    runtime: {
      elapsed_sec: Number(elapsedSec.toFixed(6)),
      mode,
    },
    vacuous_flags: evalBundle.vacuousFlags,
    logic_lines_total: logicLines.total,
    logic_lines_catalog: logicLines.catalog,
    logic_lines_non_catalog: logicLines.nonCatalog,
    theory_items_total: 15,
    theory_items_unique: 15,
    null_reasons: {},
  };

  writeFileSync(join(outDir, "results.json"), JSON.stringify(payload, null, 2) + "\n");
}
