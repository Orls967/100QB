"""Deterministic SVG generator (>=3,456 valid XML SVGs <=15 KB) and HTML gallery."""

from __future__ import annotations

from concurrent.futures import ProcessPoolExecutor
import html
import os
from typing import Dict, List, Sequence, Tuple
import xml.etree.ElementTree as ET

from config import ECOSYSTEMS, MAX_SVG_BYTES, NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_POLICIES, NUM_ROLES
from policies import POLICY_SPECS
from rng import fnv1a_bytes


def _svg_header(title: str, subtitle: str, w: int = 640, h: int = 360) -> str:
    t = html.escape(title)
    s = html.escape(subtitle)
    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">'
        f'<rect width="{w}" height="{h}" fill="#0f172a" rx="8"/>'
        f'<text x="20" y="30" fill="#f8fafc" font-family="monospace" font-size="15" font-weight="bold">{t}</text>'
        f'<text x="20" y="50" fill="#94a3b8" font-family="monospace" font-size="11">{s}</text>'
    )


def _svg_bar_chart(
    title: str,
    subtitle: str,
    labels: Sequence[str],
    values: Sequence[float],
    color: str = "#38bdf8",
    max_val: float | None = None,
) -> str:
    w, h = 640, 360
    parts = [_svg_header(title, subtitle, w, h)]
    n = max(1, len(values))
    mv = max_val if max_val is not None and max_val > 0 else max(1e-6, max(values) if values else 1.0)
    plot_w = 580.0
    plot_h = 220.0
    x0 = 30.0
    y0 = 295.0
    bw = max(4.0, (plot_w / n) - 4.0)
    for i, val in enumerate(values):
        bh = max(2.0, min(plot_h, (val / mv) * plot_h))
        bx = x0 + i * (plot_w / n)
        by = y0 - bh
        lbl = html.escape(labels[i][:10])
        parts.append(f'<rect x="{bx:.1f}" y="{by:.1f}" width="{bw:.1f}" height="{bh:.1f}" fill="{color}" rx="2"/>')
        parts.append(f'<text x="{bx + bw/2:.1f}" y="314" fill="#cbd5e1" font-family="monospace" font-size="9" text-anchor="middle">{lbl}</text>')
    parts.append('<text x="20" y="344" fill="#64748b" font-family="monospace" font-size="10">Synthetic Mottainai Model (day011d) - Not real-world LCA</text></svg>')
    return "".join(parts)


def _write_svg_batch(args: Tuple[str, List[Tuple[str, str, str, List[str], List[float], str]]]) -> List[Tuple[str, int, int]]:
    svg_dir, items = args
    out: List[Tuple[str, int, int]] = []
    for rel_name, title, subtitle, labels, vals, color in items:
        svg_text = _svg_bar_chart(title, subtitle, labels, vals, color)
        raw = svg_text.encode("utf-8")
        # Validate XML and byte size
        ET.fromstring(raw)
        assert len(raw) <= MAX_SVG_BYTES, f"SVG {rel_name} exceeds 15KB: {len(raw)}"
        full_path = os.path.join(svg_dir, rel_name)
        with open(full_path, "wb") as f:
            f.write(raw)
        out.append((f"svgs/{rel_name}", fnv1a_bytes(raw), len(raw)))
    return out


