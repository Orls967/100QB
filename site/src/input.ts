export interface InputHandlers {
  readonly onPrev: () => void;
  readonly onNext: () => void;
  readonly onEscape: () => void;
  readonly onFocusSearch: () => void;
}

const SWIPE_THRESHOLD_PX = 60;
const NARROW_MAX_PX = 899;

function isTextInput(target: EventTarget | null): boolean {
  if (!(target instanceof HTMLElement)) return false;
  const tag = target.tagName;
  return tag === "INPUT" || tag === "TEXTAREA" || target.isContentEditable;
}

function isInsideHorizontallyScrollable(target: EventTarget | null): boolean {
  let node = target instanceof Element ? target : null;
  while (node) {
    if (node.classList.contains("table-wrap") && node.scrollWidth > node.clientWidth + 1) {
      return true;
    }
    node = node.parentElement;
  }
  return false;
}

function prefersReducedMotion(): boolean {
  return window.matchMedia?.("(prefers-reduced-motion: reduce)").matches ?? false;
}

export function attachInput(root: HTMLElement, handlers: InputHandlers): () => void {
  function onKeyDown(ev: KeyboardEvent): void {
    if (ev.metaKey || ev.ctrlKey || ev.altKey) return;
    if (isTextInput(ev.target)) return;
    if (ev.key === "ArrowLeft") {
      ev.preventDefault();
      handlers.onPrev();
    } else if (ev.key === "ArrowRight") {
      ev.preventDefault();
      handlers.onNext();
    } else if (ev.key === "Escape") {
      ev.preventDefault();
      handlers.onEscape();
    } else if (ev.key === "/") {
      ev.preventDefault();
      handlers.onFocusSearch();
    }
  }

  let startX = 0;
  let startY = 0;
  let activePointer: number | null = null;
  let ignored = false;
  let dragging = false;
  let dragTarget: HTMLElement | null = null;

  function resetDrag(animateBack: boolean): void {
    const target = dragTarget;
    dragTarget = null;
    dragging = false;
    if (!target) return;
    const currentTransform = target.style.transform;
    target.style.transform = "";
    target.style.willChange = "";
    if (animateBack && currentTransform && !prefersReducedMotion() && typeof target.animate === "function") {
      target.animate([{ transform: currentTransform }, { transform: "translateX(0px)" }], {
        duration: 180,
        easing: "cubic-bezier(.2,.7,.2,1)",
      });
    }
  }

  function onPointerDown(ev: PointerEvent): void {
    if (ev.pointerType === "mouse" && ev.button !== 0) return;
    if (isTextInput(ev.target) || isInsideHorizontallyScrollable(ev.target)) {
      ignored = true;
      return;
    }
    ignored = false;
    dragging = false;
    activePointer = ev.pointerId;
    startX = ev.clientX;
    startY = ev.clientY;
    const spread = root.querySelector(".spread");
    dragTarget =
      window.innerWidth <= NARROW_MAX_PX && spread instanceof HTMLElement ? spread : null;
  }

  function onPointerMove(ev: PointerEvent): void {
    if (ignored || activePointer !== ev.pointerId || !dragTarget) return;
    const dx = ev.clientX - startX;
    const dy = ev.clientY - startY;
    if (!dragging) {
      if (Math.abs(dx) < 10 && Math.abs(dy) < 10) return;
      if (Math.abs(dy) >= Math.abs(dx)) {
        ignored = true;
        resetDrag(false);
        return;
      }
      dragging = true;
      dragTarget.style.willChange = "transform";
    }
    const maxDrag = Math.max(40, Math.round(dragTarget.clientWidth * 0.4));
    const clamped = Math.max(-maxDrag, Math.min(maxDrag, dx));
    dragTarget.style.transform = `translateX(${clamped}px)`;
  }

  function onPointerUp(ev: PointerEvent): void {
    if (ignored || activePointer !== ev.pointerId) return;
    activePointer = null;
    const dx = ev.clientX - startX;
    const dy = ev.clientY - startY;
    if (Math.abs(dx) >= SWIPE_THRESHOLD_PX && Math.abs(dx) > Math.abs(dy)) {
      resetDrag(false);
      if (dx > 0) handlers.onPrev();
      else handlers.onNext();
      return;
    }
    resetDrag(dragging);
  }

  function onPointerCancel(): void {
    activePointer = null;
    ignored = false;
    resetDrag(dragging);
  }

  window.addEventListener("keydown", onKeyDown);
  root.addEventListener("pointerdown", onPointerDown);
  root.addEventListener("pointermove", onPointerMove);
  root.addEventListener("pointerup", onPointerUp);
  root.addEventListener("pointercancel", onPointerCancel);

  return () => {
    window.removeEventListener("keydown", onKeyDown);
    root.removeEventListener("pointerdown", onPointerDown);
    root.removeEventListener("pointermove", onPointerMove);
    root.removeEventListener("pointerup", onPointerUp);
    root.removeEventListener("pointercancel", onPointerCancel);
  };
}
