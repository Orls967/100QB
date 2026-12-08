import { describe, expect, it } from "vitest";
import { isSafeFigureSrc, validateIndex, validateSession } from "../src/data";

function validSessionObj(figFile: string): Record<string, unknown> {
  return {
    schema_version: 1,
    id: "018l",
    book: "sim",
    day: 18,
    session: "l",
    readme_no: 131,
    name: "Agora",
    title: { id: "Agora", en: "Agora" },
    summary: { id: "Ringkasan.", en: "Summary." },
    language: "cpp",
    date: "2026-12-07",
    concept_code: "S29",
    paths: { project: "projects/cpp/x", doc: null, results: "outputs/day018l/results.json" },
    urls: { project: "https://github.com/Orls967/100QB/tree/main/projects/cpp/x", doc: null },
    run: { completed: true, runtime_seconds: 12.5, scenarios: 100 },
    criteria: [],
    criteria_summary: { tercapai: 0, sebagian: 0, gagal: 0, hampa: 0, unknown: 0 },
    hypotheses: [],
    figures: [{ file: figFile, source: "outputs/day018l/svgs/1.svg" }],
    warnings: [],
  };
}

describe("data guards", () => {
  it("rejects non-v1 schemas and unsafe figure src patterns", () => {
    expect(() => validateIndex({ schema_version: 2 })).toThrow();
    expect(() => validateSession({ ...validSessionObj("fig/018l/1.svg"), schema_version: 2 })).toThrow();

    expect(isSafeFigureSrc("fig/018l/1.svg")).toBe(true);
    expect(isSafeFigureSrc("../fig/018l/1.svg")).toBe(false);
    expect(isSafeFigureSrc("javascript:alert(1)")).toBe(false);
    expect(isSafeFigureSrc("https://example.com/1.svg")).toBe(false);
    expect(isSafeFigureSrc("fig/18l/1.svg")).toBe(false);

    expect(() => validateSession(validSessionObj("../evil/1.svg"))).toThrow();
    expect(validateSession(validSessionObj("fig/018l/1.svg")).id).toBe("018l");
  });
});
