import { formatPageNumber, h } from "../dom";
import { bookTitle, formatDayRange, formatInt, getMessages } from "../i18n";
import type { BookOrder } from "../order";
import { format, type Route } from "../router";
import type { BookId, Lang } from "../types";

export interface SpreadResult {
  readonly left: HTMLElement;
  readonly right: HTMLElement;
  readonly pageLeft: number;
  readonly pageRight: number;
}

export function renderCover(
  book: BookId,
  lang: Lang,
  order: BookOrder,
  onNavigate: (route: Route) => void,
): SpreadResult {
  const m = getMessages(lang);
  const langCounts = new Map<string, number>();
  for (const s of order.sessions) {
    langCounts.set(s.language, (langCounts.get(s.language) ?? 0) + 1);
  }
  const sortedLangs = [...langCounts.entries()].sort(
    (a, b) => b[1] - a[1] || a[0].localeCompare(b[0]),
  );

  function navBtn(route: Route, label: string, primary = false): HTMLElement {
    return h(
      "a",
      {
        className: primary ? "btn btn-primary" : "btn",
        href: format(route),
        onClick: (ev) => {
          ev.preventDefault();
          onNavigate(route);
        },
      },
      label,
    );
  }

  const left = h("article", {
    className: "page page-left page-blank",
    aria: { hidden: "true" },
  });

  const rows = sortedLangs.map(([language, count]) =>
    h(
      "tr",
      null,
      h("td", null, h("code", null, language)),
      h("td", { className: "num" }, formatInt(lang, count)),
    ),
  );

  const right = h(
    "article",
    { className: "page page-right" },
    h("p", { className: "kicker" }, m.siteTitle),
    h("h1", { className: "cover-title", tabIndex: -1, dataset: { text: bookTitle(lang, book) } }, bookTitle(lang, book)),
    h(
      "p",
      { className: "cover-summary" },
      `${m.cover.totalSessions}: ${formatInt(lang, order.sessions.length)} · ${formatDayRange(lang, order.dayRange)}`,
    ),
    h(
      "nav",
      { className: "action-row", aria: { label: bookTitle(lang, book) } },
      navBtn({ kind: "contents", lang, book }, m.nav.contents, true),
      navBtn({ kind: "index", lang, book }, m.nav.index),
      navBtn({ kind: "stats", lang, book }, m.nav.stats),
      navBtn({ kind: "shelf", lang }, m.nav.backToShelf),
    ),
    h("h2", null, m.cover.languagesHeading),
    h(
      "div",
      { className: "table-wrap" },
      h(
        "table",
        { className: "data-table" },
        h(
          "thead",
          null,
          h(
            "tr",
            null,
            h("th", { scope: "col" }, m.cover.languageCol),
            h("th", { scope: "col", className: "num" }, m.cover.countCol),
          ),
        ),
        h("tbody", null, ...rows),
      ),
    ),
    h("footer", { className: "page-footer" }, h("span", { className: "page-num" }, formatPageNumber(order.cover.right))),
  );

  return { left, right, pageLeft: order.cover.left, pageRight: order.cover.right };
}
