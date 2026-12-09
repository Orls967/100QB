"""Deterministic formatting, FNV-1a checksum, volume counters, and JSON/gzip output."""

from __future__ import annotations

import ast
import csv
import gzip
import hashlib
import io
import json
import re
from pathlib import Path
from typing import Any


def fmt_det(v: float) -> str:
    if v == 0.0:
        v = 0.0
    return f"{v:.12g}"


def compute_grid_checksum(rows: list[dict[str, Any]]) -> str:
    """Compute canonical 64-bit FNV-1a checksum over sorted grid rows."""
    h = 14695981039346656037
    prime = 1099511628211
    mask = 0xFFFFFFFFFFFFFFFF
    for r in rows:
        line = (
            f"{r['id']}|{r['group']}|{r['payoff']}|{r['scheme']}|{r['init_mode']}|"
            f"{fmt_det(float(r['lambda_target']))}|{r['nt']}|"
            f"{fmt_det(float(r['tv_excess_gamma_mean']))}|{fmt_det(float(r['tv_excess_gamma_se']))}|"
            f"{fmt_det(float(r['max_price_err_mean']))}|{fmt_det(float(r['max_delta_err_mean']))}|"
            f"{fmt_det(float(r['max_gamma_err_mean']))}\n"
        ).encode("utf-8")
        for b in line:
            h ^= b
            h = (h * prime) & mask
    return f"0x{h:016x}"


def file_sha256(path: Path) -> str:
    if not path.exists():
        return ""
    return hashlib.sha256(path.read_bytes()).hexdigest()


def count_logic_lines(project_dir: Path) -> tuple[int, int, int]:
    """Count non-empty, non-comment Python lines, separating static constant/catalog tables (QNT-15)."""
    total = 0
    catalog = 0
    for py_path in sorted(project_dir.rglob("*.py")):
        if "__pycache__" in py_path.parts or ".pytest_cache" in py_path.parts:
            continue
        src = py_path.read_text(encoding="utf-8")
        try:
            tree = ast.parse(src)
        except SyntaxError:
            tree = None
        cat_lines: set[int] = set()
        if tree is not None:
            for node in tree.body:
                if isinstance(node, ast.Assign):
                    if all(isinstance(t, ast.Name) and t.id.isupper() for t in node.targets):
                        for ln in range(node.lineno, (node.end_lineno or node.lineno) + 1):
                            cat_lines.add(ln)
        in_doc = False
        for idx, raw in enumerate(src.splitlines(), 1):
            s = raw.strip()
            if not s or s.startswith("#"):
                continue
            if s.startswith('"""') or s.startswith("'''"):
                q = s[:3]
                if s.count(q) == 1:
                    in_doc = not in_doc
                continue
            if in_doc:
                continue
            total += 1
            if idx in cat_lines:
                catalog += 1
    return total, catalog, total - catalog


def count_theory_items(doc_path: Path) -> tuple[int, int]:
    """Count total and unique numbered theory items in Section 9 of explanation doc (QNT-15)."""
    if not doc_path.exists():
        return 0, 0
    lines = doc_path.read_text(encoding="utf-8").splitlines()
    in_sec9 = False
    total = 0
    seen: set[str] = set()
    pat = re.compile(r"^\d+\.\s+\*\*([^*]+)\*\*")
    for raw in lines:
        s = raw.strip()
        if s.startswith("## 9."):
            in_sec9 = True
            continue
        if in_sec9 and s.startswith("## 10."):
            break
        if not in_sec9:
            continue
        m = pat.match(s)
        if m:
            total += 1
            seen.add(m.group(1).strip().lower())
    return total, len(seen)


def write_outputs(out_dir: Path, report: dict[str, Any], grid_rows: list[dict[str, Any]]) -> None:
    out_dir.mkdir(parents=True, exist_ok=True)
    res_path = out_dir / "results.json"
    res_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")

    csv_buf = io.StringIO()
    if grid_rows:
        fieldnames = list(grid_rows[0].keys())
        writer = csv.DictWriter(csv_buf, fieldnames=fieldnames)
        writer.writeheader()
        writer.writerows(grid_rows)
    gz_path = out_dir / "grid.csv.gz"
    with gz_path.open("wb") as f:
        with gzip.GzipFile(fileobj=f, mode="wb", compresslevel=9, mtime=0) as gz:
            gz.write(csv_buf.getvalue().encode("utf-8"))
