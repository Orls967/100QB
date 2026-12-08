import { describe, expect, it } from "vitest";
import { enMessages } from "../src/i18n/en";
import { idMessages } from "../src/i18n/id";

const FORBIDDEN = [
  "menarik", "menakjubkan", "revolusioner", "canggih", "inovatif", "komprehensif",
  "holistik", "sinergi", "memanfaatkan kekuatan", "dunia yang terus berubah",
  "fascinating", "cutting-edge", "revolutionary", "innovative", "comprehensive",
  "holistic", "synergy", "leverage", "delve", "tapestry", "landscape",
  "in today's world", "seamless", "powerful", "robust",
];
const EMOJI_RE = /[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}\uFE0F]/u;

function flatten(obj: unknown, prefix = ""): Record<string, string> {
  const out: Record<string, string> = {};
  if (typeof obj !== "object" || obj === null) return out;
  for (const [k, v] of Object.entries(obj)) {
    const key = prefix ? `${prefix}.${k}` : k;
    if (typeof v === "string") {
      out[key] = v;
    } else {
      Object.assign(out, flatten(v, key));
    }
  }
  return out;
}

describe("i18n", () => {
  it("keeps identical recursive keys and non-empty strings across id and en", () => {
    const idFlat = flatten(idMessages);
    const enFlat = flatten(enMessages);
    expect(Object.keys(idFlat).sort()).toEqual(Object.keys(enFlat).sort());
    for (const val of [...Object.values(idFlat), ...Object.values(enFlat)]) {
      expect(val.trim().length).toBeGreaterThan(0);
    }
  });

  it("contains no forbidden words, exclamation marks, or emojis", () => {
    const all = [
      ...Object.values(flatten(idMessages)),
      ...Object.values(flatten(enMessages)),
    ];
    for (const val of all) {
      expect(val).not.toContain("!");
      expect(EMOJI_RE.test(val)).toBe(false);
      for (const word of FORBIDDEN) {
        expect(new RegExp(`\\b${word}\\b`, "i").test(val)).toBe(false);
      }
    }
  });
});
