import { spawnSync } from "node:child_process";
import { existsSync } from "node:fs";
import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const siteDir = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const venvPython = resolve(siteDir, "../.venv/bin/python");
const pythonBin = existsSync(venvPython) ? venvPython : "python3";
const scriptPath = resolve(siteDir, "../scripts/build_book_data.py");

const result = spawnSync(pythonBin, [scriptPath, "--out", "public/data"], {
  cwd: siteDir,
  stdio: "inherit",
});

if (result.error) {
  console.error(result.error.message);
  process.exit(1);
}
process.exit(result.status ?? 1);
