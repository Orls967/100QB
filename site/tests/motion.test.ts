import { describe, expect, it } from "vitest";
import { planTransition } from "../src/motion";
import type { Route } from "../src/router";

const shelf: Route = { kind: "shelf", lang: "id" };
const quantCover: Route = { kind: "cover", lang: "id", book: "quant" };
const simCover: Route = { kind: "cover", lang: "id", book: "sim" };
const simToc: Route = { kind: "contents", lang: "id", book: "sim" };
const simS1: Route = { kind: "session", lang: "id", book: "sim", day: 18, session: "k" };
const simS2: Route = { kind: "session", lang: "id", book: "sim", day: 18, session: "l" };
const simS2En: Route = { kind: "session", lang: "en", book: "sim", day: 18, session: "l" };
const searchRoute: Route = { kind: "search", lang: "id", query: "agora" };
const notFoundRoute: Route = { kind: "notfound", lang: "id", raw: "#/bad" };

describe("motion planner", () => {
  it("uses none on initial load and fade for reduced motion, search, notfound, and language switch", () => {
    expect(
      planTransition({ from: null, to: shelf, posFrom: null, posTo: null, reducedMotion: false, narrow: false }),
    ).toEqual({ kind: "none", durationMs: 0, leaves: 0 });

    expect(
      planTransition({ from: shelf, to: simCover, posFrom: null, posTo: 0, reducedMotion: true, narrow: false }),
    ).toEqual({ kind: "fade", durationMs: 150, leaves: 0 });

    expect(
      planTransition({ from: simS2, to: simS2En, posFrom: 10, posTo: 10, reducedMotion: false, narrow: false }),
    ).toEqual({ kind: "fade", durationMs: 150, leaves: 0 });

    expect(
      planTransition({ from: simS1, to: searchRoute, posFrom: 9, posTo: null, reducedMotion: false, narrow: false }),
    ).toEqual({ kind: "fade", durationMs: 150, leaves: 0 });

    expect(
      planTransition({ from: simS1, to: notFoundRoute, posFrom: 9, posTo: null, reducedMotion: false, narrow: false }),
    ).toEqual({ kind: "fade", durationMs: 150, leaves: 0 });
  });

  it("plans open-book, close-book, and swap-book transitions", () => {
    expect(
      planTransition({ from: shelf, to: simCover, posFrom: null, posTo: 0, reducedMotion: false, narrow: false }),
    ).toEqual({ kind: "open-book", durationMs: 700, leaves: 1 });

    expect(
      planTransition({ from: simToc, to: shelf, posFrom: 1, posTo: null, reducedMotion: false, narrow: false }),
    ).toEqual({ kind: "close-book", durationMs: 600, leaves: 1 });

    expect(
      planTransition({ from: quantCover, to: simCover, posFrom: 0, posTo: 0, reducedMotion: false, narrow: false }),
    ).toEqual({ kind: "swap-book", durationMs: 950, leaves: 1 });
  });

  it("plans single-page flip and multi-page fan with 5-leaf cap and 900ms ceiling on wide screens", () => {
    expect(
      planTransition({ from: simS1, to: simS2, posFrom: 5, posTo: 6, reducedMotion: false, narrow: false }),
    ).toEqual({ kind: "flip-forward", durationMs: 520, leaves: 1 });

    expect(
      planTransition({ from: simS2, to: simS1, posFrom: 6, posTo: 5, reducedMotion: false, narrow: false }),
    ).toEqual({ kind: "flip-back", durationMs: 520, leaves: 1 });

    expect(
      planTransition({ from: simToc, to: simS2, posFrom: 1, posTo: 3, reducedMotion: false, narrow: false }),
    ).toEqual({ kind: "fan-forward", durationMs: 610, leaves: 2 });

    const longJump = planTransition({ from: simS2, to: simToc, posFrom: 40, posTo: 1, reducedMotion: false, narrow: false });
    expect(longJump.kind).toBe("fan-back");
    expect(longJump.leaves).toBe(5);
    expect(longJump.durationMs).toBeLessThanOrEqual(900);
    expect(longJump.durationMs).toBe(880);
  });

  it("plans horizontal slide transitions in both directions on narrow screens", () => {
    expect(
      planTransition({ from: simS1, to: simS2, posFrom: 5, posTo: 6, reducedMotion: false, narrow: true }),
    ).toEqual({ kind: "slide-forward", durationMs: 280, leaves: 1 });

    expect(
      planTransition({ from: simS2, to: simS1, posFrom: 6, posTo: 1, reducedMotion: false, narrow: true }),
    ).toEqual({ kind: "slide-back", durationMs: 280, leaves: 1 });
  });
});
