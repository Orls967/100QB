"""Rich valid-XML SVG chart primitives for Mottainai circular industry visualizations."""

from __future__ import annotations

import html
from typing import Sequence, Tuple


def svg_frame(title: str, subtitle: str, width: int = 640, height: int = 360) -> str:
    """Return opening SVG element and dark-slate header."""
    t = html.escape(title)
    s = html.escape(subtitle)
    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">'
        f'<rect width="{width}" height="{height}" fill="#0f172a" rx="8"/>'
        f'<text x="20" y="28" fill="#f8fafc" font-family="monospace" font-size="14" font-weight="bold">{t}</text>'
        f'<text x="20" y="46" fill="#94a3b8" font-family="monospace" font-size="11">{s}</text>'
    )


def svg_footer(note: str = "Synthetic Mottainai Model (day011d) - Not real-world LCA") -> str:
    """Return footer text and closing SVG tag."""
    n = html.escape(note)
    return f'<text x="20" y="346" fill="#64748b" font-family="monospace" font-size="10">{n}</text></svg>'


def render_stacked_balance_svg(
    title: str,
    subtitle: str,
    labels: Sequence[str],
    reused: Sequence[float],
    recovered: Sequence[float],
    rejected: Sequence[float],
    lost: Sequence[float],
    stored: Sequence[float],
) -> str:
    """Render stacked mass-balance bar chart (reused + recovered + rejected + lost + stored)."""
    parts = [svg_frame(title, subtitle)]
    n = max(1, len(labels))
    plot_w = 580.0
    plot_h = 225.0
    x0 = 30.0
    y0 = 296.0
    bw = max(6.0, (plot_w / n) - 6.0)
    colors = ("#10b981", "#38bdf8", "#ef4444", "#f59e0b", "#6366f1")

    for i in range(n):
        tot = max(1e-6, reused[i] + recovered[i] + rejected[i] + lost[i] + stored[i])
        segs = (reused[i], recovered[i], rejected[i], lost[i], stored[i])
        bx = x0 + i * (plot_w / n)
        cur_y = y0
        for val, col in zip(segs, colors):
            sh = (val / tot) * plot_h
            if sh >= 0.5:
                cur_y -= sh
                parts.append(f'<rect x="{bx:.1f}" y="{cur_y:.1f}" width="{bw:.1f}" height="{sh:.1f}" fill="{col}"/>')
        lbl = html.escape(labels[i][:8])
        parts.append(f'<text x="{bx + bw/2:.1f}" y="314" fill="#cbd5e1" font-family="monospace" font-size="9" text-anchor="middle">{lbl}</text>')

    parts.append(svg_footer())
    return "".join(parts)


def render_pareto_scatter_svg(
    title: str,
    subtitle: str,
    points: Sequence[Tuple[str, float, float, bool]],
) -> str:
    """Render policy Pareto frontier scatter plot (x=cost_k, y=recovery_ratio)."""
    parts = [svg_frame(title, subtitle)]
    if not points:
        parts.append(svg_footer())
        return "".join(parts)

    xs = [p[1] for p in points]
    ys = [p[2] for p in points]
    min_x, max_x = min(xs), max(xs)
    min_y, max_y = min(ys), max(ys)
    span_x = max(1e-6, max_x - min_x)
    span_y = max(1e-6, max_y - min_y)

    parts.append('<line x1="50" y1="290" x2="600" y2="290" stroke="#334155" stroke-width="1"/>')
    parts.append('<line x1="50" y1="70" x2="50" y2="290" stroke="#334155" stroke-width="1"/>')

    for lbl, x, y, is_opt in points:
        px = 65.0 + ((x - min_x) / span_x) * 515.0
        py = 275.0 - ((y - min_y) / span_y) * 190.0
        col = "#22d3ee" if is_opt else "#94a3b8"
        rad = 6 if is_opt else 4
        parts.append(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{rad}" fill="{col}"/>')
        parts.append(f'<text x="{px + 8:.1f}" y="{py + 3:.1f}" fill="#e2e8f0" font-family="monospace" font-size="9">{html.escape(lbl[:12])}</text>')

    parts.append(svg_footer())
    return "".join(parts)


def render_heatmap_16x16_svg(title: str, subtitle: str, matrix: Sequence[Sequence[float]]) -> str:
    """Render compact 16x16 cross-ecosystem flow heatmap."""
    parts = [svg_frame(title, subtitle)]
    cell_w = 18.0
    cell_h = 14.0
    x0 = 176.0
    y0 = 66.0
    flat_max = max(1e-6, max(max(row) for row in matrix)) if matrix else 1.0
    palette = ("#1e293b", "#0e7490", "#0891b2", "#06b6d4", "#22d3ee", "#67e8f9")
    for r in range(min(16, len(matrix))):
        for c in range(min(16, len(matrix[r]))):
            v = matrix[r][c] / flat_max
            p_idx = min(len(palette) - 1, max(0, int(v * (len(palette) - 1))))
            rx = x0 + c * cell_w
            ry = y0 + r * cell_h
            parts.append(f'<rect x="{rx:.1f}" y="{ry:.1f}" width="{cell_w - 1:.1f}" height="{cell_h - 1:.1f}" fill="{palette[p_idx]}"/>')
    parts.append(svg_footer())
    return "".join(parts)


def render_timeline_curve_svg(title: str, subtitle: str, series: Sequence[float], color: str = "#34d399") -> str:
    """Render polyline trajectory over 336 steps (sampled points)."""
    parts = [svg_frame(title, subtitle)]
    if len(series) >= 2:
        min_v = min(series)
        max_v = max(series)
        span = max(1e-6, max_v - min_v)
        pts = []
        n = len(series)
        for i, v in enumerate(series):
            px = 40.0 + (i / (n - 1)) * 560.0
            py = 285.0 - ((v - min_v) / span) * 200.0
            pts.append(f"{px:.1f},{py:.1f}")
        parts.append(f'<polyline fill="none" stroke="{color}" stroke-width="2" points="{" ".join(pts)}"/>')
    parts.append(svg_footer())
    return "".join(parts)
