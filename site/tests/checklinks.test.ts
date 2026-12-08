import { mkdirSync, mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { afterEach, describe, expect, it } from "vitest";
import { checkDist } from "../scripts/check-links.mjs";

const tempDirs: string[] = [];

function makeMiniDist(includeFigure: boolean): string {
  const dir = mkdtempSync(join(tmpdir(), "qb100-dist-"));
  tempDirs.push(dir);

  mkdirSync(join(dir, "assets"), { recursive: true });
  mkdirSync(join(dir, "data/sessions"), { recursive: true });
  mkdirSync(join(dir, "fig/018l"), { recursive: true });

  writeFileSync(
    join(dir, "index.html"),
    '<!doctype html><script type="module" src="/100QB/assets/app.js"></script><link rel="stylesheet" href="/100QB/assets/app.css">',
  );
  writeFileSync(join(dir, "assets/app.js"), "console.info('ok');");
  writeFileSync(join(dir, "assets/app.css"), "body{}");
  writeFileSync(
    join(dir, "data/index.json"),
    JSON.stringify({
      schema_version: 1,
      books: {
        quant: { days: [] },
        sim: { days: [{ day: 18, sessions: [{ id: "018l" }] }] },
      },
    }),
  );
  writeFileSync(
    join(dir, "data/sessions/018l.json"),
    JSON.stringify({
      schema_version: 1,
      id: "018l",
      figures: [{ file: "fig/018l/1.svg", source: "outputs/day018l/svgs/1.svg" }],
      urls: {
        project: "https://github.com/Orls967/100QB/tree/main/projects/cpp/day018l_agora_cpp",
        doc: "https://github.com/Orls967/100QB/blob/main/docs/project-explanations/day018l_sim_agora-cpp.md",
      },
    }),
  );

  if (includeFigure) {
    writeFileSync(join(dir, "fig/018l/1.svg"), "<svg/>");
  }
  return dir;
}

afterEach(() => {
  while (tempDirs.length > 0) {
    const dir = tempDirs.pop();
    if (dir) rmSync(dir, { recursive: true, force: true });
  }
});

describe("check-links", () => {
  it("passes when all html assets, sessions, figures, and GitHub URLs exist", () => {
    const dist = makeMiniDist(true);
    const res = checkDist(dist);
    expect(res.errors).toEqual([]);
    expect(res.checkedSessions).toBe(1);
    expect(res.checkedFigures).toBe(1);
  });

  it("fails when a referenced figure SVG is missing from dist", () => {
    const dist = makeMiniDist(false);
    const res = checkDist(dist);
    expect(res.errors.length).toBeGreaterThan(0);
    expect(res.errors[0]).toContain("fig/018l/1.svg");
  });
});
