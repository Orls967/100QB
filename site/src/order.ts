import type { DayGroup, SessionRef } from "./types";

export interface PagePair {
  readonly left: number;
  readonly right: number;
}

export interface BookOrder {
  readonly sessions: readonly SessionRef[];
  readonly cover: PagePair;
  readonly contents: PagePair;
  readonly index: PagePair;
  readonly stats: PagePair;
  readonly pageOfSession: (id: string) => PagePair | null;
  readonly prevNextSession: (
    id: string,
  ) => { readonly prev: SessionRef | null; readonly next: SessionRef | null };
  readonly dayRange: { readonly min: number; readonly max: number } | null;
}

export function buildBookOrder(days: readonly DayGroup[]): BookOrder {
  const sortedDays = [...days].sort((a, b) => a.day - b.day);
  const sessions: SessionRef[] = [];
  for (const group of sortedDays) {
    const sorted = [...group.sessions].sort((a, b) =>
      a.session.localeCompare(b.session),
    );
    sessions.push(...sorted);
  }

  const pageMap = new Map<string, PagePair>();
  const indexMap = new Map<string, number>();

  for (let i = 0; i < sessions.length; i += 1) {
    const s = sessions[i];
    if (!s) continue;
    pageMap.set(s.id, { left: 5 + i * 2, right: 6 + i * 2 });
    indexMap.set(s.id, i);
  }

  const afterSessions = 5 + sessions.length * 2;
  const firstDay = sortedDays[0];
  const lastDay = sortedDays[sortedDays.length - 1];

  return {
    sessions,
    cover: { left: 1, right: 2 },
    contents: { left: 3, right: 4 },
    index: { left: afterSessions, right: afterSessions + 1 },
    stats: { left: afterSessions + 2, right: afterSessions + 3 },
    pageOfSession: (id: string) => pageMap.get(id) ?? null,
    prevNextSession: (id: string) => {
      const idx = indexMap.get(id);
      if (idx === undefined) return { prev: null, next: null };
      return {
        prev: idx > 0 ? (sessions[idx - 1] ?? null) : null,
        next: idx + 1 < sessions.length ? (sessions[idx + 1] ?? null) : null,
      };
    },
    dayRange:
      firstDay && lastDay ? { min: firstDay.day, max: lastDay.day } : null,
  };
}