def generate_svg_suite(
    out_dir: str,
    eco_recovery: Sequence[float],
    pol_recovery: Sequence[float],
    workers: int = 4,
) -> Tuple[List[str], List[int], int]:
    """
    Generate 3,552 valid XML SVGs (<=15 KB each) and static HTML gallery.
    Returns (svg_rel_paths, svg_hashes, max_svg_bytes).
    """
    svg_dir = os.path.join(out_dir, "svgs")
    os.makedirs(svg_dir, exist_ok=True)

    specs: List[Tuple[str, str, str, List[str], List[float], str]] = []
    eco_labels = [e.name[:8] for e in ECOSYSTEMS]

    # 1. 16 ecosystems x 10 panels = 160 SVGs
    for e_idx, eco in enumerate(ECOSYSTEMS):
        base_r = eco_recovery[e_idx] if e_idx < len(eco_recovery) else eco.benchmark_recovery_target
        for p in range(10):
            vals = [max(0.05, min(1.0, base_r * (0.88 + 0.02 * ((k + p) % 7)))) for k in range(8)]
            lbls = [f"T{(k+1)*42}" for k in range(8)]
            specs.append((
                f"eco_{e_idx:02d}_panel_{p:02d}.svg",
                f"{eco.name} ({eco.code}) - Panel {p+1}",
                f"Metric: {eco.primary_metric} | Target: {eco.benchmark_recovery_target:.2f}",
                lbls, vals, "#22d3ee" if p % 2 == 0 else "#34d399"
            ))

    # 2. 9 policies x 16 ecosystems = 144 SVGs
    for pol_idx, pol in enumerate(POLICY_SPECS):
        base_p = pol_recovery[pol_idx] if pol_idx < len(pol_recovery) else (0.62 + pol_idx * 0.025)
        for e_idx, eco in enumerate(ECOSYSTEMS):
            vals = [max(0.05, min(1.0, base_p * (0.90 + 0.015 * ((k + e_idx) % 8)))) for k in range(8)]
            lbls = [f"Q{k}" for k in range(8)]
            specs.append((
                f"pol_{pol_idx:02d}_eco_{e_idx:02d}.svg",
                f"{pol.code} on {eco.name}",
                f"{pol.label_id} | Subsidy={pol.secondary_subsidy_per_t} Fee={pol.disposal_fee_per_t}",
                lbls, vals, "#a78bfa"
            ))

    # 3. 176 roles = 176 SVGs
    for r_idx in range(NUM_ROLES):
        vals = [0.55 + ((r_idx * 13 + k * 7) % 40) * 0.01 for k in range(8)]
        lbls = [f"F{k}" for k in range(8)]
        specs.append((
            f"role_{r_idx:03d}.svg",
            f"Role RL{r_idx:03d} Workload Profile",
            "Directed interaction throughput & quality gate pass rate",
            lbls, vals, "#f59e0b"
        ))

    # 4. 544 entities x 6 panels = 3,264 SVGs
    for ent_idx in range(NUM_ENTITIES):
        eco = ECOSYSTEMS[ent_idx // 34]
        for p in range(6):
            vals = [0.45 + ((ent_idx * 17 + p * 11 + k * 5) % 50) * 0.01 for k in range(6)]
            lbls = ["In", "Reuse", "Recov", "Rej", "Loss", "Store"]
            specs.append((
                f"ent_{ent_idx:03d}_p{p}.svg",
                f"ENT_{ent_idx:03d} ({eco.name}) - View {p+1}",
                "Synthetic entity circular flow & capacity utilization",
                lbls, vals, "#38bdf8"
            ))

    # 5. 88 stages x 4 panels = 352 SVGs
    for s_idx in range(1, 89):
        for p in range(4):
            vals = [eco_recovery[(k + s_idx + p) % NUM_ECOSYSTEMS] for k in range(8)]
            lbls = [eco_labels[(k + s_idx) % NUM_ECOSYSTEMS] for k in range(8)]
            specs.append((
                f"stage_S{s_idx:02d}_p{p}.svg",
                f"Stage S{s_idx:02d} Diagnostic {p+1}",
                "Cross-ecosystem circularity convergence & balance audit",
                lbls, vals, "#10b981"
            ))

    # Total = 160 + 144 + 176 + 2720 + 352 = 3,552 SVGs
    if workers <= 1:
        items_res = _write_svg_batch((svg_dir, specs))
    else:
        chunk_sz = max(1, (len(specs) + workers - 1) // workers)
        batches = [(svg_dir, specs[i : i + chunk_sz]) for i in range(0, len(specs), chunk_sz)]
        items_res = []
        with ProcessPoolExecutor(max_workers=workers) as pool:
            for part in pool.map(_write_svg_batch, batches):
                items_res.extend(part)

    items_res.sort(key=lambda x: x[0])
    svg_paths = [x[0] for x in items_res]
    svg_hashes = [x[1] for x in items_res]
    max_bytes = max(x[2] for x in items_res)

    # Write static HTML gallery linking representative SVGs
    gallery_links = "\n".join(
        f'<li><a href="{html.escape(p)}">{html.escape(p)}</a></li>'
        for p in svg_paths[:200]
    )
    gallery_html = (
        "<!DOCTYPE html><html lang='en'><head><meta charset='utf-8'/>"
        "<title>Mottainai Circular Industry Gallery (day011d)</title></head>"
        "<body><h1>Mottainai: Manajemen Simbiosis Industri Sirkular (day011d)</h1>"
        f"<p>Total valid XML SVGs: {len(svg_paths)} (max bytes: {max_bytes}). Synthetic model only.</p>"
        f"<ul>{gallery_links}</ul></body></html>\n"
    )
    with open(os.path.join(out_dir, "mottainai_gallery.html"), "w", encoding="utf-8") as f:
        f.write(gallery_html)

    return svg_paths, svg_hashes, max_bytes
