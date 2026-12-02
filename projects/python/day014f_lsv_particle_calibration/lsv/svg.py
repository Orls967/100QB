"""Pure Python valid-XML SVG chart generator (<= 15 KB each) + relative HTML gallery."""

from __future__ import annotations

import math
from pathlib import Path


def _esc(s: str) -> str:
    return (
        s.replace("&", "&amp;")
        .replace("<", "&lt;")
        .replace(">", "&gt;")
        .replace('"', "&quot;")
    )


def render_line_svg(
    title: str,
    x_label: str,
    y_label: str,
    series: list[dict],
    y_min_force: float | None = None,
    y_max_force: float | None = None,
) -> str:
    w, h = 680.0, 400.0
    ml, mr, mt, mb = 78.0, 24.0, 48.0, 58.0
    pw, ph = w - ml - mr, h - mt - mb

    xs = [pt[0] for s in series for pt in s["points"] if math.isfinite(pt[0]) and math.isfinite(pt[1])]
    ys = [pt[1] for s in series for pt in s["points"] if math.isfinite(pt[0]) and math.isfinite(pt[1])]
    xmin, xmax = (min(xs), max(xs)) if xs else (0.0, 1.0)
    ymin, ymax = (min(ys), max(ys)) if ys else (0.0, 1.0)
    if y_min_force is not None:
        ymin = y_min_force
    if y_max_force is not None:
        ymax = y_max_force
    if abs(xmax - xmin) < 1e-12:
        xmin, xmax = xmin - 0.5, xmax + 0.5
    if abs(ymax - ymin) < 1e-12:
        ymin, ymax = ymin - 0.5, ymax + 0.5
    else:
        pad = 0.06 * (ymax - ymin)
        if y_min_force is None:
            ymin -= pad
        if y_max_force is None:
            ymax += pad

    def mx(x: float) -> float:
        return ml + ((x - xmin) / (xmax - xmin)) * pw

    def my(y: float) -> float:
        return mt + ph - ((y - ymin) / (ymax - ymin)) * ph

    out: list[str] = [
        '<?xml version="1.0" encoding="UTF-8"?>\n',
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w:.0f} {h:.0f}" width="{w:.0f}" height="{h:.0f}" font-family="system-ui,-apple-system,sans-serif">\n',
        f'<rect width="{w:.0f}" height="{h:.0f}" fill="#ffffff"/>\n',
        f'<text x="{w*0.5:.1f}" y="26" text-anchor="middle" font-size="14" font-weight="600" fill="#111827">{_esc(title)}</text>\n',
    ]
    for i in range(5):
        frac = i / 4.0
        yv = ymin + frac * (ymax - ymin)
        yp = my(yv)
        out.append(f'<line x1="{ml:.1f}" y1="{yp:.1f}" x2="{ml+pw:.1f}" y2="{yp:.1f}" stroke="#e5e7eb" stroke-width="1"/>\n')
        out.append(f'<text x="{ml-6:.1f}" y="{yp+3.5:.1f}" text-anchor="end" font-size="10" fill="#4b5563">{yv:.4g}</text>\n')
        xv = xmin + frac * (xmax - xmin)
        xp = mx(xv)
        out.append(f'<line x1="{xp:.1f}" y1="{mt:.1f}" x2="{xp:.1f}" y2="{mt+ph:.1f}" stroke="#e5e7eb" stroke-width="1"/>\n')
        out.append(f'<text x="{xp:.1f}" y="{mt+ph+16:.1f}" text-anchor="middle" font-size="10" fill="#4b5563">{xv:.3g}</text>\n')

    out.append(f'<rect x="{ml:.1f}" y="{mt:.1f}" width="{pw:.1f}" height="{ph:.1f}" fill="none" stroke="#374151" stroke-width="1.2"/>\n')
    out.append(f'<text x="{ml+pw*0.5:.1f}" y="{h-14:.1f}" text-anchor="middle" font-size="11" fill="#1f2937">{_esc(x_label)}</text>\n')
    out.append(f'<text x="16" y="{mt+ph*0.5:.1f}" text-anchor="middle" font-size="11" fill="#1f2937" transform="rotate(-90 16 {mt+ph*0.5:.1f})">{_esc(y_label)}</text>\n')

    for s in series:
        pts = " ".join(f"{mx(x):.1f},{my(y):.1f}" for x, y in s["points"] if math.isfinite(x) and math.isfinite(y))
        dash = ' stroke-dasharray="5,4"' if s.get("dashed") else ""
        out.append(f'<polyline fill="none" stroke="{s["color"]}" stroke-width="2"{dash} points="{pts}"/>\n')
        for x, y in s["points"]:
            if math.isfinite(x) and math.isfinite(y):
                out.append(f'<circle cx="{mx(x):.1f}" cy="{my(y):.1f}" r="2.8" fill="{s["color"]}"/>\n')

    ly = mt + 14.0
    for s in series:
        out.append(f'<line x1="{ml+10:.1f}" y1="{ly:.1f}" x2="{ml+26:.1f}" y2="{ly:.1f}" stroke="{s["color"]}" stroke-width="2.5"/>\n')
        out.append(f'<text x="{ml+32:.1f}" y="{ly+3.5:.1f}" font-size="10" fill="#111827">{_esc(s["label"])}</text>\n')
        ly += 15.0

    out.append("</svg>\n")
    return "".join(out)


def write_gallery_html(out_dir: Path, items: list[tuple[str, str]]) -> None:
    cards = "\n".join(
        f'<div class="card"><h2>{_esc(cap)}</h2><img src="{rel}" alt="{_esc(cap)}"/></div>'
        for rel, cap in items
    )
    html = f"""<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="utf-8"/>
<title>Day 014f — LSV Particle Calibration &amp; Exotic Model Risk</title>
<style>
body{{font-family:system-ui,-apple-system,sans-serif;max-width:1180px;margin:24px auto;padding:0 16px;background:#f9fafb;color:#111827}}
h1{{font-size:1.5rem;margin-bottom:6px}}
.grid{{display:grid;grid-template-columns:repeat(auto-fit,minmax(520px,1fr));gap:18px;margin-top:18px}}
.card{{background:#fff;border:1px solid #e5e7eb;border-radius:8px;padding:12px}}
.card h2{{font-size:.95rem;margin:0 0 8px 0;color:#1f2937}}
.card img{{width:100%;height:auto;display:block}}
</style>
</head>
<body>
<h1>Day 014f — Volatilitas Lokal-Stokastik (LSV) Metode Partikel &amp; Risiko Model Eksotik</h1>
<p>Galeri 12 grafik SVG (data sintetis, NumPy/SciPy murni).</p>
<div class="grid">
{cards}
</div>
</body>
</html>
"""
    (out_dir / "lsv_gallery.html").write_text(html, encoding="utf-8")
