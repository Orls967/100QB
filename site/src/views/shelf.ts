import { h } from "../dom";
import {
  bookTitle,
  formatDayRange,
  formatInt,
  formatProgressLine,
  getMessages,
} from "../i18n";
import { buildBookOrder } from "../order";
import { format, type Route } from "../router";
import type { BookId, BookIndex, Lang } from "../types";

export interface ShelfCallbacks {
  readonly onNavigate: (route: Route) => void;
}

export function renderShelf(
  index: BookIndex,
  lang: Lang,
  callbacks: ShelfCallbacks,
): HTMLElement {
  const m = getMessages(lang);
  const quantOrder = buildBookOrder(index.books.quant.days);
  const simOrder = buildBookOrder(index.books.sim.days);

  const searchInput = h("input", {
    type: "search",
    className: "search-input",
    id: "shelf-search-input",
    placeholder: m.shelf.searchPlaceholder,
    aria: { label: m.shelf.searchPlaceholder },
  });

  const searchForm = h(
    "form",
    {
      className: "shelf-search",
      role: "search",
      onSubmit: (ev) => {
        ev.preventDefault();
        callbacks.onNavigate({ kind: "search", lang, query: searchInput.value.trim() });
      },
    },
    searchInput,
    h("button", { type: "submit", className: "btn" }, m.shelf.searchSubmit),
  );

  function renderBookCard(book: BookId, count: number, range: { min: number; max: number } | null): HTMLElement {
    const target: Route = { kind: "cover", lang, book };
    return h(
      "a",
      {
        className: "shelf-book",
        href: format(target),
        dataset: { book },
        onClick: (ev) => {
          ev.preventDefault();
          callbacks.onNavigate(target);
        },
      },
      h("span", { className: "shelf-spine" }, book === "quant" ? m.books.quantShort : m.books.simShort),
      h("h2", { className: "shelf-book-title" }, bookTitle(lang, book)),
      h(
        "p",
        { className: "shelf-book-meta" },
        `${formatInt(lang, count)} ${m.shelf.sessionsUnit}`,
      ),
      h("p", { className: "shelf-book-days" }, formatDayRange(lang, range)),
      h("span", { className: "shelf-book-cta" }, m.nav.openBook),
    );
  }

  return h(
    "section",
    { className: "shelf-view" },
    h(
      "div",
      { className: "shelf-header" },
      h("h1", { tabIndex: -1 }, m.shelf.heading),
      h("p", { className: "progress-line" }, formatProgressLine(lang, index.counts)),
      searchForm,
    ),
    h(
      "section",
      { className: "shelf" },
      renderBookCard("quant", index.counts.quant, quantOrder.dayRange),
      renderBookCard("sim", index.counts.sim, simOrder.dayRange),
    ),
  );
}
