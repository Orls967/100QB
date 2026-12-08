import { CRITERIA_STATUSES } from "../data";
import { formatPageNumber, h } from "../dom";
import { bookTitle, formatInt, getMessages } from "../i18n";
import type { BookOrder } from "../order";
import type { BookId, CriteriaStatus, Lang, SessionDetail } from "../types";
import type { SpreadResult } from "./cover";

interface StatRow {
  readonly label: string;
  readonly count: number;
  readonly statusClass?: string;
}

function renderBarTable(
  lang: Lang,
  heading: string,
  rows: readonly StatRow[],
  maxVal: number,
  totalVal: number,
): HTMLElement {
  const m = getMessages(lang);
  const denom = Math.max(1, maxVal);
  const totalDenom = Math.max(1, totalVal);

  return h(
    "section",
    { className: "block" },
    h("h2", null, heading),
    h(
      "div",
      { className: "table-wrap" },
      h(
        "table",
        { className: "data-table stats-table" },
        h(
          "thead",
          null,
          h(
            "tr",
            null,
            h("th", { scope: "col" }, m.stats.labelCol),
            h("th", { scope: "col", className: "num" }, m.stats.countCol),
            h("th", { scope: "col" }, m.stats.shareCol),
          ),
        ),
        h(
          "tbody",
          null,
          ...rows.map((r) => {
            const widthPct = Math.round((r.count / denom) * 100);
            const sharePct = Math.round((r.count / totalDenom) * 100);
            const barClass = r.statusClass ? `bar-fill ${r.statusClass}` : "bar-fill";
            return h(
              "tr",
              null,
              h("td", null, r.label),
              h("td", { className: "num" }, formatInt(lang, r.count)),
              h(
                "td",
                null,
                h(
                  "div",
                  { className: "bar-cell" },
                  h("div", { className: "bar-track" }, h("div", { className: barClass, style: `width:${widthPct}%` })),
                  h("span", { className: "bar-pct" }, `${sharePct}%`),
                ),
              ),
            );
          }),
        ),
      ),
    ),
  );
}

export function renderStats(
  book: BookId,
  lang: Lang,
  order: BookOrder,
  details: readonly SessionDetail[] | null,
): SpreadResult {
  const m = getMessages(lang);
  const totalSessions = order.sessions.length;

  const langCounts = new Map<string, number>();
  const dayCounts = new Map<number, number>();
  let completeCount = 0;
  for (const s of order.sessions) {
    langCounts.set(s.language, (langCounts.get(s.language) ?? 0) + 1);
    dayCounts.set(s.day, (dayCounts.get(s.day) ?? 0) + 1);
    if (s.complete) completeCount += 1;
  }

  const langRows: StatRow[] = [...langCounts.entries()]
    .sort((a, b) => b[1] - a[1] || a[0].localeCompare(b[0]))
    .map(([label, count]) => ({ label, count }));
  const langMax = langRows[0]?.count ?? 1;

  const completeRows: StatRow[] = [
    { label: m.stats.completeLabel, count: completeCount, statusClass: "status-tercapai" },
    { label: m.stats.incompleteLabel, count: totalSessions - completeCount, statusClass: "status-sebagian" },
  ];

  const dayRows: StatRow[] = [...dayCounts.entries()]
    .sort((a, b) => a[0] - b[0])
    .map(([day, count]) => ({ label: `${m.toc.dayPrefix} ${day}`, count }));
  const dayMax = Math.max(1, ...dayRows.map((r) => r.count));

  let criteriaBlock: HTMLElement;
  if (!details) {
    criteriaBlock = h(
      "section",
      { className: "block" },
      h("h2", null, m.stats.criteriaTotals),
      h("p", { className: "muted" }, m.stats.loading),
    );
  } else {
    const totals: Record<CriteriaStatus, number> = {
      tercapai: 0,
      sebagian: 0,
      gagal: 0,
      hampa: 0,
      unknown: 0,
    };
    for (const d of details) {
      for (const st of CRITERIA_STATUSES) {
        totals[st] += d.criteria_summary[st];
      }
    }
    const sumCrit = CRITERIA_STATUSES.reduce((acc, st) => acc + totals[st], 0);
    const maxCrit = Math.max(1, ...CRITERIA_STATUSES.map((st) => totals[st]));
    const critRows: StatRow[] = CRITERIA_STATUSES.map((st) => ({
      label: m.criteriaStatus[st],
      count: totals[st],
      statusClass: `status-${st}`,
    }));
    criteriaBlock = renderBarTable(lang, m.stats.criteriaTotals, critRows, maxCrit, sumCrit);
  }

  const left = h(
    "article",
    { className: "page page-left" },
    h("p", { className: "kicker" }, bookTitle(lang, book)),
    h("h1", { tabIndex: -1 }, m.stats.heading),
    renderBarTable(lang, m.stats.byLanguage, langRows, langMax, totalSessions),
    renderBarTable(lang, m.stats.completeness, completeRows, totalSessions, totalSessions),
    h("footer", { className: "page-footer" }, h("span", { className: "page-num" }, formatPageNumber(order.stats.left))),
  );

  const right = h(
    "article",
    { className: "page page-right" },
    criteriaBlock,
    renderBarTable(lang, m.stats.byDay, dayRows, dayMax, totalSessions),
    h("footer", { className: "page-footer" }, h("span", { className: "page-num" }, formatPageNumber(order.stats.right))),
  );

  return { left, right, pageLeft: order.stats.left, pageRight: order.stats.right };
}
