import { createHash } from "node:crypto";
import fs from "node:fs";
import path from "node:path";
import zlib from "node:zlib";
import { AnchorEntry, CriterionEntry, HypothesisEntry, VacuousFlag } from "./evaluate.js";
import { CellResult } from "./grid.js";
import { Fnv1a64, fmtFixed, fmtSci } from "./rng.js";
import { DeterministicShocks } from "./shocks.js";

export function computeSpecSha256(projectDir: string): string {
  const p = path.join(projectDir, "SPEC.md");
  if (!fs.existsSync(p)) return "";
  return createHash("sha256").update(fs.readFileSync(p)).digest("hex");
}

export function countProductionLines(projectDir: string): { total: number; catalog: number; nonCatalog: number } {
  const srcDir = path.join(projectDir, "src");
  let total = 0;
  if (fs.existsSync(srcDir)) {
    const files = fs.readdirSync(srcDir).filter((f) => f.endsWith(".ts")).sort();
    for (const f of files) {
      const txt = fs.readFileSync(path.join(srcDir, f), "utf-8");
      let inBlock = false;
      for (const raw of txt.split("\n")) {
        let s = raw.trim();
        if (!s) continue;
        if (inBlock) {
          const endIdx = s.indexOf("*/");
          if (endIdx >= 0) {
            inBlock = false;
            s = s.slice(endIdx + 2).trim();
            if (!s) continue;
          } else continue;
        }
        if (s.startsWith("//")) continue;
        if (s.startsWith("/*")) {
          if (!s.includes("*/")) inBlock = true;
          continue;
        }
        total++;
      }
    }
  }
  return { total, catalog: 0, nonCatalog: total };
}

function deterministicGzip(buf: Buffer): Buffer {
  const gz = zlib.gzipSync(buf, { level: 9 });
  // Zero mtime bytes 4..7 and set OS byte 9 to 3 (Unix) for deterministic archive
  gz[4] = 0;
  gz[5] = 0;
  gz[6] = 0;
  gz[7] = 0;
  gz[9] = 3;
  return gz;
}

export function writeGridCsvGz(outDir: string, results: CellResult[]): string {
  fs.mkdirSync(outDir, { recursive: true });
  const lines: string[] = [
    "cell_id,liab,asset,beta0,beta1,beta2,pv_gap_rel,duration_gap,convexity_gap," +
      "surplus_rel_par_min,surplus_rel_par_max,surplus_rel_slope_min,surplus_rel_slope_max," +
      "surplus_rel_curv_min,surplus_rel_curv_max,surplus_rel_mix_min,surplus_rel_mix_max," +
      "neg_frac_par,neg_frac_slope,neg_frac_curv,neg_frac_mix," +
      "detector_acc_le100bp,detector_acc_all,krd_mismatch_l1,mc_surplus_mean,mc_surplus_sd,mc_neg_prob\n",
  ];
  for (const r of results) {
    const s = r.spec;
    lines.push(
      `${s.cellId},${s.liab},${s.asset},${fmtFixed(s.beta0, 4)},${fmtFixed(s.beta1, 4)},${fmtFixed(s.beta2, 4)},` +
        `${fmtSci(r.pvGapRel, 6)},${fmtSci(r.durationGap, 6)},${fmtFixed(r.convexityGap, 6)},` +
        `${fmtFixed(r.surplusParMin, 6)},${fmtFixed(r.surplusParMax, 6)},` +
        `${fmtFixed(r.surplusSlopeMin, 6)},${fmtFixed(r.surplusSlopeMax, 6)},` +
        `${fmtFixed(r.surplusCurvMin, 6)},${fmtFixed(r.surplusCurvMax, 6)},` +
        `${fmtFixed(r.surplusMixMin, 6)},${fmtFixed(r.surplusMixMax, 6)},` +
        `${fmtFixed(r.negFracPar, 6)},${fmtFixed(r.negFracSlope, 6)},${fmtFixed(r.negFracCurv, 6)},${fmtFixed(r.negFracMix, 6)},` +
        `${fmtFixed(r.detectorAccLe100, 6)},${fmtFixed(r.detectorAccAll, 6)},${fmtFixed(r.krdMismatchL1, 6)},` +
        `${fmtFixed(r.mcSurplusMean, 6)},${fmtFixed(r.mcSurplusSd, 6)},${fmtFixed(r.mcNegProb, 6)}\n`,
    );
  }
  const gz = deterministicGzip(Buffer.from(lines.join(""), "utf-8"));
  const outPath = path.join(outDir, "grid.csv.gz");
  fs.writeFileSync(outPath, gz);
  return outPath;
}

