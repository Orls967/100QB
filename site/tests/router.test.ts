import { describe, expect, it } from "vitest";
import { format, parse, type Route } from "../src/router";

describe("router", () => {
  it("round-trips format and parse for every valid route kind", () => {
    const samples: Route[] = [
      { kind: "root" },
      { kind: "shelf", lang: "id" },
      { kind: "shelf", lang: "en" },
      { kind: "cover", lang: "id", book: "quant" },
      { kind: "contents", lang: "en", book: "sim" },
      { kind: "session", lang: "en", book: "sim", day: 18, session: "l" },
      { kind: "index", lang: "id", book: "quant" },
      { kind: "stats", lang: "en", book: "sim" },
      { kind: "search", lang: "id", query: "" },
      { kind: "search", lang: "en", query: "heston model" },
    ];
    for (const r of samples) {
      expect(parse(format(r))).toEqual(r);
    }
  });

  it("maps malformed or unknown hashes to notfound", () => {
    const bad = [
      "#/fr/sim",
      "#/id/other",
      "#/id/sim/unknown",
      "#/en/sim/018/l",
      "#/en/sim/18/L",
      "#/id/sim/18/l/extra",
      "#invalid",
    ];
    for (const h of bad) {
      expect(parse(h).kind).toBe("notfound");
    }
  });
});
