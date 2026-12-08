import type { Route } from "./router";
import type { BookId } from "./types";

export type MotionKind =
  | "none"
  | "fade"
  | "flip-forward"
  | "flip-back"
  | "fan-forward"
  | "fan-back"
  | "slide-forward"
  | "slide-back"
  | "open-book"
  | "close-book"
  | "swap-book";

export interface TransitionPlanInput {
  readonly from: Route | null;
  readonly to: Route;
  readonly posFrom: number | null;
  readonly posTo: number | null;
  readonly reducedMotion: boolean;
  readonly narrow: boolean;
}

export interface TransitionPlan {
  readonly kind: MotionKind;
  readonly durationMs: number;
  readonly leaves: number;
}

function bookOf(route: Route): BookId | null {
  switch (route.kind) {
    case "cover":
    case "contents":
    case "session":
    case "index":
    case "stats":
      return route.book;
    default:
      return null;
  }
}

function isSamePageDifferentLang(from: Route, to: Route): boolean {
  if (from.kind !== to.kind) return false;
  if (from.kind === "root" || to.kind === "root") return false;
  if (from.lang === to.lang) return false;
  switch (from.kind) {
    case "shelf":
      return to.kind === "shelf";
    case "cover":
    case "contents":
    case "index":
    case "stats":
      return to.kind === from.kind && to.book === from.book;
    case "session":
      return (
        to.kind === "session" &&
        to.book === from.book &&
        to.day === from.day &&
        to.session === from.session
      );
    case "search":
      return to.kind === "search" && to.query === from.query;
    case "notfound":
      return to.kind === "notfound";
  }
}

export function planTransition(input: TransitionPlanInput): TransitionPlan {
  const { from, to, posFrom, posTo, reducedMotion, narrow } = input;

  if (from === null) {
    return { kind: "none", durationMs: 0, leaves: 0 };
  }

  if (reducedMotion) {
    return { kind: "fade", durationMs: 150, leaves: 0 };
  }

  if (isSamePageDifferentLang(from, to)) {
    return { kind: "fade", durationMs: 150, leaves: 0 };
  }

  if (
    from.kind === "search" ||
    to.kind === "search" ||
    from.kind === "notfound" ||
    to.kind === "notfound"
  ) {
    return { kind: "fade", durationMs: 150, leaves: 0 };
  }

  const fromBook = bookOf(from);
  const toBook = bookOf(to);

  if (from.kind === "shelf" && toBook !== null) {
    return { kind: "open-book", durationMs: 700, leaves: 1 };
  }

  if (fromBook !== null && to.kind === "shelf") {
    return { kind: "close-book", durationMs: 600, leaves: 1 };
  }

  if (fromBook !== null && toBook !== null && fromBook !== toBook) {
    return { kind: "swap-book", durationMs: 950, leaves: 1 };
  }

  if (fromBook !== null && fromBook === toBook) {
    if (posFrom === null || posTo === null || posFrom === posTo) {
      return { kind: "fade", durationMs: 150, leaves: 0 };
    }
    const forward = posTo > posFrom;
    const dist = Math.abs(posTo - posFrom);

    if (narrow) {
      return {
        kind: forward ? "slide-forward" : "slide-back",
        durationMs: 280,
        leaves: 1,
      };
    }

    if (dist === 1) {
      return {
        kind: forward ? "flip-forward" : "flip-back",
        durationMs: 520,
        leaves: 1,
      };
    }

    const leaves = Math.min(5, dist);
    const durationMs = Math.min(900, 520 + 90 * (leaves - 1));
    return {
      kind: forward ? "fan-forward" : "fan-back",
      durationMs,
      leaves,
    };
  }

  return { kind: "fade", durationMs: 150, leaves: 0 };
}
