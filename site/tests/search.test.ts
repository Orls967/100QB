import { describe, expect, it } from "vitest";
import { searchEntries, type SearchEntry } from "../src/search";

function makeEntry(
  id: string,
  day: number,
  session: string,
  book: "quant" | "sim",
  name: string,
  titleId: string,
  titleEn: string,
  language: string,
  conceptCode: string | null = null,
): SearchEntry {
  return {
    book,
    concept_code: conceptCode,
    ref: {
      id,
      day,
      session,
      readme_no: day,
      name,
      title: { id: titleId, en: titleEn },
      language,
      date: "2026-12-01",
      complete: true,
    },
  };
}

describe("search", () => {
  it("normalizes diacritics and ranks matches strictly by priority", () => {
    const entries: SearchEntry[] = [
      makeEntry("001a", 1, "a", "sim", "Zeta", "Bahasa lain", "Other", "kanerjing-lang"),
      makeEntry("002a", 2, "a", "sim", "Beta", "Judul kanerjing", "Title", "rust"),
      makeEntry("003a", 3, "a", "sim", "PreKanerjing", "T", "T", "go"),
      makeEntry("004a", 4, "a", "sim", "KanerjingPlus", "T", "T", "cpp"),
      makeEntry("005a", 5, "a", "sim", "Kǎn’érjǐng", "Saluran Bawah Tanah", "Underground Canal", "c", "S99"),
      makeEntry("006a", 6, "a", "quant", "Eranos", "Kredibilitas", "Credibility", "ruby", "Q36"),
    ];

    const res = searchEntries(entries, "kanerjing");
    const ids = res.sim.map((h) => h.entry.ref.id);
    expect(ids).toEqual(["005a", "004a", "003a", "002a", "001a"]);

    const byCode = searchEntries(entries, "q36");
    expect(byCode.quant.map((h) => h.entry.ref.id)).toEqual(["006a"]);
  });

  it("caps results at 50 and preserves deterministic (day, session) tie-break", () => {
    const entries: SearchEntry[] = Array.from({ length: 65 }, (_, i) =>
      makeEntry(
        `${String(i + 1).padStart(3, "0")}a`,
        65 - i,
        "a",
        i % 2 === 0 ? "quant" : "sim",
        `Alpha${i}`,
        "Model Alpha",
        "Alpha Model",
        "rust",
      ),
    );

    const res = searchEntries(entries, "alpha");
    expect(res.total).toBe(50);
    const allDays = [...res.quant, ...res.sim]
      .sort((a, b) => a.entry.ref.day - b.entry.ref.day)
      .map((h) => h.entry.ref.day);
    expect(allDays[0]).toBe(1);
    expect(allDays[allDays.length - 1]).toBe(50);
  });
});
