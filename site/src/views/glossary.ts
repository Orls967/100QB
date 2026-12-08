import { formatPageNumber, h } from "../dom";
import { bookTitle, getMessages } from "../i18n";
import type { BookOrder } from "../order";
import { format, type Route } from "../router";
import { normalizeText } from "../search";
import type { BookId, GlossaryItem, Lang, SessionRef } from "../types";
import type { SpreadResult } from "./cover";

const LETTERS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ".split("");

export function renderGlossary(
  book: BookId,
  lang: Lang,
  glossary: readonly GlossaryItem[],
  order: BookOrder,
  onNavigate: (route: Route) => void,
): SpreadResult {
  const m = getMessages(lang);
  const refById = new Map<string, SessionRef>(order.sessions.map((s) => [s.id, s]));
  const items = glossary.filter((g) => g.book === book);
  const byLetter = new Map<string, GlossaryItem[]>();

  for (const item of items) {
    const folded = normalizeText(item.term);
    const ch = (folded[0] ?? "#").toUpperCase();
    const bucket = /^[A-Z]$/.test(ch) ? ch : "#";
    const list = byLetter.get(bucket) ?? [];
    list.push(item);
    byLetter.set(bucket, list);
  }

  const letterBar = h(
    "nav",
    { className: "letter-bar", aria: { label: m.glossary.heading } },
    ...LETTERS.map((letter) => {
      const hasEntries = (byLetter.get(letter)?.length ?? 0) > 0;
      return h(
        "button",
        {
          type: "button",
          className: "chip",
          disabled: !hasEntries,
          onClick: () => {
            document.getElementById(`glossary-${letter}`)?.scrollIntoView({ behavior: "auto" });
          },
        },
        letter,
      );
    }),
  );

  function renderLetterGroup(letter: string): HTMLElement | null {
    const group = byLetter.get(letter);
    if (!group || group.length === 0) return null;
    const rows = group.map((g) => {
      const ref = refById.get(g.id);
      if (!ref) {
        return h("li", { className: "glossary-item" }, g.term, " ", h("code", null, g.id));
      }
      const target: Route = { kind: "session", lang, book, day: ref.day, session: ref.session };
      return h(
        "li",
        { className: "glossary-item" },
        h(
          "a",
          {
            className: "glossary-link",
            href: format(target),
            onClick: (ev) => {
              ev.preventDefault();
              onNavigate(target);
            },
          },
          h("span", { className: "glossary-term" }, g.term),
          h("code", null, g.id),
        ),
      );
    });

    return h(
      "section",
      { className: "glossary-group", id: `glossary-${letter}` },
      h("h2", null, letter),
      h("ul", { className: "glossary-list" }, ...rows),
    );
  }

  const activeLetters = LETTERS.filter((l) => (byLetter.get(l)?.length ?? 0) > 0);
  const split = Math.ceil(activeLetters.length / 2);
  const leftLetters = activeLetters.slice(0, split);
  const rightLetters = activeLetters.slice(split);

  const left = h(
    "article",
    { className: "page page-left" },
    h("p", { className: "kicker" }, bookTitle(lang, book)),
    h("h1", { tabIndex: -1 }, m.glossary.heading),
    letterBar,
    ...leftLetters.map(renderLetterGroup),
    h("footer", { className: "page-footer" }, h("span", { className: "page-num" }, formatPageNumber(order.index.left))),
  );

  const right = h(
    "article",
    { className: "page page-right" },
    ...rightLetters.map(renderLetterGroup),
    h("footer", { className: "page-footer" }, h("span", { className: "page-num" }, formatPageNumber(order.index.right))),
  );

  return { left, right, pageLeft: order.index.left, pageRight: order.index.right };
}
