// Deterministic formatting, BigInt FNV-1a checksum, volume counters, and JSON/gzip output (TS-05, TS-06).

import crypto from "node:crypto";
import fs from "node:fs";
import path from "node:path";
import zlib from "node:zlib";

export function fmtDet(v: number): string {
  if (!Number.isFinite(v)) {
    throw new Error(`Non-finite float detected before output: ${v}`);
  }
  const clean = v === 0.0 ? 0.0 : v;
  return clean.toPrecision(12);
}

export function computeGridChecksum(rows: Array<Record<string, unknown>>): string {
  let h = 14695981039346656037n;
  const prime = 1099511628211n;
  const mask = 0xffffffffffffffffn;

  for (const r of rows) {
    const line =
      [
        r.id,
        r.model,
        fmtDet(Number(r.sigma_eps)),
        fmtDet(Number(r.dk)),
        r.estimator,
        fmtDet(Number(r.neg_rate_mean)),
        fmtDet(Number(r.neg_mass_mean)),
        fmtDet(Number(r.l1_err_mean)),
        fmtDet(Number(r.l2_err_mean)),
        fmtDet(Number(r.total_mass_mean)),
        fmtDet(Number(r.forward_err_mean)),
        fmtDet(Number(r.min_q_mean)),
      ].join("|") + "\n";

    for (let i = 0; i < line.length; i++) {
      h ^= BigInt(line.charCodeAt(i) & 0xff);
      h = (h * prime) & mask;
    }
  }
  return "0x" + h.toString(16).padStart(16, "0");
}

export function fileSHA256(filePath: string): string {
  if (!fs.existsSync(filePath)) return "";
  const data = fs.readFileSync(filePath);
  return crypto.createHash("sha256").update(data).digest("hex");
}

export function countLogicLines(projectDir: string): {
  total: number;
  catalog: number;
  nonCatalog: number;
} {
  let total = 0;
  let catalog = 0;
  const walk = (dir: string): void => {
    if (!fs.existsSync(dir)) return;
    for (const entry of fs.readdirSync(dir, { withFileTypes: true }).sort((a, b) => a.name.localeCompare(b.name))) {
      const full = path.join(dir, entry.name);
      if (entry.isDirectory()) {
        if (entry.name === "node_modules" || entry.name === "dist") continue;
        walk(full);
      } else if (entry.name.endsWith(".ts")) {
        const lines = fs.readFileSync(full, "utf8").split("\n");
        let inBlock = false;
        let inConstArr = false;
        for (const raw of lines) {
          const s = raw.trim();
          if (!s || s.startsWith("//")) continue;
          if (inBlock) {
            if (s.includes("*/")) inBlock = false;
            continue;
          }
          if (s.startsWith("/*")) {
            if (!s.includes("*/")) inBlock = true;
            continue;
          }
          total++;
          if (/^(?:export\s+)?const\s+[A-Z0-9_]+\b/.test(s)) {
            catalog++;
            if ((s.includes("[") && !s.includes("]")) || (s.includes("{") && !s.includes("}"))) {
              inConstArr = true;
            }
          } else if (inConstArr) {
            catalog++;
            if (s.includes("]") || s.includes("}")) inConstArr = false;
          }
        }
      }
    }
  };
  walk(path.join(projectDir, "src"));
  walk(path.join(projectDir, "tests"));
  return { total, catalog, nonCatalog: total - catalog };
}

export function countTheoryItems(docPath: string): { total: number; unique: number } {
  if (!fs.existsSync(docPath)) return { total: 0, unique: 0 };
  const lines = fs.readFileSync(docPath, "utf8").split("\n");
  let inSec9 = false;
  let total = 0;
  const seen = new Set<string>();
  const pat = /^\d+\.\s+\*\*([^*]+)\*\*/;
  for (const raw of lines) {
    const s = raw.trim();
    if (s.startsWith("## 9.")) {
      inSec9 = true;
      continue;
    }
    if (inSec9 && s.startsWith("## 10.")) break;
    if (!inSec9) continue;
    const m = s.match(pat);
    if (m) {
      total++;
      seen.add(m[1].trim().toLowerCase());
    }
  }
  return { total, unique: seen.size };
}

export function writeOutputs(
  outDir: string,
  report: Record<string, unknown>,
  gridRows: Array<Record<string, unknown>>
): void {
  fs.mkdirSync(outDir, { recursive: true });
  fs.writeFileSync(path.join(outDir, "results.json"), JSON.stringify(report, null, 2) + "\n", "utf8");

  if (gridRows.length > 0) {
    const keys = Object.keys(gridRows[0]);
    const lines = [keys.join(",")];
    for (const r of gridRows) {
      lines.push(
        keys
          .map((k) => {
            const v = r[k];
            if (typeof v === "number") return fmtDet(v);
            return String(v);
          })
          .join(",")
      );
    }
    const csvBytes = Buffer.from(lines.join("\n") + "\n", "utf8");
    const gzBytes = zlib.gzipSync(csvBytes, { level: 9 });
    fs.writeFileSync(path.join(outDir, "grid.csv.gz"), gzBytes);
  }
}
