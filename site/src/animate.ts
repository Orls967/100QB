import { h } from "./dom";
import type { TransitionPlan } from "./motion";
import type { BookId } from "./types";

export interface AnimateElements {
  readonly main: HTMLElement;
  readonly topbar: HTMLElement;
  readonly fromBook: BookId | null;
  readonly toBook: BookId | null;
  readonly intermediatePages?: readonly number[];
  readonly onComplete: () => void;
}

export interface ActiveAnimation {
  finish(): void;
}

const EASE_FLIP = "cubic-bezier(.2,.7,.2,1)";
const EASE_BOOK = "cubic-bezier(.2,.8,.2,1)";

function cloneElement(el: Element): HTMLElement {
  const cloned = el.cloneNode(true);
  if (cloned instanceof HTMLElement) {
    cloned.removeAttribute("id");
    for (const node of cloned.querySelectorAll("[id]")) {
      node.removeAttribute("id");
    }
    return cloned;
  }
  return h("div", null);
}

function formatLeafNum(page: number): string {
  return `— ${String(page).padStart(3, "0")} —`;
}

export function runTransition(
  plan: TransitionPlan,
  elements: AnimateElements,
  swap: () => void,
): ActiveAnimation {
  const { main, topbar, fromBook, toBook, intermediatePages, onComplete } = elements;
  const temps: HTMLElement[] = [];
  const anims: Animation[] = [];
  const timers: number[] = [];
  const restoreFns: Array<() => void> = [];
  let swapped = false;
  let done = false;

  function doSwap(): void {
    if (!swapped) {
      swapped = true;
      swap();
    }
  }

  function addTemp(parent: Element, el: HTMLElement): HTMLElement {
    temps.push(el);
    parent.appendChild(el);
    return el;
  }

  function setWillChange(el: HTMLElement, value: string): void {
    el.style.willChange = value;
    restoreFns.push(() => {
      el.style.willChange = "";
    });
  }

  function trackAnim(el: HTMLElement, keyframes: Keyframe[], options: KeyframeAnimationOptions): Animation | null {
    if (typeof el.animate !== "function") return null;
    const anim = el.animate(keyframes, options);
    anims.push(anim);
    return anim;
  }

  function schedule(fn: () => void, ms: number): void {
    const id = window.setTimeout(fn, ms);
    timers.push(id);
  }

  function finish(): void {
    if (done) return;
    done = true;
    for (const id of timers) window.clearTimeout(id);
    for (const a of anims) {
      try {
        a.cancel();
      } catch {
        // Ignore already-finished animations.
      }
    }
    doSwap();
    for (const el of temps) el.remove();
    // Guard against any stray temporary animation nodes.
    for (const stray of main.querySelectorAll(".leaf, .fan-leaf, .anim-ghost, .slide-ghost")) {
      stray.remove();
    }
    topbar.classList.remove("topbar-glitch");
    for (const restore of restoreFns) restore();
    onComplete();
  }

  function runFade(durationMs: number): void {
    const half = Math.max(40, Math.round(durationMs / 2));
    setWillChange(main, "opacity");
    const out = trackAnim(main, [{ opacity: 1 }, { opacity: 0 }], {
      duration: half,
      easing: "ease-out",
      fill: "forwards",
    });
    const afterOut = (): void => {
      if (done) return;
      doSwap();
      const inn = trackAnim(main, [{ opacity: 0 }, { opacity: 1 }], {
        duration: half,
        easing: "ease-in",
        fill: "none",
      });
      if (inn) {
        inn.onfinish = () => finish();
      } else {
        finish();
      }
    };
    if (out) {
      out.onfinish = afterOut;
    } else {
      schedule(afterOut, half);
    }
  }

  function runFlipOrFan(forward: boolean, durationMs: number, leaves: number): void {
    const spreadBefore = main.querySelector(".spread");
    const oldPage = spreadBefore?.querySelector(forward ? ".page-right" : ".page-left");
    if (!(spreadBefore instanceof HTMLElement) || !(oldPage instanceof HTMLElement)) {
      runFade(150);
      return;
    }

    const oldClone = cloneElement(oldPage);
    doSwap();

    const spread = main.querySelector(".spread");
    const newRevealed = spread?.querySelector(forward ? ".page-left" : ".page-right");
    if (!(spread instanceof HTMLElement) || !(newRevealed instanceof HTMLElement)) {
      finish();
      return;
    }

    const newClone = cloneElement(newRevealed);
    newRevealed.style.visibility = "hidden";
    restoreFns.push(() => {
      newRevealed.style.visibility = "";
    });

    const totalLeaves = Math.max(1, leaves);
    const staggerMs = totalLeaves > 1 ? 75 : 0;
    const leafDuration = Math.max(260, durationMs - staggerMs * (totalLeaves - 1));
    const endAngle = forward ? -180 : 180;
    const sideClass = forward ? "leaf-right" : "leaf-left";

    // Blank themed intermediate leaves for multi-page fan jumps.
    for (let i = 0; i < totalLeaves - 1; i += 1) {
      const pageNum = intermediatePages?.[i];
      const frontLabel = pageNum !== undefined ? formatLeafNum(pageNum) : "";
      const backLabel = pageNum !== undefined ? formatLeafNum(pageNum + (forward ? 1 : -1)) : "";
      const fanLeaf = h(
        "div",
        { className: `fan-leaf ${sideClass}`, aria: { hidden: "true" } },
        h("div", { className: "leaf-face leaf-front fan-paper" }, h("span", { className: "fan-num" }, frontLabel)),
        h("div", { className: "leaf-face leaf-back fan-paper" }, h("span", { className: "fan-num" }, backLabel)),
      );
      addTemp(spread, fanLeaf);
      setWillChange(fanLeaf, "transform");
      trackAnim(
        fanLeaf,
        [{ transform: "rotateY(0deg)" }, { transform: `rotateY(${endAngle}deg)` }],
        {
          duration: leafDuration,
          delay: i * staggerMs,
          easing: EASE_FLIP,
          fill: "forwards",
        },
      );
    }

    const frontShade = h("div", { className: "leaf-shade", aria: { hidden: "true" } });
    const backShade = h("div", { className: "leaf-shade", aria: { hidden: "true" } });
    const leaf = h(
      "div",
      { className: `leaf ${sideClass}`, aria: { hidden: "true" } },
      h("div", { className: "leaf-face leaf-front" }, oldClone, frontShade),
      h("div", { className: "leaf-face leaf-back" }, newClone, backShade),
    );
    addTemp(spread, leaf);
    setWillChange(leaf, "transform");

    const finalDelay = (totalLeaves - 1) * staggerMs;
    const shadeFrames: Keyframe[] = [{ opacity: 0 }, { opacity: 0.42, offset: 0.5 }, { opacity: 0 }];
    trackAnim(frontShade, shadeFrames, { duration: leafDuration, delay: finalDelay, easing: EASE_FLIP });
    trackAnim(backShade, shadeFrames, { duration: leafDuration, delay: finalDelay, easing: EASE_FLIP });

    const turn = trackAnim(
      leaf,
      [{ transform: "rotateY(0deg)" }, { transform: `rotateY(${endAngle}deg)` }],
      {
        duration: leafDuration,
        delay: finalDelay,
        easing: EASE_FLIP,
        fill: "forwards",
      },
    );
    if (turn) {
      turn.onfinish = () => finish();
    } else {
      schedule(finish, durationMs);
    }
  }

  function runSlide(forward: boolean, durationMs: number): void {
    const spreadBefore = main.querySelector(".spread");
    if (!(spreadBefore instanceof HTMLElement)) {
      runFade(150);
      return;
    }
    const ghost = cloneElement(spreadBefore);
    ghost.className = "slide-ghost";
    ghost.setAttribute("aria-hidden", "true");
    doSwap();

    const bookEl = main.querySelector(".book");
    const newSpread = main.querySelector(".spread");
    if (!(bookEl instanceof HTMLElement) || !(newSpread instanceof HTMLElement)) {
      finish();
      return;
    }

    addTemp(bookEl, ghost);
    setWillChange(ghost, "transform, opacity");
    setWillChange(newSpread, "transform, opacity");

    const outX = forward ? "-100%" : "100%";
    const inX = forward ? "100%" : "-100%";
    trackAnim(
      ghost,
      [{ transform: "translateX(0)", opacity: 1 }, { transform: `translateX(${outX})`, opacity: 0.4 }],
      { duration: durationMs, easing: EASE_FLIP, fill: "forwards" },
    );
    const enter = trackAnim(
      newSpread,
      [{ transform: `translateX(${inX})`, opacity: 0.6 }, { transform: "translateX(0)", opacity: 1 }],
      { duration: durationMs, easing: EASE_FLIP, fill: "none" },
    );
    if (enter) {
      enter.onfinish = () => finish();
    } else {
      schedule(finish, durationMs);
    }
  }

  function runOpenBook(durationMs: number): void {
    const card = toBook ? main.querySelector(`.shelf-book[data-book="${toBook}"]`) : null;
    const firstRect = card instanceof HTMLElement ? card.getBoundingClientRect() : null;
    if (!firstRect || firstRect.width === 0 || firstRect.height === 0) {
      runFade(150);
      return;
    }

    doSwap();
    const bookEl = main.querySelector(".book");
    if (!(bookEl instanceof HTMLElement)) {
      finish();
      return;
    }

    const lastRect = bookEl.getBoundingClientRect();
    if (lastRect.width === 0 || lastRect.height === 0) {
      finish();
      return;
    }

    const dx = firstRect.left + firstRect.width / 2 - (lastRect.left + lastRect.width / 2);
    const dy = firstRect.top + firstRect.height / 2 - (lastRect.top + lastRect.height / 2);
    const sx = Math.max(0.15, firstRect.width / lastRect.width);
    const sy = Math.max(0.15, firstRect.height / lastRect.height);

    setWillChange(bookEl, "transform, opacity");
    const bookAnim = trackAnim(
      bookEl,
      [
        { transform: `translate(${dx}px, ${dy}px) scale(${sx}, ${sy})`, opacity: 0.75 },
        { transform: "translate(0, 0) scale(1, 1)", opacity: 1 },
      ],
      { duration: durationMs, easing: EASE_BOOK, fill: "none" },
    );

    const leftPage = bookEl.querySelector(".page-left");
    if (leftPage instanceof HTMLElement) {
      setWillChange(leftPage, "transform");
      const openDelay = Math.round(durationMs * 0.4);
      trackAnim(
        leftPage,
        [{ transform: "rotateY(90deg)" }, { transform: "rotateY(0deg)" }],
        {
          duration: durationMs - openDelay,
          delay: openDelay,
          easing: EASE_FLIP,
          fill: "backwards",
        },
      );
    }

    if (bookAnim) {
      bookAnim.onfinish = () => finish();
    } else {
      schedule(finish, durationMs);
    }
  }

  function runCloseBook(durationMs: number): void {
    const oldBookEl = main.querySelector(".book");
    const firstRect = oldBookEl instanceof HTMLElement ? oldBookEl.getBoundingClientRect() : null;
    if (!(oldBookEl instanceof HTMLElement) || !firstRect || firstRect.width === 0) {
      runFade(150);
      return;
    }

    const ghost = cloneElement(oldBookEl);
    ghost.className = "book anim-ghost";
    ghost.setAttribute("aria-hidden", "true");
    doSwap();

    const targetCard = fromBook ? main.querySelector(`.shelf-book[data-book="${fromBook}"]`) : null;
    const lastRect = targetCard instanceof HTMLElement ? targetCard.getBoundingClientRect() : null;
    if (!(targetCard instanceof HTMLElement) || !lastRect || lastRect.width === 0) {
      finish();
      return;
    }

    targetCard.style.visibility = "hidden";
    restoreFns.push(() => {
      targetCard.style.visibility = "";
    });

    const mainRect = main.getBoundingClientRect();
    ghost.style.position = "absolute";
    ghost.style.left = `${firstRect.left - mainRect.left}px`;
    ghost.style.top = `${firstRect.top - mainRect.top}px`;
    ghost.style.width = `${firstRect.width}px`;
    ghost.style.height = `${firstRect.height}px`;
    ghost.style.margin = "0";
    addTemp(main, ghost);

    const dx = lastRect.left + lastRect.width / 2 - (firstRect.left + firstRect.width / 2);
    const dy = lastRect.top + lastRect.height / 2 - (firstRect.top + firstRect.height / 2);
    const sx = Math.max(0.15, lastRect.width / firstRect.width);
    const sy = Math.max(0.15, lastRect.height / firstRect.height);

    const closePageMs = Math.round(durationMs * 0.4);
    const ghostLeft = ghost.querySelector(".page-left");
    if (ghostLeft instanceof HTMLElement) {
      setWillChange(ghostLeft, "transform");
      trackAnim(
        ghostLeft,
        [{ transform: "rotateY(0deg)" }, { transform: "rotateY(90deg)" }],
        { duration: closePageMs, easing: EASE_FLIP, fill: "forwards" },
      );
    }

    setWillChange(ghost, "transform, opacity");
    const shrink = trackAnim(
      ghost,
      [
        { transform: "translate(0, 0) scale(1, 1)", opacity: 1 },
        { transform: `translate(${dx}px, ${dy}px) scale(${sx}, ${sy})`, opacity: 0.7 },
      ],
      {
        duration: durationMs - closePageMs,
        delay: closePageMs,
        easing: EASE_BOOK,
        fill: "forwards",
      },
    );
    if (shrink) {
      shrink.onfinish = () => finish();
    } else {
      schedule(finish, durationMs);
    }
  }

  function runSwapBook(durationMs: number): void {
    const oldBookEl = main.querySelector(".book");
    const firstRect = oldBookEl instanceof HTMLElement ? oldBookEl.getBoundingClientRect() : null;
    if (!(oldBookEl instanceof HTMLElement) || !firstRect || firstRect.width === 0) {
      runFade(150);
      return;
    }

    const ghost = cloneElement(oldBookEl);
    ghost.className = "book anim-ghost";
    ghost.setAttribute("aria-hidden", "true");
    const mainRect = main.getBoundingClientRect();
    ghost.style.position = "absolute";
    ghost.style.left = `${firstRect.left - mainRect.left}px`;
    ghost.style.top = `${firstRect.top - mainRect.top}px`;
    ghost.style.width = `${firstRect.width}px`;
    ghost.style.height = `${firstRect.height}px`;
    ghost.style.margin = "0";

    doSwap();
    const newBookEl = main.querySelector(".book");
    if (!(newBookEl instanceof HTMLElement)) {
      finish();
      return;
    }

    addTemp(main, ghost);
    const phaseClose = Math.round(durationMs * 0.44);
    const phaseGap = Math.round(durationMs * 0.12);
    const phaseOpen = durationMs - phaseClose - phaseGap;

    newBookEl.style.opacity = "0";
    restoreFns.push(() => {
      newBookEl.style.opacity = "";
    });

    const ghostLeft = ghost.querySelector(".page-left");
    if (ghostLeft instanceof HTMLElement) {
      setWillChange(ghostLeft, "transform");
      trackAnim(
        ghostLeft,
        [{ transform: "rotateY(0deg)" }, { transform: "rotateY(90deg)" }],
        { duration: Math.round(phaseClose * 0.65), easing: EASE_FLIP, fill: "forwards" },
      );
    }
    setWillChange(ghost, "transform, opacity");
    trackAnim(
      ghost,
      [
        { transform: "translateY(0) scale(1)", opacity: 1 },
        { transform: "translateY(-18px) scale(0.84)", opacity: 0 },
      ],
      { duration: phaseClose, easing: EASE_BOOK, fill: "forwards" },
    );

    schedule(() => {
      if (done) return;
      topbar.classList.add("topbar-glitch");
      schedule(() => topbar.classList.remove("topbar-glitch"), phaseGap + 80);
    }, phaseClose - 30);

    setWillChange(newBookEl, "transform, opacity");
    const openAnim = trackAnim(
      newBookEl,
      [
        { transform: "translateY(18px) scale(0.84)", opacity: 0 },
        { transform: "translateY(0) scale(1)", opacity: 1 },
      ],
      {
        duration: phaseOpen,
        delay: phaseClose + phaseGap,
        easing: EASE_BOOK,
        fill: "forwards",
      },
    );

    const newLeft = newBookEl.querySelector(".page-left");
    if (newLeft instanceof HTMLElement) {
      setWillChange(newLeft, "transform");
      trackAnim(
        newLeft,
        [{ transform: "rotateY(90deg)" }, { transform: "rotateY(0deg)" }],
        {
          duration: Math.round(phaseOpen * 0.75),
          delay: phaseClose + phaseGap + Math.round(phaseOpen * 0.25),
          easing: EASE_FLIP,
          fill: "backwards",
        },
      );
    }

    if (openAnim) {
      openAnim.onfinish = () => finish();
    } else {
      schedule(finish, durationMs);
    }
  }

  switch (plan.kind) {
    case "none":
      doSwap();
      finish();
      break;
    case "fade":
      runFade(plan.durationMs);
      break;
    case "flip-forward":
    case "fan-forward":
      runFlipOrFan(true, plan.durationMs, plan.leaves);
      break;
    case "flip-back":
    case "fan-back":
      runFlipOrFan(false, plan.durationMs, plan.leaves);
      break;
    case "slide-forward":
      runSlide(true, plan.durationMs);
      break;
    case "slide-back":
      runSlide(false, plan.durationMs);
      break;
    case "open-book":
      runOpenBook(plan.durationMs);
      break;
    case "close-book":
      runCloseBook(plan.durationMs);
      break;
    case "swap-book":
      runSwapBook(plan.durationMs);
      break;
  }

  return { finish };
}
