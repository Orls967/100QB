import { describe, expect, it } from "vitest";
import { CRITERIA_STATUSES, HYPOTHESIS_STATUSES } from "../src/data";
import { getMessages } from "../src/i18n";

describe("status labels", () => {
  it("provides labels for all criteria and hypothesis enums in id and en", () => {
    for (const lang of ["id", "en"] as const) {
      const m = getMessages(lang);
      for (const st of CRITERIA_STATUSES) {
        expect(m.criteriaStatus[st].trim().length).toBeGreaterThan(0);
      }
      for (const st of HYPOTHESIS_STATUSES) {
        expect(m.hypothesisStatus[st].trim().length).toBeGreaterThan(0);
      }
    }
  });
});
