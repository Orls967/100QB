import type {
  BilingualSummary,
  BilingualText,
  BookId,
  BookIndex,
  CriteriaStatus,
  CriteriaSummary,
  CriterionItem,
  DayGroup,
  FigureRef,
  GlossaryItem,
  HypothesisItem,
  HypothesisStatus,
  QuantAnchor,
  SessionDetail,
  SessionRef,
} from "./types";

const FIG_SRC_RE = /^fig\/\d{3}[a-z]+\/\d+\.svg$/;
const GITHUB_PREFIX = "https://github.com/Orls967/100QB/";

export const CRITERIA_STATUSES: readonly CriteriaStatus[] = [
  "tercapai",
  "sebagian",
  "gagal",
  "hampa",
  "unknown",
];

export const HYPOTHESIS_STATUSES: readonly HypothesisStatus[] = [
  "didukung",
  "terbantah",
  "tidak_teruji",
  "unknown",
];

function isRecord(v: unknown): v is Record<string, unknown> {
  return typeof v === "object" && v !== null && !Array.isArray(v);
}

function reqStr(obj: Record<string, unknown>, key: string): string {
  const v = obj[key];
  if (typeof v !== "string") throw new Error(`Expected string for ${key}`);
  return v;
}

function optStr(obj: Record<string, unknown>, key: string): string | null {
  const v = obj[key];
  if (v === null || v === undefined) return null;
  if (typeof v !== "string") throw new Error(`Expected string|null for ${key}`);
  return v;
}

function reqInt(obj: Record<string, unknown>, key: string): number {
  const v = obj[key];
  if (typeof v !== "number" || !Number.isInteger(v)) {
    throw new Error(`Expected integer for ${key}`);
  }
  return v;
}

function reqNum(obj: Record<string, unknown>, key: string): number {
  const v = obj[key];
  if (typeof v !== "number" || !Number.isFinite(v)) {
    throw new Error(`Expected number for ${key}`);
  }
  return v;
}

function optNum(obj: Record<string, unknown>, key: string): number | null {
  const v = obj[key];
  if (v === null || v === undefined) return null;
  if (typeof v !== "number" || !Number.isFinite(v)) {
    throw new Error(`Expected number|null for ${key}`);
  }
  return v;
}

function reqBook(v: unknown): BookId {
  if (v === "quant" || v === "sim") return v;
  throw new Error("Invalid book id");
}

function reqCritStatus(v: unknown): CriteriaStatus {
  if (
    v === "tercapai" ||
    v === "sebagian" ||
    v === "gagal" ||
    v === "hampa" ||
    v === "unknown"
  ) {
    return v;
  }
  throw new Error("Invalid criterion status");
}

function reqHypStatus(v: unknown): HypothesisStatus {
  if (
    v === "didukung" ||
    v === "terbantah" ||
    v === "tidak_teruji" ||
    v === "unknown"
  ) {
    return v;
  }
  throw new Error("Invalid hypothesis status");
}

function parseBilingualText(raw: unknown): BilingualText {
  if (!isRecord(raw)) throw new Error("Invalid title object");
  return { id: reqStr(raw, "id"), en: optStr(raw, "en") };
}

function parseBilingualSummary(raw: unknown): BilingualSummary {
  if (!isRecord(raw)) throw new Error("Invalid summary object");
  return { id: optStr(raw, "id"), en: optStr(raw, "en") };
}

function parseSessionRef(raw: unknown): SessionRef {
  if (!isRecord(raw)) throw new Error("Invalid session ref");
  const complete = raw["complete"];
  if (typeof complete !== "boolean") throw new Error("Invalid complete flag");
  return {
    id: reqStr(raw, "id"),
    day: reqInt(raw, "day"),
    session: reqStr(raw, "session"),
    readme_no: reqInt(raw, "readme_no"),
    name: reqStr(raw, "name"),
    title: parseBilingualText(raw["title"]),
    language: reqStr(raw, "language"),
    date: optStr(raw, "date"),
    complete,
  };
}

function parseDayGroups(raw: unknown): DayGroup[] {
  if (!isRecord(raw) || !Array.isArray(raw["days"])) {
    throw new Error("Invalid book days");
  }
  return raw["days"].map((d) => {
    if (!isRecord(d) || !Array.isArray(d["sessions"])) {
      throw new Error("Invalid day group");
    }
    return {
      day: reqInt(d, "day"),
      sessions: d["sessions"].map(parseSessionRef),
    };
  });
}

