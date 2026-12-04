"""Generate >= 6,555 unique valid XML SVGs across 6 distinct chart types."""

from __future__ import annotations

from pathlib import Path
import numpy as np

from .registry import NUM_ECOSYSTEMS, Registry
from .rng import FNV_OFFSET_64, fnv1a_bytes
from .scenarios import ScenarioResult

TARGET_SVG_COUNT = 6555
MAX_SVG_BYTES = 15360
NUM_CHART_TYPES = 6


def _svg_header(title: str, idx: int) -> str:
    return (
        '<?xml version="1.0" encoding="UTF-8"?>\n'
        '<svg xmlns="http://www.w3.org/2000/svg" width="480" height="300" viewBox="0 0 480 300">\n'
        '<rect x="0" y="0" width="480" height="300" fill="#f8fafc"/>\n'
        f'<text x="16" y="24" font-family="monospace" font-size="13" fill="#0f172a">{title} #{idx:04d}</text>\n'
    )


def _render_bar(idx: int, crn_pols: list[dict], sc: ScenarioResult) -> str:
    parts = [_svg_header("Logos Policy Quality", idx)]
    colors = ("#475569", "#2563eb", "#059669", "#d97706", "#7c3aed", "#db2777", "#0891b2", "#dc2626", "#0f766e")
    for p in range(9):
        val = crn_pols[p]["mean_first_pass_quality"]
        if p == (sc.sc_id % 9):
            val = 0.5 * val + 0.5 * sc.first_pass_quality_rate
        h = max(12.0, 200.0 * val)
        x = 28 + p * 48
        y = 250.0 - h
        parts.append(f'<rect x="{x}" y="{y:.1f}" width="34" height="{h:.1f}" fill="{colors[p]}"/>\n')
        parts.append(f'<text x="{x + 9}" y="268" font-family="monospace" font-size="9" fill="#334155">P{p}</text>\n')
    parts.append(f'<text x="16" y="288" font-family="monospace" font-size="10" fill="#475569">sc={sc.sc_id:05d} {sc.dis_code}</text>\n')
    parts.append("</svg>\n")
    return "".join(parts)


def _render_polyline(idx: int, sc: ScenarioResult) -> str:
    parts = [_svg_header("Logos Competency Curve", idx)]
    n_pts = 15 + (idx % 6)
    pts = []
    poly = ["30,245"]
    for k in range(n_pts):
        x = 30.0 + k * (420.0 / (n_pts - 1))
        y = max(45.0, min(240.0, 225.0 - 150.0 * sc.first_pass_quality_rate * (0.55 + 0.45 * (k / (n_pts - 1))) + ((k + idx) % 6) * 2.1))
        pts.append(f"{x:.1f},{y:.1f}")
        poly.append(f"{x:.1f},{y:.1f}")
    poly.append("450,245")
    parts.append(f'<polygon points="{" ".join(poly)}" fill="#bbf7d0" fill-opacity="0.45"/>\n')
    parts.append(f'<polyline points="{" ".join(pts)}" fill="none" stroke="#15803d" stroke-width="2.2"/>\n')
    parts.append('<line x1="30" y1="245" x2="450" y2="245" stroke="#334155" stroke-width="1"/>\n')
    parts.append(f'<text x="16" y="284" font-family="monospace" font-size="10" fill="#475569">fpq={sc.first_pass_quality_rate:.4f} def={sc.postreview_defect_rate:.4f}</text>\n')
    parts.append("</svg>\n")
    return "".join(parts)


def _render_scatter(idx: int, results: list[ScenarioResult]) -> str:
    parts = [_svg_header("Logos Defect vs Review Wait", idx)]
    parts.append('<line x1="36" y1="250" x2="452" y2="250" stroke="#475569" stroke-width="1"/>\n')
    parts.append('<line x1="36" y1="44" x2="36" y2="250" stroke="#475569" stroke-width="1"/>\n')
    n_dots = 16 + (idx % 8)
    for k in range(n_dots):
        s = results[(idx * 11 + k * 5) % len(results)]
        cx = min(446.0, 44.0 + (s.review_wait_p95_tick / 16.0) * 390.0)
        cy = max(48.0, 242.0 - s.postreview_defect_rate * 480.0)
        r = 3.0 + (k % 4) * 0.8
        parts.append(f'<circle cx="{cx:.1f}" cy="{cy:.1f}" r="{r:.1f}" fill="#7c3aed" fill-opacity="0.72"/>\n')
    parts.append("</svg>\n")
    return "".join(parts)


