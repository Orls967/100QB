import { isSafeExternalUrl } from "./data";

export type Child = Node | string | number | false | null | undefined;

export interface Attrs {
  readonly className?: string;
  readonly id?: string;
  readonly href?: string;
  readonly src?: string;
  readonly alt?: string;
  readonly title?: string;
  readonly type?: string;
  readonly value?: string;
  readonly placeholder?: string;
  readonly role?: string;
  readonly tabIndex?: number;
  readonly disabled?: boolean;
  readonly loading?: "lazy" | "eager";
  readonly decoding?: "async" | "sync" | "auto";
  readonly rel?: string;
  readonly target?: string;
  readonly scope?: string;
  readonly style?: string;
  readonly dataset?: Readonly<Record<string, string>>;
  readonly aria?: Readonly<Record<string, string>>;
  readonly onClick?: (ev: MouseEvent) => void;
  readonly onInput?: (ev: Event) => void;
  readonly onSubmit?: (ev: SubmitEvent) => void;
}

export function h<K extends keyof HTMLElementTagNameMap>(
  tag: K,
  attrs?: Attrs | null,
  ...children: Child[]
): HTMLElementTagNameMap[K] {
  const el = document.createElement(tag);
  if (attrs) {
    if (attrs.className) el.className = attrs.className;
    if (attrs.id) el.id = attrs.id;
    if (attrs.href !== undefined) el.setAttribute("href", attrs.href);
    if (attrs.src !== undefined) el.setAttribute("src", attrs.src);
    if (attrs.alt !== undefined) el.setAttribute("alt", attrs.alt);
    if (attrs.title !== undefined) el.setAttribute("title", attrs.title);
    if (attrs.type !== undefined) el.setAttribute("type", attrs.type);
    if (attrs.value !== undefined) el.setAttribute("value", attrs.value);
    if (attrs.placeholder !== undefined) el.setAttribute("placeholder", attrs.placeholder);
    if (attrs.role !== undefined) el.setAttribute("role", attrs.role);
    if (attrs.tabIndex !== undefined) el.tabIndex = attrs.tabIndex;
    if (attrs.disabled) el.setAttribute("disabled", "");
    if (attrs.loading !== undefined) el.setAttribute("loading", attrs.loading);
    if (attrs.decoding !== undefined) el.setAttribute("decoding", attrs.decoding);
    if (attrs.rel !== undefined) el.setAttribute("rel", attrs.rel);
    if (attrs.target !== undefined) el.setAttribute("target", attrs.target);
    if (attrs.scope !== undefined) el.setAttribute("scope", attrs.scope);
    if (attrs.style !== undefined) el.setAttribute("style", attrs.style);
    if (attrs.dataset) {
      for (const [k, v] of Object.entries(attrs.dataset)) {
        el.dataset[k] = v;
      }
    }
    if (attrs.aria) {
      for (const [k, v] of Object.entries(attrs.aria)) {
        el.setAttribute(`aria-${k}`, v);
      }
    }
    if (attrs.onClick) {
      const handler = attrs.onClick;
      el.addEventListener("click", (ev) => {
        if (ev instanceof MouseEvent) handler(ev);
      });
    }
    if (attrs.onInput) el.addEventListener("input", attrs.onInput);
    if (attrs.onSubmit) {
      const handler = attrs.onSubmit;
      el.addEventListener("submit", (ev) => {
        if (ev instanceof SubmitEvent) handler(ev);
      });
    }
  }
  appendChildren(el, children);
  return el;
}

export function appendChildren(parent: Element, children: readonly Child[]): void {
  for (const child of children) {
    if (child === null || child === undefined || child === false) continue;
    if (typeof child === "string" || typeof child === "number") {
      parent.appendChild(document.createTextNode(String(child)));
    } else {
      parent.appendChild(child);
    }
  }
}

export function externalLink(url: string | null, label: string, className?: string): HTMLElement | null {
  if (!isSafeExternalUrl(url)) return null;
  const attrs: Attrs = className
    ? { href: url, rel: "noopener noreferrer", target: "_blank", className }
    : { href: url, rel: "noopener noreferrer", target: "_blank" };
  return h("a", attrs, label);
}

const SVG_NS = "http://www.w3.org/2000/svg";

export function svgIcon(pathD: string): SVGSVGElement {
  const svg = document.createElementNS(SVG_NS, "svg");
  svg.setAttribute("viewBox", "0 0 16 16");
  svg.setAttribute("width", "15");
  svg.setAttribute("height", "15");
  svg.setAttribute("aria-hidden", "true");
  svg.setAttribute("class", "icon");
  const path = document.createElementNS(SVG_NS, "path");
  path.setAttribute("d", pathD);
  path.setAttribute("fill", "none");
  path.setAttribute("stroke", "currentColor");
  path.setAttribute("stroke-width", "1.5");
  path.setAttribute("stroke-linecap", "round");
  path.setAttribute("stroke-linejoin", "round");
  svg.appendChild(path);
  return svg;
}

export function formatPageNumber(page: number): string {
  return `— ${String(page).padStart(3, "0")} —`;
}
