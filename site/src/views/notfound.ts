import { h } from "../dom";
import { getMessages } from "../i18n";
import { format, type Route } from "../router";
import type { Lang } from "../types";

export function renderNotFound(
  lang: Lang,
  onNavigate: (route: Route) => void,
  isLoadError = false,
): HTMLElement {
  const m = getMessages(lang);
  const shelfRoute: Route = { kind: "shelf", lang };
  return h(
    "section",
    { className: "notfound-view" },
    h("h1", { tabIndex: -1 }, isLoadError ? m.notfound.loadErrorHeading : m.notfound.heading),
    h("p", { className: "muted" }, isLoadError ? m.notfound.loadErrorMessage : m.notfound.message),
    h(
      "a",
      {
        className: "btn btn-primary",
        href: format(shelfRoute),
        onClick: (ev) => {
          ev.preventDefault();
          onNavigate(shelfRoute);
        },
      },
      m.nav.backToShelf,
    ),
  );
}