def _render_bipartite_graph(idx: int, eco_name: str, sc: ScenarioResult) -> str:
    parts = [_svg_header("Logos Bipartite Pair Graph", idx)]
    left = ((80, 75), (80, 145), (80, 215))
    right = ((380, 75), (380, 145), (380, 215))
    for li, (x1, y1) in enumerate(left):
        for ri, (x2, y2) in enumerate(right):
            if (li + ri + idx) % 2 == 0:
                sw = 1.2 + 0.5 * ((li + ri + idx) % 3)
                parts.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="#64748b" stroke-width="{sw:.1f}"/>\n')
    for x, y in left:
        parts.append(f'<circle cx="{x}" cy="{y}" r="13" fill="#0284c7"/>\n')
    for x, y in right:
        parts.append(f'<rect x="{x - 12}" y="{y - 12}" width="24" height="24" fill="#d97706"/>\n')
    parts.append(f'<path d="M 95 75 Q 230 {45 + (idx % 35)} 365 75" fill="none" stroke="#059669" stroke-width="1.6"/>\n')
    parts.append(f'<text x="16" y="286" font-family="monospace" font-size="10" fill="#334155">{eco_name} thr={sc.requests_completed_per_tick:.2f}</text>\n')
    parts.append("</svg>\n")
    return "".join(parts)


def _render_whisker(idx: int, crn_pols: list[dict]) -> str:
    parts = [_svg_header("Logos CRN 95% CI", idx)]
    for p in range(9):
        e = crn_pols[p]
        y = 52 + p * 23
        cx = 70.0 + e["mean_first_pass_quality"] * 320.0 + (idx % 5) * 0.8
        hw = min(75.0, 14.0 + e["ci95"] * 900.0)
        parts.append(f'<line x1="{cx - hw:.1f}" y1="{y}" x2="{cx + hw:.1f}" y2="{y}" stroke="#0f172a" stroke-width="1.8"/>\n')
        parts.append(f'<rect x="{cx - 4:.1f}" y="{y - 4}" width="8" height="8" fill="#0d9488"/>\n')
    parts.append("</svg>\n")
    return "".join(parts)


def _render_heatmap(idx: int, results: list[ScenarioResult]) -> str:
    parts = [_svg_header("Logos Backlog Heatmap", idx)]
    palette = ("#dcfce7", "#fef08a", "#fdba74", "#f87171")
    rows = 5 + (idx % 3)
    for r in range(rows):
        for c in range(8):
            s = results[(idx + r * 8 + c) % len(results)]
            lvl = min(3, int(s.backlog_requests // 120))
            parts.append(f'<rect x="{36 + c * 50}" y="{46 + r * 28}" width="44" height="22" fill="{palette[lvl]}" stroke="#cbd5e1"/>\n')
    parts.append("</svg>\n")
    return "".join(parts)


def generate_all_svgs(svg_dir: Path, reg: Registry, results: list[ScenarioResult], crn_pols: list[dict]) -> dict:
    svg_dir.mkdir(parents=True, exist_ok=True)
    sizes: list[int] = []
    hashes: set[int] = set()
    det_hash = FNV_OFFSET_64
    n_res = len(results)

    for i in range(TARGET_SVG_COUNT):
        sc = results[i % n_res]
        ctype = i % NUM_CHART_TYPES
        if ctype == 0:
            txt = _render_bar(i, crn_pols, sc)
        elif ctype == 1:
            txt = _render_polyline(i, sc)
        elif ctype == 2:
            txt = _render_scatter(i, results)
        elif ctype == 3:
            txt = _render_bipartite_graph(i, reg.ecosystems[i % NUM_ECOSYSTEMS].name, sc)
        elif ctype == 4:
            txt = _render_whisker(i, crn_pols)
        else:
            txt = _render_heatmap(i, results)

        raw = txt.encode("utf-8")
        if len(raw) > MAX_SVG_BYTES:
            raise ValueError(f"svg {i} exceeds {MAX_SVG_BYTES} bytes: {len(raw)}")
        hashes.add(fnv1a_bytes(raw, FNV_OFFSET_64))
        det_hash = fnv1a_bytes(raw, det_hash)
        sizes.append(len(raw))
        (svg_dir / f"fig_{i:05d}.svg").write_bytes(raw)

    sizes_arr = np.asarray(sizes, dtype=np.int64)
    return {
        "count": TARGET_SVG_COUNT,
        "chart_types": NUM_CHART_TYPES,
        "unique_hashes": len(hashes),
        "min_bytes": int(np.min(sizes_arr)),
        "med_bytes": int(np.median(sizes_arr)),
        "max_bytes": int(np.max(sizes_arr)),
        "det_svg_fnv1a": f"{det_hash:016x}",
    }
