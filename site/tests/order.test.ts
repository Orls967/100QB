import { describe, expect, it } from "vitest";
import { buildBookOrder } from "../src/order";
import type { DayGroup } from "../src/types";

describe("order", () => {
  it("handles book edges and assigns unique consecutive page numbers", () => {
    const days: DayGroup[] = [
      {
        day: 2,
        sessions: [
          {
            id: "002b",
            day: 2,
            session: "b",
            readme_no: 3,
            name: "Beta",
            title: { id: "Beta", en: "Beta" },
            language: "go",
            date: "2026-11-20",
            complete: true,
          },
          {
            id: "002a",
            day: 2,
            session: "a",
            readme_no: 2,
            name: "Alpha2",
            title: { id: "Alpha2", en: "Alpha2" },
            language: "rust",
            date: "2026-11-20",
            complete: true,
          },
        ],
      },
      {
        day: 1,
        sessions: [
          {
            id: "001a",
            day: 1,
            session: "a",
            readme_no: 1,
            name: "First",
            title: { id: "First", en: "First" },
            language: "python",
            date: "2026-11-19",
            complete: false,
          },
        ],
      },
    ];

    const order = buildBookOrder(days);
    expect(order.sessions.map((s) => s.id)).toEqual(["001a", "002a", "002b"]);
    expect(order.prevNextSession("001a").prev).toBeNull();
    expect(order.prevNextSession("001a").next?.id).toBe("002a");
    expect(order.prevNextSession("002b").prev?.id).toBe("002a");
    expect(order.prevNextSession("002b").next).toBeNull();

    const allPages = [
      order.cover.left,
      order.cover.right,
      order.contents.left,
      order.contents.right,
      ...order.sessions.flatMap((s) => {
        const p = order.pageOfSession(s.id);
        return p ? [p.left, p.right] : [];
      }),
      order.index.left,
      order.index.right,
      order.stats.left,
      order.stats.right,
    ];
    expect(new Set(allPages).size).toBe(allPages.length);
    expect(allPages).toEqual(Array.from({ length: allPages.length }, (_, i) => i + 1));
  });
});
