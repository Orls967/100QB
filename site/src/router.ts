import type { BookId, Lang } from "./types";

export type ViewKind =
  | "shelf"
  | "cover"
  | "contents"
  | "session"
  | "index"
  | "stats"
  | "search"
  | "notfound";

export type Route =
  | { readonly kind: "root" }
  | { readonly kind: "shelf"; readonly lang: Lang }
  | { readonly kind: "cover"; readonly lang: Lang; readonly book: BookId }
  | { readonly kind: "contents"; readonly lang: Lang; readonly book: BookId }
  | {
      readonly kind: "session";
      readonly lang: Lang;
      readonly book: BookId;
      readonly day: number;
      readonly session: string;
    }
  | { readonly kind: "index"; readonly lang: Lang; readonly book: BookId }
  | { readonly kind: "stats"; readonly lang: Lang; readonly book: BookId }
  | { readonly kind: "search"; readonly lang: Lang; readonly query: string }
  | { readonly kind: "notfound"; readonly lang: Lang; readonly raw: string };

const DAY_RE = /^[1-9]\d*$/;
const SESS_RE = /^[a-z]+$/;

function isLang(v: string): v is Lang {
  return v === "id" || v === "en";
}

function isBook(v: string): v is BookId {
  return v === "quant" || v === "sim";
}

export function sessionIdFromParts(day: number, session: string): string {
  return `${String(day).padStart(3, "0")}${session.toLowerCase()}`;
}

export function parse(hash: string): Route {
  const cleaned = hash.startsWith("#") ? hash.slice(1) : hash;
  if (cleaned === "" || cleaned === "/") {
    return { kind: "root" };
  }

  const qIdx = cleaned.indexOf("?");
  const rawPath = qIdx >= 0 ? cleaned.slice(0, qIdx) : cleaned;
  const rawQuery = qIdx >= 0 ? cleaned.slice(qIdx + 1) : "";

  if (!rawPath.startsWith("/")) {
    return { kind: "notfound", lang: "id", raw: hash };
  }

  const trimmed = rawPath.length > 1 && rawPath.endsWith("/") ? rawPath.slice(0, -1) : rawPath;
  const parts = trimmed.slice(1).split("/");
  const first = parts[0] ?? "";
  if (!isLang(first)) {
    return { kind: "notfound", lang: "id", raw: hash };
  }
  const lang: Lang = first;

  if (parts.length === 1) {
    return qIdx >= 0
      ? { kind: "notfound", lang, raw: hash }
      : { kind: "shelf", lang };
  }

  const second = parts[1] ?? "";
  if (second === "search" && parts.length === 2) {
    const params = new URLSearchParams(rawQuery);
    return { kind: "search", lang, query: params.get("q") ?? "" };
  }

  if (qIdx >= 0 || !isBook(second)) {
    return { kind: "notfound", lang, raw: hash };
  }
  const book: BookId = second;

  if (parts.length === 2) {
    return { kind: "cover", lang, book };
  }

  const third = parts[2] ?? "";
  if (parts.length === 3) {
    if (third === "contents") return { kind: "contents", lang, book };
    if (third === "index") return { kind: "index", lang, book };
    if (third === "stats") return { kind: "stats", lang, book };
    return { kind: "notfound", lang, raw: hash };
  }

  if (parts.length === 4) {
    const fourth = parts[3] ?? "";
    if (DAY_RE.test(third) && SESS_RE.test(fourth)) {
      return {
        kind: "session",
        lang,
        book,
        day: Number(third),
        session: fourth,
      };
    }
  }

  return { kind: "notfound", lang, raw: hash };
}

export function format(route: Route): string {
  switch (route.kind) {
    case "root":
      return "#/";
    case "shelf":
      return `#/${route.lang}`;
    case "cover":
      return `#/${route.lang}/${route.book}`;
    case "contents":
      return `#/${route.lang}/${route.book}/contents`;
    case "session":
      return `#/${route.lang}/${route.book}/${route.day}/${route.session}`;
    case "index":
      return `#/${route.lang}/${route.book}/index`;
    case "stats":
      return `#/${route.lang}/${route.book}/stats`;
    case "search": {
      const q = route.query.trim();
      return q
        ? `#/${route.lang}/search?q=${encodeURIComponent(q)}`
        : `#/${route.lang}/search`;
    }
    case "notfound":
      return `#/${route.lang}`;
  }
}

export function withLang(route: Route, lang: Lang): Route {
  if (route.kind === "root") return { kind: "shelf", lang };
  if (route.kind === "notfound") return { kind: "shelf", lang };
  return { ...route, lang };
}
