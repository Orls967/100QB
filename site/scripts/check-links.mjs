import { existsSync, readFileSync } from "node:fs";
import { resolve } from "node:path";
import { fileURLToPath } from "node:url";

const GITHUB_PREFIX = "https://github.com/Orls967/100QB/";
const BASE_PREFIX = "/100QB/";

function readJson(path) {
  return JSON.parse(readFileSync(path, "utf8"));
}

function collectHtmlAssets(html) {
  const refs = [];
  const attrRe = /\b(?:src|href)="([^"]+)"/g;
  let match;
  while ((match = attrRe.exec(html)) !== null) {
    const val = match[1];
    if (!val || /^(https?:|mailto:|#)/.test(val)) continue;
    refs.push(val);
  }
  return refs;
}

export function checkDist(distDir) {
  const root = resolve(distDir);
  const errors = [];

  const indexHtmlPath = resolve(root, "index.html");
  if (!existsSync(indexHtmlPath)) {
    errors.push("Missing dist/index.html");
  } else {
    const html = readFileSync(indexHtmlPath, "utf8");
    for (const ref of collectHtmlAssets(html)) {
      const stripped = ref.startsWith(BASE_PREFIX)
        ? ref.slice(BASE_PREFIX.length)
        : ref.replace(/^\/+/, "");
      if (!stripped) continue;
      const assetPath = resolve(root, stripped);
      if (!existsSync(assetPath)) {
        errors.push(`Missing HTML asset: ${ref}`);
      }
    }
  }

  const indexJsonPath = resolve(root, "data/index.json");
  if (!existsSync(indexJsonPath)) {
    errors.push("Missing dist/data/index.json");
    return { errors, checkedSessions: 0, checkedFigures: 0 };
  }

  let idx;
  try {
    idx = readJson(indexJsonPath);
  } catch (err) {
    errors.push(`Invalid JSON in data/index.json: ${String(err)}`);
    return { errors, checkedSessions: 0, checkedFigures: 0 };
  }

  if (idx?.schema_version !== 1) {
    errors.push("data/index.json schema_version is not 1");
  }

  const sessionIds = [];
  for (const book of ["quant", "sim"]) {
    const days = idx?.books?.[book]?.days;
    if (!Array.isArray(days)) {
      errors.push(`Missing books.${book}.days in data/index.json`);
      continue;
    }
    for (const group of days) {
      for (const s of group?.sessions ?? []) {
        if (typeof s?.id === "string") sessionIds.push(s.id);
      }
    }
  }

  let checkedFigures = 0;
  for (const id of sessionIds) {
    const sPath = resolve(root, `data/sessions/${id}.json`);
    if (!existsSync(sPath)) {
      errors.push(`Missing session JSON: data/sessions/${id}.json`);
      continue;
    }
    let detail;
    try {
      detail = readJson(sPath);
    } catch (err) {
      errors.push(`Invalid JSON in data/sessions/${id}.json: ${String(err)}`);
      continue;
    }
    if (detail?.schema_version !== 1) {
      errors.push(`Session ${id} schema_version is not 1`);
    }
    for (const fig of detail?.figures ?? []) {
      checkedFigures += 1;
      const file = fig?.file;
      if (typeof file !== "string" || !existsSync(resolve(root, file))) {
        errors.push(`Missing figure for ${id}: ${String(file)}`);
      }
    }
    for (const key of ["project", "doc"]) {
      const url = detail?.urls?.[key];
      if (url !== null && url !== undefined) {
        if (typeof url !== "string" || !url.startsWith(GITHUB_PREFIX)) {
          errors.push(`Invalid external URL for ${id}.urls.${key}: ${String(url)}`);
        }
      }
    }
  }

  return { errors, checkedSessions: sessionIds.length, checkedFigures };
}

const isCli =
  process.argv[1] && resolve(process.argv[1]) === resolve(fileURLToPath(import.meta.url));

if (isCli) {
  const target = process.argv[2] ?? "dist";
  const result = checkDist(target);
  if (result.errors.length > 0) {
    for (const err of result.errors) {
      console.error(`ERROR: ${err}`);
    }
    console.error(`check-links: ${result.errors.length} error(s)`);
    process.exit(1);
  }
  console.log(
    `check-links: ok (${result.checkedSessions} sessions, ${result.checkedFigures} figures)`,
  );
}
