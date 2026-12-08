import type { BookId, IndexCounts, Lang } from "../types";
import { enMessages } from "./en";
import { idMessages, type Messages } from "./id";

export type { Messages } from "./id";

const LOCALES: Readonly<Record<Lang, string>> = {
  id: "id-ID",
  en: "en-US",
};

export function getMessages(lang: Lang): Messages {
  return lang === "en" ? enMessages : idMessages;
}

export function bookTitle(lang: Lang, book: BookId): string {
  const m = getMessages(lang);
  return book === "quant" ? m.books.quant : m.books.sim;
}

export function formatInt(lang: Lang, value: number): string {
  return new Intl.NumberFormat(LOCALES[lang], { maximumFractionDigits: 0 }).format(value);
}

export function formatAnchorValue(lang: Lang, value: number): string {
  if (value === 0) return "0";
  const abs = Math.abs(value);
  if (abs < 1e-4 || abs >= 1e7) {
    return value.toExponential(5);
  }
  return new Intl.NumberFormat(LOCALES[lang], {
    maximumSignificantDigits: 6,
  }).format(value);
}

export function formatRuntime(lang: Lang, seconds: number | null): string {
  const m = getMessages(lang);
  if (seconds === null) return m.session.unknownVal;
  const nf = new Intl.NumberFormat(LOCALES[lang], {
    minimumFractionDigits: 1,
    maximumFractionDigits: 1,
  });
  if (seconds >= 60) {
    const mins = Math.floor(seconds / 60);
    const rem = Math.round(seconds - mins * 60);
    const remStr = String(rem).padStart(2, "0");
    return `${mins} m ${remStr} s`;
  }
  return `${nf.format(seconds)} s`;
}

export function formatProgressLine(lang: Lang, counts: IndexCounts): string {
  const m = getMessages(lang);
  return `${formatInt(lang, counts.total)} ${m.shelf.uniqueSessions} · ${formatInt(lang, counts.readme_entries)} ${m.shelf.readmeEntries} · ${m.shelf.targetLabel} ${formatInt(lang, counts.target)}`;
}

export function formatDayRange(lang: Lang, range: { min: number; max: number } | null): string {
  if (!range) return "-";
  const m = getMessages(lang);
  return range.min === range.max
    ? `${m.shelf.dayRangeLabel} ${range.min}`
    : `${m.shelf.dayRangeLabel} ${range.min}–${range.max}`;
}

export function formatFigureAlt(lang: Lang, indexOneBased: number, sessionId: string): string {
  const m = getMessages(lang);
  return `${m.session.figureAltPrefix} ${indexOneBased} ${m.session.figureAltSession} ${sessionId}`;
}

export function pickTitle(lang: Lang, title: { id: string; en: string | null }): string {
  if (lang === "en" && title.en) return title.en;
  return title.id;
}
