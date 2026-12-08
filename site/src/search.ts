import type { BookId, BookIndex, SessionRef } from "./types";

export interface SearchEntry {
  readonly ref: SessionRef;
  readonly book: BookId;
  readonly concept_code?: string | null;
}

export interface SearchHit {
  readonly entry: SearchEntry;
  readonly rank: number;
}

export interface GroupedSearchResults {
  readonly total: number;
  readonly quant: readonly SearchHit[];
  readonly sim: readonly SearchHit[];
}

export const MAX_SEARCH_RESULTS = 50;

export function normalizeText(raw: string): string {
  return raw
    .normalize("NFD")
    .replace(/\p{M}/gu, "")
    .replace(/['’ʼ`]/g, "")
    .toLowerCase()
    .trim()
    .replace(/\s+/g, " ");
}

function rankEntry(entry: SearchEntry, query: string): number {
  const name = normalizeText(entry.ref.name);
  if (name === query) return 1;
  if (name.startsWith(query)) return 2;

  const id = normalizeText(entry.ref.id);
  if (id === query) return 3;

  const code = entry.concept_code ? normalizeText(entry.concept_code) : "";
  if (code !== "" && code === query) return 4;

  if (name.includes(query)) return 5;

  const titleId = normalizeText(entry.ref.title.id);
  const titleEn = entry.ref.title.en ? normalizeText(entry.ref.title.en) : "";
  if (titleId.includes(query) || titleEn.includes(query)) return 6;

  const lang = normalizeText(entry.ref.language);
  if (lang.includes(query)) return 7;

  return 0;
}

export function collectEntries(
  index: BookIndex,
  conceptCodes?: ReadonlyMap<string, string | null>,
): SearchEntry[] {
  const entries: SearchEntry[] = [];
  for (const book of ["quant", "sim"] as const) {
    for (const group of index.books[book].days) {
      for (const ref of group.sessions) {
        const code = conceptCodes?.get(ref.id) ?? null;
        entries.push({ ref, book, concept_code: code });
      }
    }
  }
  return entries;
}

export function searchEntries(
  entries: readonly SearchEntry[],
  rawQuery: string,
  limit = MAX_SEARCH_RESULTS,
): GroupedSearchResults {
  const query = normalizeText(rawQuery);
  if (query === "") {
    return { total: 0, quant: [], sim: [] };
  }

  const matched: SearchHit[] = [];
  for (const entry of entries) {
    const rank = rankEntry(entry, query);
    if (rank > 0) {
      matched.push({ entry, rank });
    }
  }

  matched.sort((a, b) => {
    if (a.rank !== b.rank) return a.rank - b.rank;
    if (a.entry.ref.day !== b.entry.ref.day) {
      return a.entry.ref.day - b.entry.ref.day;
    }
    return a.entry.ref.session.localeCompare(b.entry.ref.session);
  });

  const sliced = matched.slice(0, limit);
  const quant: SearchHit[] = [];
  const sim: SearchHit[] = [];
  for (const hit of sliced) {
    if (hit.entry.book === "quant") quant.push(hit);
    else sim.push(hit);
  }

  return { total: sliced.length, quant, sim };
}
