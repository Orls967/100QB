"""Deterministic integer-formatted XML SVG renderer (<= 15 KB per SVG)."""

from __future__ import annotations

from typing import Sequence

from stats import FP_SCALE, clamp64, fmt_fp2, fp_mul_div, max64

PALETTE = ("#0b6e4f", "#2a9d8f", "#264653", "#e76f51", "#f4a261")


def escape_xml(s: str) -> str:
    return (
        s.replace("&", "&amp;")
        .replace("<", "&lt;")
        .replace(">", "&gt;")
        .replace('"', "&quot;")
    )


def validate_svg_xml(s: str) -> bool:
    return s.startswith("<?xml") and "<svg " in s and "</svg>" in s and len(s) <= 15360


def render_bar_svg(title: str, subtitle: str, labels: Sequence[str], vals_fp: Sequence[int], unit: str) -> str:
    w, h, pad_l, pad_r, pad_t, pad_b = 640, 320, 64, 24, 52, 48
    plot_w = w - pad_l - pad_r
    plot_h = h - pad_t - pad_b
    max_v = FP_SCALE
    for v in vals_fp:
        if v > max_v:
            max_v = v
    if max_v <= 0:
        max_v = FP_SCALE

    lines = [
        '<?xml version="1.0" encoding="UTF-8"?>',
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">',
        f'<rect width="{w}" height="{h}" fill="#f8fafc"/>',
        f'<text x="20" y="24" font-family="monospace" font-size="14" font-weight="bold" fill="#0f172a">{escape_xml(title)}</text>',
        f'<text x="20" y="42" font-family="monospace" font-size="11" fill="#475569">{escape_xml(subtitle)} ({escape_xml(unit)})</text>',
        f'<line x1="{pad_l}" y1="{pad_t + plot_h}" x2="{pad_l + plot_w}" y2="{pad_t + plot_h}" stroke="#334155" stroke-width="1"/>',
    ]
    n = len(labels)
    if n > 0:
        slot = plot_w // n
        bar_w = max(8, (slot * 65) // 100)
        for i, lbl in enumerate(labels):
            v = max64(0, vals_fp[i])
            bh = min(plot_h, fp_mul_div(v, plot_h, max_v))
            x = pad_l + i * slot + (slot - bar_w) // 2
            y = pad_t + plot_h - bh
            col = PALETTE[i % len(PALETTE)]
            lines.append(f'<rect x="{x}" y="{y}" width="{bar_w}" height="{bh}" fill="{col}"/>')
            lines.append(
                f'<text x="{x + bar_w // 2}" y="{pad_t + plot_h + 16}" font-family="monospace" font-size="10" text-anchor="middle" fill="#1e293b">{escape_xml(lbl)}</text>'
            )
            lines.append(
                f'<text x="{x + bar_w // 2}" y="{max64(pad_t + 10, y - 4)}" font-family="monospace" font-size="9" text-anchor="middle" fill="#334155">{fmt_fp2(v)}</text>'
            )
    lines.append("</svg>\n")
    return "\n".join(lines)


def render_series_svg(title: str, subtitle: str, series: Sequence[Sequence[int]], names: Sequence[str]) -> str:
    w, h, pad_l, pad_r, pad_t, pad_b = 640, 320, 64, 24, 52, 42
    plot_w = w - pad_l - pad_r
    plot_h = h - pad_t - pad_b
    max_v = FP_SCALE
    for s in series:
        for v in s:
            if v > max_v:
                max_v = v

    lines = [
        '<?xml version="1.0" encoding="UTF-8"?>',
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">',
        f'<rect width="{w}" height="{h}" fill="#f8fafc"/>',
        f'<text x="20" y="24" font-family="monospace" font-size="14" font-weight="bold" fill="#0f172a">{escape_xml(title)}</text>',
        f'<text x="20" y="42" font-family="monospace" font-size="11" fill="#475569">{escape_xml(subtitle)}</text>',
        f'<rect x="{pad_l}" y="{pad_t}" width="{plot_w}" height="{plot_h}" fill="#ffffff" stroke="#cbd5e1"/>',
    ]
    for si, s in enumerate(series):
        if len(s) < 2:
            continue
        col = PALETTE[si % len(PALETTE)]
        denom = len(s) - 1
        pts = " ".join(
            f"{pad_l + (i * plot_w) // denom},{pad_t + plot_h - fp_mul_div(clamp64(v, 0, max_v), plot_h, max_v)}"
            for i, v in enumerate(s)
        )
        lines.append(f'<polyline fill="none" stroke="{col}" stroke-width="2" points="{pts}"/>')
        if si < len(names):
            lines.append(
                f'<text x="{pad_l + 10 + si * 120}" y="{h - 14}" font-family="monospace" font-size="10" fill="{col}">{escape_xml(names[si])}</text>'
            )
    lines.append("</svg>\n")
    return "\n".join(lines)


def render_heatmap_svg(
    title: str,
    subtitle: str,
    row_labels: Sequence[str],
    col_labels: Sequence[str],
    grid: Sequence[Sequence[int]],
    min_v: int,
    max_v: int,
) -> str:
    w, h, pad_l, pad_t = 640, 360, 88, 60
    cell_w = 92 if not col_labels else (w - pad_l - 24) // len(col_labels)
    cell_h = 46 if not row_labels else (h - pad_t - 36) // len(row_labels)

    lines = [
        '<?xml version="1.0" encoding="UTF-8"?>',
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">',
        f'<rect width="{w}" height="{h}" fill="#f8fafc"/>',
        f'<text x="20" y="24" font-family="monospace" font-size="14" font-weight="bold" fill="#0f172a">{escape_xml(title)}</text>',
        f'<text x="20" y="42" font-family="monospace" font-size="11" fill="#475569">{escape_xml(subtitle)}</text>',
    ]
    span = max64(1, max_v - min_v)
    for c, cl in enumerate(col_labels):
        lines.append(
            f'<text x="{pad_l + c * cell_w + cell_w // 2}" y="{pad_t - 6}" font-family="monospace" font-size="10" text-anchor="middle" fill="#1e293b">{escape_xml(cl)}</text>'
        )
    for r, rl in enumerate(row_labels):
        lines.append(
            f'<text x="{pad_l - 8}" y="{pad_t + r * cell_h + cell_h // 2 + 4}" font-family="monospace" font-size="10" text-anchor="end" fill="#1e293b">{escape_xml(rl)}</text>'
        )
        for c in range(len(col_labels)):
            v = grid[r][c]
            t = clamp64(fp_mul_div(v - min_v, 255, span), 0, 255)
            red = 230 - (t * 170) // 255
            grn = 90 + (t * 120) // 255
            blu = 90 + (t * 40) // 255
            x = pad_l + c * cell_w
            y = pad_t + r * cell_h
            lines.append(f'<rect x="{x}" y="{y}" width="{cell_w}" height="{cell_h}" fill="rgb({red},{grn},{blu})" stroke="#ffffff"/>')
            lines.append(
                f'<text x="{x + cell_w // 2}" y="{y + cell_h // 2 + 4}" font-family="monospace" font-size="10" text-anchor="middle" fill="#0f172a">{fmt_fp2(v)}</text>'
            )
    lines.append("</svg>\n")
    return "\n".join(lines)
