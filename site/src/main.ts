import "./styles/theme.css";
import "./styles/layout.css";

import { createDataStore, type DataStore } from "./data";
import { h } from "./dom";
import { bookTitle, getMessages, pickTitle } from "./i18n";
import { attachInput } from "./input";
import { buildBookOrder, type BookOrder } from "./order";
import { format, parse, sessionIdFromParts, withLang, type Route } from "./router";
import type { BookId, BookIndex, Lang } from "./types";
import { renderCover, type SpreadResult } from "./views/cover";
import { renderGlossary } from "./views/glossary";
import { renderNotFound } from "./views/notfound";
import { renderSearch } from "./views/search";
import { renderSession } from "./views/session";
import { renderShelf } from "./views/shelf";
import { renderStats } from "./views/stats";
import { renderToc } from "./views/toc";

const LANG_STORAGE_KEY = "qb100_archive_lang";
const FADE_MS = 150;

function readSavedLang(): Lang {
  try {
    const v = window.localStorage.getItem(LANG_STORAGE_KEY);
    return v === "en" ? "en" : "id";
  } catch {
    return "id";
  }
}

function saveLang(lang: Lang): void {
  try {
    window.localStorage.setItem(LANG_STORAGE_KEY, lang);
  } catch {
    // Storage may be unavailable in private browsing modes.
  }
}

function prefersReducedMotion(): boolean {
  return window.matchMedia?.("(prefers-reduced-motion: reduce)").matches ?? false;
}

function isBookRoute(route: Route): route is Extract<
  Route,
  { readonly book: BookId }
> {
  return (
    route.kind === "cover" ||
    route.kind === "contents" ||
    route.kind === "session" ||
    route.kind === "index" ||
    route.kind === "stats"
  );
}

function routeLang(route: Route): Lang {
  return route.kind === "root" ? readSavedLang() : route.lang;
}

function pageTitle(route: Route, sessionTitle?: string): string {
  const lang = routeLang(route);
  const m = getMessages(lang);
  switch (route.kind) {
    case "root":
    case "shelf":
      return m.siteTitle;
    case "cover":
      return `${bookTitle(lang, route.book)} · ${m.siteTitle}`;
    case "contents":
      return `${m.toc.heading} · ${bookTitle(lang, route.book)}`;
    case "session":
      return `${sessionTitle ?? sessionIdFromParts(route.day, route.session)} · ${bookTitle(lang, route.book)}`;
    case "index":
      return `${m.glossary.heading} · ${bookTitle(lang, route.book)}`;
    case "stats":
      return `${m.stats.heading} · ${bookTitle(lang, route.book)}`;
    case "search":
      return `${m.search.heading} · ${m.siteTitle}`;
    case "notfound":
      return `${m.notfound.heading} · ${m.siteTitle}`;
  }
}

