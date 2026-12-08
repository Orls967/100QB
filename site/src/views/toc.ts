import { formatPageNumber, h } from "../dom";
import { bookTitle, getMessages, pickTitle } from "../i18n";
import type { BookOrder } from "../order";
import { format, type Route } from "../router";
import type { BookId, DayGroup, Lang } from "../types";
import type { SpreadResult } from "./cover";

export function renderToc(
  book: BookId,
  lang: Lang,
  days: readonly DayGroup[],
  order: BookOrder,
  onNavigate: (route: Route) => void,
): SpreadResult {
  const m = getMessages(lang);
  const sortedDays = [...days].sort((a, b) => a.day - b.day);

  const jumpLinks = sortedDays.map((g) =>
    h(
      "button",
      {
        type: "button",
        className: "chip",
        onClick: () => {
          const el = document.getElementById(`toc-day-${g.day}`);
          el?.scrollIntoView({ behavior: "auto", block: "start" });
        },
      },
      `${m.toc.dayPrefix} ${g.day}`,
    ),
  );

  function renderDaySection(group: DayGroup): HTMLElement {
    const items = [...group.sessions]
      .sort((a, b) => a.session.localeCompare(b.session))
      .map((s) => {
        const target: Route = { kind: "session", lang, book, day: s.day, session: s.session };
        const pages = order.pageOfSession(s.id);
        return h(
          "li",
          { className: "toc-item" },
          h(
            "a",
            {
              className: "toc-link",
              href: format(target),
              onClick: (ev) => {
                ev.preventDefault();
                onNavigate(target);
              },
            },
            h("span", { className: "toc-sess" }, s.session),
            h("span", { className: "toc-name" }, s.name),
            h("span", { className: "toc-title" }, pickTitle(lang, s.title)),
            h("code", { className: "toc-lang" }, s.language),
            h("span", { className: "toc-date" }, s.date ?? "-"),
            !s.complete
              ? h("span", { className: "badge badge-warn" }, m.toc.incompleteLabel)
              : null,
            h("span", { className: "toc-page" }, pages ? `${m.toc.pagePrefix} ${pages.left}` : ""),
          ),
        );
      });

    return h(
      "section",
      { className: "toc-day", id: `toc-day-${group.day}` },
      h("h2", { className: "toc-day-heading" }, `${m.toc.dayPrefix} ${group.day}`),
      h("ul", { className: "toc-list" }, ...items),
    );
  }

  const splitAt = Math.ceil(sortedDays.length / 2);
  const leftDays = sortedDays.slice(0, splitAt);
  const rightDays = sortedDays.slice(splitAt);

  const left = h(
    "article",
    { className: "page page-left" },
    h("p", { className: "kicker" }, bookTitle(lang, book)),
    h("h1", { tabIndex: -1 }, m.toc.heading),
    h(
      "nav",
      { className: "chip-bar", aria: { label: m.toc.jumpToDay } },
      ...jumpLinks,
    ),
    ...leftDays.map(renderDaySection),
    h("footer", { className: "page-footer" }, h("span", { className: "page-num" }, formatPageNumber(order.contents.left))),
  );

  const right = h(
    "article",
    { className: "page page-right" },
    ...rightDays.map(renderDaySection),
    h("footer", { className: "page-footer" }, h("span", { className: "page-num" }, formatPageNumber(order.contents.right))),
  );

  return { left, right, pageLeft: order.contents.left, pageRight: order.contents.right };
}
