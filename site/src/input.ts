export interface InputHandlers {
  readonly onPrev: () => void;
  readonly onNext: () => void;
  readonly onEscape: () => void;
  readonly onFocusSearch: () => void;
}

const SWIPE_THRESHOLD_PX = 60;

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

  function onPointerDown(ev: PointerEvent): void {
    if (ev.pointerType === "mouse" && ev.button !== 0) return;
    if (isTextInput(ev.target) || isInsideHorizontallyScrollable(ev.target)) {
      ignored = true;
      return;
    }
    ignored = false;
    activePointer = ev.pointerId;
    startX = ev.clientX;
    startY = ev.clientY;
  }

  function onPointerUp(ev: PointerEvent): void {
    if (ignored || activePointer !== ev.pointerId) return;
    activePointer = null;
    const dx = ev.clientX - startX;
    const dy = ev.clientY - startY;
    if (Math.abs(dx) < SWIPE_THRESHOLD_PX || Math.abs(dy) >= Math.abs(dx)) {
      return;
    }
    if (dx > 0) handlers.onPrev();
    else handlers.onNext();
  }

  function onPointerCancel(): void {
    activePointer = null;
    ignored = false;
  }

  window.addEventListener("keydown", onKeyDown);
  root.addEventListener("pointerdown", onPointerDown);
  root.addEventListener("pointerup", onPointerUp);
  root.addEventListener("pointercancel", onPointerCancel);

  return () => {
    window.removeEventListener("keydown", onKeyDown);
    root.removeEventListener("pointerdown", onPointerDown);
    root.removeEventListener("pointerup", onPointerUp);
    root.removeEventListener("pointercancel", onPointerCancel);
  };
}