async function boot(): Promise<void> {
  const baseUrl = import.meta.env.BASE_URL;
  const store: DataStore = createDataStore(baseUrl);

  const skipLink = h("a", { className: "skip-link", href: "#main" }, getMessages("id").skipToContent);
  const topbar = h("header", { className: "topbar" });
  const main = h("main", { id: "main", tabIndex: -1 });
  document.body.replaceChildren(skipLink, topbar, main);

  let index: BookIndex | null = null;
  const orders: Record<BookId, BookOrder> = {
    quant: buildBookOrder([]),
    sim: buildBookOrder([]),
  };
  const sessionBookMap = new Map<string, BookId>();

  let currentRoute: Route = parse(window.location.hash);
  let renderSeq = 0;

  function renderTopbar(route: Route): void {
    const lang = routeLang(route);
    const m = getMessages(lang);
    skipLink.textContent = m.skipToContent;

    const otherLang: Lang = lang === "id" ? "en" : "id";
    const langRoute = withLang(route, otherLang);
    const shelfRoute: Route = { kind: "shelf", lang };
    const searchRoute: Route = { kind: "search", lang, query: "" };

    const navLinks: HTMLElement[] = [
      h(
        "a",
        {
          className: "topbar-brand",
          href: format(shelfRoute),
          onClick: (ev) => {
            ev.preventDefault();
            navigate(shelfRoute);
          },
        },
        m.siteTitle,
      ),
    ];

    if (isBookRoute(route)) {
      const otherBook: BookId = route.book === "quant" ? "sim" : "quant";
      const switchRoute: Route = { kind: "cover", lang, book: otherBook };
      const bookLinks: { route: Route; label: string; active: boolean }[] = [
        { route: { kind: "contents", lang, book: route.book }, label: m.nav.contents, active: route.kind === "contents" },
        { route: { kind: "index", lang, book: route.book }, label: m.nav.index, active: route.kind === "index" },
        { route: { kind: "stats", lang, book: route.book }, label: m.nav.stats, active: route.kind === "stats" },
      ];
      navLinks.push(
        h(
          "nav",
          { className: "topbar-nav", aria: { label: bookTitle(lang, route.book) } },
          ...bookLinks.map((item) =>
            h(
              "a",
              {
                className: item.active ? "topbar-link is-active" : "topbar-link",
                href: format(item.route),
                onClick: (ev) => {
                  ev.preventDefault();
                  navigate(item.route);
                },
              },
              item.label,
            ),
          ),
          h(
            "a",
            {
              className: "topbar-link",
              href: format(switchRoute),
              onClick: (ev) => {
                ev.preventDefault();
                navigate(switchRoute);
              },
            },
            `${m.nav.switchBook}: ${otherBook === "quant" ? m.books.quantShort : m.books.simShort}`,
          ),
        ),
      );
    }

    const controls = h(
      "div",
      { className: "topbar-controls" },
      h(
        "a",
        {
          className: "btn btn-sm",
          href: format(searchRoute),
          onClick: (ev) => {
            ev.preventDefault();
            navigate(searchRoute);
          },
        },
        m.nav.search,
      ),
      h(
        "a",
        {
          className: "btn btn-sm",
          href: format(langRoute),
          aria: { label: otherLang.toUpperCase() },
          onClick: (ev) => {
            ev.preventDefault();
            navigate(langRoute);
          },
        },
        otherLang.toUpperCase(),
      ),
    );

    topbar.replaceChildren(...navLinks, controls);
  }

  function ensureBookContainer(book: BookId): HTMLElement {
    const existingBook = main.firstElementChild;
    if (existingBook instanceof HTMLElement && existingBook.classList.contains("book")) {
      existingBook.dataset["book"] = book;
      const existingSpread = existingBook.querySelector(".spread");
      if (existingSpread instanceof HTMLElement) {
        return existingSpread;
      }
    }
    const spread = h("div", { className: "spread" });
    const bookEl = h("div", { className: "book", dataset: { book } }, spread);
    main.replaceChildren(bookEl);
    return spread;
  }

  function applySpread(book: BookId, spreadData: SpreadResult): void {
    const spread = ensureBookContainer(book);
    spread.dataset["pageLeft"] = String(spreadData.pageLeft);
    spread.dataset["pageRight"] = String(spreadData.pageRight);
    spread.replaceChildren(spreadData.left, spreadData.right);
  }

  function focusHeading(): void {
    const heading = main.querySelector("h1");
    if (heading instanceof HTMLElement) {
      heading.focus({ preventScroll: false });
    }
  }

  // Tahap 3 replaces this hook to animate page turns and book switches.
  function transition(_from: Route, _to: Route, swap: () => void): void {
    if (prefersReducedMotion()) {
      swap();
      focusHeading();
      return;
    }
    main.classList.add("is-fading");
    window.setTimeout(() => {
      swap();
      main.classList.remove("is-fading");
      focusHeading();
    }, FADE_MS);
  }

  function resolveRoute(raw: Route): Route {
    if (raw.kind === "root") {
      return { kind: "shelf", lang: readSavedLang() };
    }
    if (raw.kind === "session" && index) {
      const sid = sessionIdFromParts(raw.day, raw.session);
      const actualBook = sessionBookMap.get(sid);
      if (!actualBook) {
        return { kind: "notfound", lang: raw.lang, raw: format(raw) };
      }
      if (actualBook !== raw.book) {
        return { ...raw, book: actualBook };
      }
    }
    return raw;
  }

  function syncUrl(route: Route, replace = false): void {
    if (route.kind === "notfound") return;
    const targetHash = format(route);
    if (window.location.hash === targetHash) return;
    if (replace) {
      window.history.replaceState(null, "", targetHash);
    } else {
      window.history.pushState(null, "", targetHash);
    }
  }

  function renderRoute(to: Route, from: Route): void {
    const seq = ++renderSeq;
    const lang = routeLang(to);
    saveLang(lang);
    document.documentElement.lang = lang;
    document.body.dataset["book"] = isBookRoute(to) ? to.book : "none";
    document.body.dataset["view"] = to.kind === "root" ? "shelf" : to.kind;
    renderTopbar(to);

    if (!index) {
      document.title = pageTitle(to);
      transition(from, to, () => {
        main.replaceChildren(renderNotFound(lang, navigate, true));
      });
      return;
    }

    const loadedIndex = index;

    if (to.kind === "shelf" || to.kind === "root") {
      document.title = pageTitle(to);
      transition(from, to, () => {
        main.replaceChildren(renderShelf(loadedIndex, lang, { onNavigate: navigate }));
      });
      return;
    }

    if (to.kind === "notfound") {
      document.title = pageTitle(to);
      transition(from, to, () => {
        main.replaceChildren(renderNotFound(lang, navigate));
      });
      return;
    }

    if (to.kind === "search") {
      document.title = pageTitle(to);
      const renderNow = (): void => {
        const view = renderSearch(loadedIndex, lang, to.query, {
          onNavigate: navigate,
          onReplaceQuery: (q) => {
            const nextRoute: Route = { kind: "search", lang, query: q };
            currentRoute = nextRoute;
            syncUrl(nextRoute, true);
          },
          conceptCodes: store.getCachedConceptCodes(),
        });
        main.replaceChildren(view);
      };
      transition(from, to, renderNow);
      if (/^[sq]\d{2}$/i.test(to.query.trim()) && store.getCachedConceptCodes().size < loadedIndex.counts.total) {
        void Promise.all([store.loadBookSessions("quant"), store.loadBookSessions("sim")]).then(() => {
          if (seq === renderSeq && currentRoute.kind === "search") {
            renderNow();
          }
        });
      }
      return;
    }

    if (to.kind === "cover") {
      document.title = pageTitle(to);
      const spread = renderCover(to.book, lang, orders[to.book], navigate);
      transition(from, to, () => applySpread(to.book, spread));
      return;
    }

    if (to.kind === "contents") {
      document.title = pageTitle(to);
      const spread = renderToc(to.book, lang, loadedIndex.books[to.book].days, orders[to.book], navigate);
      transition(from, to, () => applySpread(to.book, spread));
      return;
    }

    if (to.kind === "index") {
      document.title = pageTitle(to);
      const spread = renderGlossary(to.book, lang, loadedIndex.glossary, orders[to.book], navigate);
      transition(from, to, () => applySpread(to.book, spread));
      return;
    }

    if (to.kind === "stats") {
      document.title = pageTitle(to);
      const initialSpread = renderStats(to.book, lang, orders[to.book], null);
      transition(from, to, () => applySpread(to.book, initialSpread));
      void store.loadBookSessions(to.book, 8).then(
        (details) => {
          if (seq !== renderSeq) return;
          applySpread(to.book, renderStats(to.book, lang, orders[to.book], details));
        },
        () => {
          if (seq !== renderSeq) return;
          main.replaceChildren(renderNotFound(lang, navigate, true));
        },
      );
      return;
    }

    if (to.kind === "session") {
      const sid = sessionIdFromParts(to.day, to.session);
      void store.loadSession(sid).then(
        (detail) => {
          if (seq !== renderSeq) return;
          document.title = pageTitle(to, `${detail.name}: ${pickTitle(lang, detail.title)}`);
          const spread = renderSession(detail, lang, orders[to.book], baseUrl, navigate);
          transition(from, to, () => applySpread(to.book, spread));
        },
        () => {
          if (seq !== renderSeq) return;
          const nf: Route = { kind: "notfound", lang, raw: format(to) };
          document.body.dataset["book"] = "none";
          document.body.dataset["view"] = "notfound";
          document.title = pageTitle(nf);
          transition(from, nf, () => {
            main.replaceChildren(renderNotFound(lang, navigate));
          });
        },
      );
    }
  }

  function navigate(to: Route, replace = false): void {
    const resolved = resolveRoute(to);
    const prev = currentRoute;
    currentRoute = resolved;
    const redirected =
      resolved.kind !== to.kind ||
      (resolved.kind === "session" && to.kind === "session" && resolved.book !== to.book);
    syncUrl(resolved, replace || redirected);
    renderRoute(resolved, prev);
  }

  function stepRoute(direction: -1 | 1): void {
    const r = currentRoute;
    if (r.kind === "session") {
      const sid = sessionIdFromParts(r.day, r.session);
      const { prev, next } = orders[r.book].prevNextSession(sid);
      const target = direction < 0 ? prev : next;
      if (target) {
        navigate({ kind: "session", lang: r.lang, book: r.book, day: target.day, session: target.session });
      }
      return;
    }
    if (r.kind === "cover" && direction > 0) {
      navigate({ kind: "contents", lang: r.lang, book: r.book });
      return;
    }
    if (r.kind === "contents") {
      if (direction < 0) {
        navigate({ kind: "cover", lang: r.lang, book: r.book });
      } else {
        const first = orders[r.book].sessions[0];
        if (first) {
          navigate({ kind: "session", lang: r.lang, book: r.book, day: first.day, session: first.session });
        } else {
          navigate({ kind: "index", lang: r.lang, book: r.book });
        }
      }
      return;
    }
    if (r.kind === "index") {
      if (direction < 0) {
        const sessions = orders[r.book].sessions;
        const last = sessions[sessions.length - 1];
        if (last) {
          navigate({ kind: "session", lang: r.lang, book: r.book, day: last.day, session: last.session });
        } else {
          navigate({ kind: "contents", lang: r.lang, book: r.book });
        }
      } else {
        navigate({ kind: "stats", lang: r.lang, book: r.book });
      }
      return;
    }
    if (r.kind === "stats" && direction < 0) {
      navigate({ kind: "index", lang: r.lang, book: r.book });
    }
  }

  attachInput(main, {
    onPrev: () => stepRoute(-1),
    onNext: () => stepRoute(1),
    onEscape: () => {
      const r = currentRoute;
      if (r.kind === "session") {
        navigate({ kind: "contents", lang: r.lang, book: r.book });
      } else if (r.kind !== "shelf" && r.kind !== "root") {
        navigate({ kind: "shelf", lang: routeLang(r) });
      }
    },
    onFocusSearch: () => {
      const existing = document.getElementById("search-page-input") ?? document.getElementById("shelf-search-input");
      if (existing instanceof HTMLInputElement) {
        existing.focus();
        return;
      }
      navigate({ kind: "search", lang: routeLang(currentRoute), query: "" });
      window.setTimeout(() => {
        const el = document.getElementById("search-page-input");
        if (el instanceof HTMLInputElement) el.focus();
      }, FADE_MS + 20);
    },
  });

  window.addEventListener("hashchange", () => {
    navigate(parse(window.location.hash), true);
  });

  try {
    index = await store.loadIndex();
    orders.quant = buildBookOrder(index.books.quant.days);
    orders.sim = buildBookOrder(index.books.sim.days);
    for (const book of ["quant", "sim"] as const) {
      for (const s of orders[book].sessions) {
        sessionBookMap.set(s.id, book);
      }
    }
  } catch {
    index = null;
  }

  navigate(parse(window.location.hash), true);
}

void boot();