export function isSafeFigureSrc(src: unknown): src is string {
  return typeof src === "string" && FIG_SRC_RE.test(src);
}

export function isSafeExternalUrl(url: unknown): url is string {
  return typeof url === "string" && url.startsWith(GITHUB_PREFIX);
}

export function validateIndex(raw: unknown): BookIndex {
  if (!isRecord(raw) || raw["schema_version"] !== 1) {
    throw new Error("Unsupported index schema_version");
  }
  const countsRaw = raw["counts"];
  const booksRaw = raw["books"];
  const glossaryRaw = raw["glossary"];
  const langsRaw = raw["languages"];
  if (!isRecord(countsRaw) || !isRecord(booksRaw) || !Array.isArray(glossaryRaw) || !isRecord(langsRaw)) {
    throw new Error("Malformed index structure");
  }

  const glossary: GlossaryItem[] = glossaryRaw.map((g) => {
    if (!isRecord(g)) throw new Error("Invalid glossary entry");
    return {
      term: reqStr(g, "term"),
      book: reqBook(g["book"]),
      id: reqStr(g, "id"),
    };
  });

  const languages: Record<string, number> = {};
  for (const [k, v] of Object.entries(langsRaw)) {
    if (typeof v !== "number" || !Number.isInteger(v)) {
      throw new Error(`Invalid language count for ${k}`);
    }
    languages[k] = v;
  }

  return {
    schema_version: 1,
    source_commit: optStr(raw, "source_commit"),
    repo_url: reqStr(raw, "repo_url"),
    counts: {
      total: reqInt(countsRaw, "total"),
      quant: reqInt(countsRaw, "quant"),
      sim: reqInt(countsRaw, "sim"),
      target: reqInt(countsRaw, "target"),
      readme_entries: reqInt(countsRaw, "readme_entries"),
    },
    books: {
      quant: { days: parseDayGroups(booksRaw["quant"]) },
      sim: { days: parseDayGroups(booksRaw["sim"]) },
    },
    glossary,
    languages,
  };
}

export function validateSession(raw: unknown): SessionDetail {
  if (!isRecord(raw) || raw["schema_version"] !== 1) {
    throw new Error("Unsupported session schema_version");
  }
  const pathsRaw = raw["paths"];
  const urlsRaw = raw["urls"];
  const runRaw = raw["run"];
  const summaryRaw = raw["criteria_summary"];
  const criteriaRaw = raw["criteria"];
  const hypRaw = raw["hypotheses"];
  const figRaw = raw["figures"];
  const warnRaw = raw["warnings"];

  if (
    !isRecord(pathsRaw) ||
    !isRecord(urlsRaw) ||
    !isRecord(runRaw) ||
    !isRecord(summaryRaw) ||
    !Array.isArray(criteriaRaw) ||
    !Array.isArray(hypRaw) ||
    !Array.isArray(figRaw) ||
    !Array.isArray(warnRaw)
  ) {
    throw new Error("Malformed session structure");
  }

  const criteria: CriterionItem[] = criteriaRaw.map((c) => {
    if (!isRecord(c)) throw new Error("Invalid criterion item");
    return {
      code: reqStr(c, "code"),
      name: reqStr(c, "name"),
      status: reqCritStatus(c["status"]),
      status_raw: reqStr(c, "status_raw"),
    };
  });

  const criteria_summary: CriteriaSummary = {
    tercapai: reqInt(summaryRaw, "tercapai"),
    sebagian: reqInt(summaryRaw, "sebagian"),
    gagal: reqInt(summaryRaw, "gagal"),
    hampa: reqInt(summaryRaw, "hampa"),
    unknown: reqInt(summaryRaw, "unknown"),
  };

  const hypotheses: HypothesisItem[] = hypRaw.map((h) => {
    if (!isRecord(h)) throw new Error("Invalid hypothesis item");
    return {
      code: reqStr(h, "code"),
      name: reqStr(h, "name"),
      status: reqHypStatus(h["status"]),
      status_raw: reqStr(h, "status_raw"),
    };
  });

  const figures: FigureRef[] = figRaw.map((f) => {
    if (!isRecord(f) || !isSafeFigureSrc(f["file"])) {
      throw new Error("Unsafe figure src rejected");
    }
    return { file: f["file"], source: reqStr(f, "source") };
  });

  const warnings: string[] = warnRaw.map((w) => {
    if (typeof w !== "string") throw new Error("Invalid warning entry");
    return w;
  });

  const completedRaw = runRaw["completed"];
  const completed =
    typeof completedRaw === "boolean"
      ? completedRaw
      : completedRaw === null || completedRaw === undefined
        ? null
        : (() => {
            throw new Error("Invalid run.completed");
          })();

  const book = reqBook(raw["book"]);
  const base: SessionDetail = {
    schema_version: 1,
    id: reqStr(raw, "id"),
    book,
    day: reqInt(raw, "day"),
    session: reqStr(raw, "session"),
    readme_no: reqInt(raw, "readme_no"),
    name: reqStr(raw, "name"),
    title: parseBilingualText(raw["title"]),
    summary: parseBilingualSummary(raw["summary"]),
    language: reqStr(raw, "language"),
    date: optStr(raw, "date"),
    concept_code: optStr(raw, "concept_code"),
    paths: {
      project: optStr(pathsRaw, "project"),
      doc: optStr(pathsRaw, "doc"),
      results: optStr(pathsRaw, "results"),
    },
    urls: {
      project: optStr(urlsRaw, "project"),
      doc: optStr(urlsRaw, "doc"),
    },
    run: {
      completed,
      runtime_seconds: optNum(runRaw, "runtime_seconds"),
      scenarios: optNum(runRaw, "scenarios"),
    },
    criteria,
    criteria_summary,
    hypotheses,
    figures,
    warnings,
  };

  if (book === "quant") {
    const qRaw = raw["quant"];
    if (!isRecord(qRaw) || !Array.isArray(qRaw["anchors"])) {
      throw new Error("Missing quant.anchors");
    }
    const anchors: QuantAnchor[] = qRaw["anchors"].map((a) => {
      if (!isRecord(a)) throw new Error("Invalid anchor item");
      return { name: reqStr(a, "name"), value: reqNum(a, "value") };
    });
    return { ...base, quant: { anchors } };
  }

  return base;
}

