import { h } from "../dom";
import { bookTitle, formatInt, getMessages, pickTitle } from "../i18n";
import { format, type Route } from "../router";
import {
  collectEntries,
  MAX_SEARCH_RESULTS,
  searchEntries,
  type SearchHit,
} from "../search";
import type { BookId, BookIndex, Lang } from "../types";

export interface SearchViewCallbacks {
  readonly onNavigate: (route: Route) => void;
  readonly onReplaceQuery: (query: string) => void;
  readonly conceptCodes: ReadonlyMap<string, string | null>;
}

export function renderSearch(
  index: BookIndex,
  lang: Lang,
  initialQuery: string,
  callbacks: SearchViewCallbacks,
): HTMLElement {
  const m = getMessages(lang);
  const entries = collectEntries(index, callbacks.conceptCodes);
  const resultsBox = h("div", { className: "search-results" });

  function renderGroup(book: BookId, hits: readonly SearchHit[]): HTMLElement | null {
    if (hits.length === 0) return null;
    return h(
      "section",
      { className: "search-group", dataset: { book } },
      h("h2", null, `${bookTitle(lang, book)} (${formatInt(lang, hits.length)})`),
      h(
        "ul",
        { className: "toc-list" },
        ...hits.map((hit) => {
          const s = hit.entry.ref;
          const target: Route = { kind: "session", lang, book, day: s.day, session: s.session };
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
                  callbacks.onNavigate(target);
                },
              },
              h("code", null, s.id),
              h("span", { className: "toc-name" }, s.name),
              h("span", { className: "toc-title" }, pickTitle(lang, s.title)),
              h("code", { className: "toc-lang" }, s.language),
            ),
          );
        }),
      ),
    );
  }

  function updateResults(q: string): void {
    resultsBox.replaceChildren();
    if (q.trim() === "") {
      resultsBox.appendChild(h("p", { className: "muted" }, m.search.promptEmpty));
      return;
    }
    const grouped = searchEntries(entries, q, MAX_SEARCH_RESULTS);
    if (grouped.total === 0) {
      resultsBox.appendChild(h("p", { className: "muted" }, m.search.noResults));
      return;
    }
    resultsBox.appendChild(
      h(
        "p",
        { className: "search-count" },
        `${formatInt(lang, grouped.total)} ${m.search.resultsCount}${grouped.total >= MAX_SEARCH_RESULTS ? ` · ${m.search.limitNote}` : ""}`,
      ),
    );
    const qGroup = renderGroup("quant", grouped.quant);
    const sGroup = renderGroup("sim", grouped.sim);
    if (qGroup) resultsBox.appendChild(qGroup);
    if (sGroup) resultsBox.appendChild(sGroup);
  }

  let debounceTimer: number | null = null;
  const input = h("input", {
    type: "search",
    id: "search-page-input",
    className: "search-input",
    value: initialQuery,
    placeholder: m.search.placeholder,
    aria: { label: m.search.placeholder },
    onInput: () => {
      const q = input.value;
      if (debounceTimer !== null) window.clearTimeout(debounceTimer);
      debounceTimer = window.setTimeout(() => {
        debounceTimer = null;
        callbacks.onReplaceQuery(q);
        updateResults(q);
      }, 120);
    },
  });

  updateResults(initialQuery);

  return h(
    "section",
    { className: "search-view" },
    h("h1", { tabIndex: -1 }, m.search.heading),
    h(
      "form",
      {
        className: "shelf-search",
        role: "search",
        onSubmit: (ev) => {
          ev.preventDefault();
          callbacks.onReplaceQuery(input.value);
          updateResults(input.value);
        },
      },
      input,
    ),
    resultsBox,
  );
}