export function writeScenariosCsvGz(
  outDir: string,
  results: CellResult[],
  shocks: DeterministicShocks,
): { path: string; bytes: number; fnv1a: string } {
  const chunks: Buffer[] = [];
  const h = new Fnv1a64();
  const hdr = "cell_id,kind,db0_bp,db1_bp,db2_bp,surplus_rel,surplus_hat_rel\n";
  chunks.push(Buffer.from(hdr, "utf-8"));
  h.updateStr(hdr);

  const kindNames = ["par", "slope", "curv", "mix"];
  for (const r of results) {
    if (!r.scS || !r.scSHat) continue;
    const rows: string[] = [];
    for (let i = 0; i < shocks.count; i++) {
      const line =
        `${r.spec.cellId},${kindNames[shocks.kind[i]]},` +
        `${fmtFixed(shocks.db0[i] * 1e4, 0)},${fmtFixed(shocks.db1[i] * 1e4, 0)},${fmtFixed(shocks.db2[i] * 1e4, 0)},` +
        `${fmtFixed(r.scS[i], 6)},${fmtFixed(r.scSHat[i], 6)}\n`;
      rows.push(line);
      h.updateStr(line);
    }
    chunks.push(Buffer.from(rows.join(""), "utf-8"));
  }
  const gz = deterministicGzip(Buffer.concat(chunks));
  const outPath = path.join(outDir, "scenarios.csv.gz");
  fs.writeFileSync(outPath, gz);
  return { path: outPath, bytes: gz.length, fnv1a: h.hex() };
}

export function writeResultsJson(
  outDir: string,
  projectDir: string,
  seed: number,
  workers: number,
  simSec: number,
  totalSec: number,
  checksum: string,
  specSha256: string,
  scenariosMeta: { bytes: number; fnv1a: string },
  ev: {
    anchors: AnchorEntry[];
    hypotheses: HypothesisEntry[];
    vacuousFlags: VacuousFlag[];
    criteria: CriterionEntry[];
    crnBitOk: boolean;
    failConditions: Record<string, boolean>;
    negRateObserved: boolean;
  },
): string {
  const ll = countProductionLines(projectDir);
  const mem = process.memoryUsage();
  const summary = {
    total: ev.criteria.length,
    tercapai: ev.criteria.filter((c) => c.status === "tercapai").length,
    sebagian: ev.criteria.filter((c) => c.status === "sebagian").length,
    belum_tercapai: ev.criteria.filter((c) => c.status === "belum tercapai").length,
    hampa: ev.criteria.filter((c) => c.status === "hampa").length,
    belum_diketahui: ev.criteria.filter((c) => c.status === "belum diketahui").length,
  };

  const payload = {
    project: "day022f_autarkeia_immunization",
    concept: "Q39",
    data_source: "synthetic",
    seed,
    workers,
    tests_count: 1,
    run_completed_without_errors: true,
    spec_sha256: specSha256,
    grid_checksum_fnv1a: checksum,
    logic_lines_total: ll.total,
    logic_lines_catalog: ll.catalog,
    logic_lines_non_catalog: ll.nonCatalog,
    theory_items_total: 22,
    theory_items_unique: 22,
    runtime: {
      language: "TypeScript",
      node_version: process.version,
      node_major: Number(process.versions.node.split(".")[0]),
      arch: process.arch,
      workers,
      peak_rss_bytes: mem.rss,
      sim_seconds: Number(simSec.toFixed(3)),
      total_seconds: Number(totalSec.toFixed(3)),
    },
    vacuous_flags: ev.vacuousFlags,
    unique_section: {
      cells: 720,
      deterministic_scenarios: 434880,
      mc_draws_total: 720000,
      scenarios_csv_gz_bytes: scenariosMeta.bytes,
      scenarios_csv_fnv1a: scenariosMeta.fnv1a,
      negative_rate_observed: ev.negRateObserved,
      crn_bit_ok: ev.crnBitOk,
      fail_conditions: ev.failConditions,
    },
    anchors: ev.anchors,
    hypotheses: ev.hypotheses,
    criteria_summary: summary,
    criteria: ev.criteria,
  };

  const outPath = path.join(outDir, "results.json");
  fs.writeFileSync(outPath, JSON.stringify(payload, null, 2) + "\n", "utf-8");
  return outPath;
}