export type FetchLike = (input: string) => Promise<{
  readonly ok: boolean;
  readonly status: number;
  json(): Promise<unknown>;
}>;

export interface DataStore {
  loadIndex(): Promise<BookIndex>;
  loadSession(id: string): Promise<SessionDetail>;
  loadBookSessions(book: BookId, concurrency?: number): Promise<readonly SessionDetail[]>;
  getCachedConceptCodes(): ReadonlyMap<string, string | null>;
}

export function createDataStore(baseUrl: string, fetchFn: FetchLike = fetch): DataStore {
  const base = baseUrl.endsWith("/") ? baseUrl : `${baseUrl}/`;
  let indexPromise: Promise<BookIndex> | null = null;
  const sessionPromises = new Map<string, Promise<SessionDetail>>();
  const conceptCodes = new Map<string, string | null>();

  async function fetchJson(relPath: string): Promise<unknown> {
    const res = await fetchFn(`${base}${relPath}`);
    if (!res.ok) {
      throw new Error(`HTTP ${res.status} for ${relPath}`);
    }
    return res.json();
  }

  function loadIndex(): Promise<BookIndex> {
    if (!indexPromise) {
      indexPromise = fetchJson("data/index.json").then(validateIndex);
    }
    return indexPromise;
  }

  function loadSession(id: string): Promise<SessionDetail> {
    const existing = sessionPromises.get(id);
    if (existing) return existing;
    const p = fetchJson(`data/sessions/${encodeURIComponent(id)}.json`)
      .then(validateSession)
      .then((detail) => {
        conceptCodes.set(detail.id, detail.concept_code);
        return detail;
      });
    sessionPromises.set(id, p);
    return p;
  }

  async function loadBookSessions(book: BookId, concurrency = 8): Promise<readonly SessionDetail[]> {
    const idx = await loadIndex();
    const ids: string[] = [];
    for (const day of idx.books[book].days) {
      for (const s of day.sessions) {
        ids.push(s.id);
      }
    }
    const results: SessionDetail[] = new Array(ids.length);
    let cursor = 0;

    async function worker(): Promise<void> {
      while (cursor < ids.length) {
        const i = cursor;
        cursor += 1;
        const id = ids[i];
        if (!id) continue;
        results[i] = await loadSession(id);
      }
    }

    const workers = Array.from(
      { length: Math.min(concurrency, Math.max(1, ids.length)) },
      () => worker(),
    );
    await Promise.all(workers);
    return results;
  }

  return {
    loadIndex,
    loadSession,
    loadBookSessions,
    getCachedConceptCodes: () => conceptCodes,
  };
}
