import { CRITERIA_STATUSES, isSafeFigureSrc } from "../data";
import { externalLink, formatPageNumber, h } from "../dom";
import {
  bookTitle,
  formatAnchorValue,
  formatFigureAlt,
  formatInt,
  formatRuntime,
  getMessages,
  pickTitle,
} from "../i18n";
import type { BookOrder } from "../order";
import { format, type Route } from "../router";
import type { Lang, SessionDetail } from "../types";
import type { SpreadResult } from "./cover";

export function renderSession(
  detail: SessionDetail,
  lang: Lang,
  order: BookOrder,
  baseUrl: string,
  onNavigate: (route: Route) => void,
): SpreadResult {
  const m = getMessages(lang);
  const pages = order.pageOfSession(detail.id) ?? { left: 5, right: 6 };
  const { prev, next } = order.prevNextSession(detail.id);
  const base = baseUrl.endsWith("/") ? baseUrl : `${baseUrl}/`;

  const metaItems: HTMLElement[] = [
    h("dt", null, m.session.idLabel),
    h("dd", null, h("code", null, detail.id)),
    h("dt", null, m.session.languageLabel),
    h("dd", null, h("code", null, detail.language)),
    h("dt", null, m.session.dateLabel),
    h("dd", null, detail.date ?? "-"),
    h("dt", null, m.session.readmeNoLabel),
    h("dd", null, formatInt(lang, detail.readme_no)),
  ];
  if (detail.concept_code) {
    metaItems.splice(2, 0, h("dt", null, m.session.conceptLabel), h("dd", null, h("code", null, detail.concept_code)));
  }

  let summaryBlock: HTMLElement;
  if (lang === "en") {
    if (detail.summary.en) {
      summaryBlock = h("p", { className: "summary-text" }, detail.summary.en);
    } else if (detail.summary.id) {
      summaryBlock = h(
        "div",
        { className: "summary-fallback" },
        h("p", { className: "badge badge-warn" }, m.session.enNotAvailable),
        h("p", { className: "summary-text" }, detail.summary.id),
      );
    } else {
      summaryBlock = h("p", { className: "muted" }, m.session.summaryMissing);
    }
  } else {
    summaryBlock = detail.summary.id
      ? h("p", { className: "summary-text" }, detail.summary.id)
      : h("p", { className: "muted" }, m.session.summaryMissing);
  }

  const prevLink = prev
    ? h(
        "a",
        {
          className: "btn",
          href: format({ kind: "session", lang, book: detail.book, day: prev.day, session: prev.session }),
          onClick: (ev) => {
            ev.preventDefault();
            onNavigate({ kind: "session", lang, book: detail.book, day: prev.day, session: prev.session });
          },
        },
        `${m.nav.prev}: ${prev.name}`,
      )
    : h("span", { className: "muted" }, "");

  const nextLink = next
    ? h(
        "a",
        {
          className: "btn",
          href: format({ kind: "session", lang, book: detail.book, day: next.day, session: next.session }),
          onClick: (ev) => {
            ev.preventDefault();
            onNavigate({ kind: "session", lang, book: detail.book, day: next.day, session: next.session });
          },
        },
        `${m.nav.next}: ${next.name}`,
      )
    : h("span", { className: "muted" }, "");

  const tocRoute: Route = { kind: "contents", lang, book: detail.book };
  const tocLink = h(
    "a",
    {
      className: "btn",
      href: format(tocRoute),
      onClick: (ev) => {
        ev.preventDefault();
        onNavigate(tocRoute);
      },
    },
    m.nav.backToContents,
  );

  const left = h(
    "article",
    { className: "page page-left" },
    h("p", { className: "kicker" }, `${bookTitle(lang, detail.book)} · ${m.toc.dayPrefix} ${detail.day}`),
    h("h1", { className: "session-name", tabIndex: -1 }, detail.name),
    h("p", { className: "session-title" }, pickTitle(lang, detail.title)),
    h("dl", { className: "meta-grid" }, ...metaItems),
    h("section", { className: "block" }, h("h2", null, m.session.summaryHeading), summaryBlock),
    h(
      "footer",
      { className: "page-footer" },
      h("span", { className: "page-num" }, formatPageNumber(pages.left)),
      prevLink,
    ),
  );

  const summaryBadges = CRITERIA_STATUSES.filter((st) => detail.criteria_summary[st] > 0).map((st) =>
    h(
      "span",
      { className: `badge status-${st}` },
      `${m.criteriaStatus[st]}: ${formatInt(lang, detail.criteria_summary[st])}`,
    ),
  );

  const criteriaSection = h(
    "section",
    { className: "block" },
    h("h2", null, m.session.criteriaHeading),
    summaryBadges.length > 0 ? h("div", { className: "badge-row" }, ...summaryBadges) : null,
    detail.criteria.length === 0
      ? h("p", { className: "muted" }, m.session.criteriaEmpty)
      : h(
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
                h("th", { scope: "col" }, m.session.codeCol),
                h("th", { scope: "col" }, m.session.nameCol),
                h("th", { scope: "col" }, m.session.statusCol),
              ),
            ),
            h(
              "tbody",
              null,
              ...detail.criteria.map((c) =>
                h(
                  "tr",
                  null,
                  h("td", null, h("code", null, c.code)),
                  h("td", null, c.name),
                  h("td", null, h("span", { className: `badge status-${c.status}` }, m.criteriaStatus[c.status])),
                ),
              ),
            ),
          ),
        ),
  );

  const hypothesesSection =
    detail.hypotheses.length > 0
      ? h(
          "section",
          { className: "block" },
          h("h2", null, m.session.hypothesesHeading),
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
                  h("th", { scope: "col" }, m.session.codeCol),
                  h("th", { scope: "col" }, m.session.nameCol),
                  h("th", { scope: "col" }, m.session.statusCol),
                ),
              ),
              h(
                "tbody",
                null,
                ...detail.hypotheses.map((hyp) =>
                  h(
                    "tr",
                    null,
                    h("td", null, h("code", null, hyp.code)),
                    h("td", null, hyp.name),
                    h("td", null, h("span", { className: `badge hyp-${hyp.status}` }, m.hypothesisStatus[hyp.status])),
                  ),
                ),
              ),
            ),
          ),
        )
      : null;

  const completedText =
    detail.run.completed === true
      ? m.session.yes
      : detail.run.completed === false
        ? m.session.no
        : m.session.unknownVal;

  const runSection = h(
    "section",
    { className: "block" },
    h("h2", null, m.session.runHeading),
    h(
      "dl",
      { className: "meta-grid" },
      h("dt", null, m.session.completedLabel),
      h("dd", null, completedText),
      h("dt", null, m.session.runtimeLabel),
      h("dd", null, formatRuntime(lang, detail.run.runtime_seconds)),
      h("dt", null, m.session.scenariosLabel),
      h(
        "dd",
        null,
        detail.run.scenarios !== null ? formatInt(lang, detail.run.scenarios) : m.session.unknownVal,
      ),
    ),
  );

  const anchorsSection =
    detail.book === "quant" && detail.quant
      ? h(
          "section",
          { className: "block" },
          h("h2", null, m.session.anchorsHeading),
          detail.quant.anchors.length === 0
            ? h("p", { className: "muted" }, m.session.anchorsEmpty)
            : h(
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
                      h("th", { scope: "col" }, m.session.anchorNameCol),
                      h("th", { scope: "col", className: "num" }, m.session.anchorValueCol),
                    ),
                  ),
                  h(
                    "tbody",
                    null,
                    ...detail.quant.anchors.map((a) =>
                      h(
                        "tr",
                        null,
                        h("td", null, h("code", null, a.name)),
                        h("td", { className: "num" }, formatAnchorValue(lang, a.value)),
                      ),
                    ),
                  ),
                ),
              ),
        )
      : null;

  const safeFigs = detail.figures.filter((f) => isSafeFigureSrc(f.file)).slice(0, 2);
  const figuresSection =
    safeFigs.length > 0
      ? h(
          "section",
          { className: "block" },
          h("h2", null, m.session.figuresHeading),
          h(
            "div",
            { className: "figure-grid" },
            ...safeFigs.map((fig, idx) =>
              h(
                "figure",
                { className: "figure-card" },
                h("img", {
                  src: `${base}${fig.file}`,
                  alt: formatFigureAlt(lang, idx + 1, detail.id),
                  loading: "lazy",
                  decoding: "async",
                }),
              ),
            ),
          ),
        )
      : null;

  const projLink = externalLink(detail.urls.project, m.session.projectLink, "btn");
  const docLink = externalLink(detail.urls.doc, m.session.docLink, "btn");
  const linksSection =
    projLink || docLink
      ? h(
          "section",
          { className: "block" },
          h("h2", null, m.session.linksHeading),
          h("div", { className: "action-row" }, projLink, docLink),
        )
      : null;

  const warningsSection =
    detail.warnings.length > 0
      ? h(
          "section",
          { className: "block warning-box" },
          h("h2", null, m.session.warningsHeading),
          h("ul", { className: "warning-list" }, ...detail.warnings.map((w) => h("li", null, w))),
        )
      : null;

  const right = h(
    "article",
    { className: "page page-right" },
    criteriaSection,
    hypothesesSection,
    runSection,
    anchorsSection,
    figuresSection,
    linksSection,
    warningsSection,
    h(
      "footer",
      { className: "page-footer" },
      tocLink,
      nextLink,
      h("span", { className: "page-num" }, formatPageNumber(pages.right)),
    ),
  );

  return { left, right, pageLeft: pages.left, pageRight: pages.right };
}
