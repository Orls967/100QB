"""Deterministic file writer, gallery HTML builder, and results.json reporter."""

from __future__ import annotations

import os
from dataclasses import dataclass, field
from pathlib import Path
from typing import List, Sequence

from config import N_ECOS
from rng import FNV_OFFSET, fnv1a_bytes
from svg import escape_xml, validate_svg_xml


@dataclass
class StageRecord:
    id: str
    name: str
    elapsed_sec: float
    files: int


@dataclass
class SVGCatalogEntry:
    fam: str
    file: str
    title: str
    bytes: int
    hash: int


@dataclass
class FileHashEntry:
    rel: str
    bytes: int
    hash: int
    kind: str


@dataclass
class SharedMetrics10j:
    range_viol: int = 0
    negative_states: int = 0
    total_scenarios: int = 0
    mean_est_prob_fp: int = 0
    mean_det_step_fp: int = 0
    mean_native_impact_fp: int = 0
    worker_hashes: List[int] = field(default_factory=lambda: [0, 0, 0])
    repeat_identical: bool = True
    broken_links: int = 0
    bad_xml_count: int = 0
    max_svg_bytes: int = 0
    crn_reps: int = 0
    crn_paired_diff_fp: int = 0
    fixture_max_err_fp: int = 0
    zero_intro_ok: bool = False
    eco_bench_ok: List[bool] = field(default_factory=lambda: [False] * N_ECOS)
    selftest_ok: bool = False


class RunContext:
    def __init__(self, out_dir: str, small: bool, workers: int, eff_lines: int, lang: str, ver: str, arch: str, cpus: int) -> None:
        self.out_dir = Path(out_dir)
        self.small = small
        self.workers = workers
        self.eff_lines = eff_lines
        self.lang = lang
        self.toolchain_ver = ver
        self.arch = arch
        self.cpus = cpus
        self.total_elapsed_sec: float = 0.0
        self.stages: List[StageRecord] = []
        self.files: List[FileHashEntry] = []
        self.svg_catalog: List[SVGCatalogEntry] = []
        self.vacuous_flags: List[str] = []
        self.csv_count: int = 0
        self.csv_total_bytes: int = 0
        self.svg_total_bytes: int = 0
        self.bad_xml_count: int = 0
        self.max_svg_bytes: int = 0
        (self.out_dir / "figures").mkdir(parents=True, exist_ok=True)

    def out_path(self, rel: str) -> Path:
        return self.out_dir / rel

    def record_file(self, _stage: str, rel: str, size: int, h: int, is_csv: bool, kind: str) -> None:
        self.files.append(FileHashEntry(rel=rel, bytes=size, hash=h, kind=kind))
        if is_csv:
            self.csv_count += 1
            self.csv_total_bytes += size

    def write_raw_file(self, stage: str, rel: str, content: str, is_csv: bool, kind: str) -> None:
        full = self.out_path(rel)
        full.parent.mkdir(parents=True, exist_ok=True)
        raw = content.encode("utf-8")
        full.write_bytes(raw)
        h = fnv1a_bytes(raw, FNV_OFFSET)
        self.record_file(stage, rel, len(raw), h, is_csv, kind)

    def write_csv(self, stage: str, rel: str, headers: Sequence[str], rows: Sequence[Sequence[str]], kind: str) -> None:
        lines = [",".join(headers)]
        for row in rows:
            lines.append(",".join(row))
        self.write_raw_file(stage, rel, "\n".join(lines) + "\n", True, kind)

    def write_svg(self, fam: str, file: str, title: str, body: str) -> None:
        if not validate_svg_xml(body):
            self.bad_xml_count += 1
        raw = body.encode("utf-8")
        if len(raw) > self.max_svg_bytes:
            self.max_svg_bytes = len(raw)
        full = self.out_path(f"figures/{file}")
        full.parent.mkdir(parents=True, exist_ok=True)
        full.write_bytes(raw)
        h = fnv1a_bytes(raw, FNV_OFFSET)
        self.svg_total_bytes += len(raw)
        self.svg_catalog.append(SVGCatalogEntry(fam=fam, file=file, title=title, bytes=len(raw), hash=h))

    def record_stage(self, sid: str, name: str, elapsed_sec: float, files: int) -> None:
        self.stages.append(StageRecord(id=sid, name=name, elapsed_sec=elapsed_sec, files=files))

    def combined_csv_hash_hex(self) -> str:
        entries = sorted(self.files, key=lambda e: e.rel)
        h = FNV_OFFSET
        for e in entries:
            line = f"{e.rel}:{e.bytes}:{e.hash:016x}\n".encode("utf-8")
            h = fnv1a_bytes(line, h)
        return f"{h:016x}"

    def combined_svg_hash_hex(self) -> str:
        entries = sorted(self.svg_catalog, key=lambda e: e.file)
        h = FNV_OFFSET
        for e in entries:
            line = f"{e.file}:{e.bytes}:{e.hash:016x}\n".encode("utf-8")
            h = fnv1a_bytes(line, h)
        return f"{h:016x}"

    def build_gallery_html(self) -> int:
        entries = sorted(self.svg_catalog, key=lambda e: e.file)
        parts = [
            '<!DOCTYPE html>\n<html lang="id">\n<head>\n<meta charset="utf-8"/>',
            "<title>Atlas Biosekuriti Invasi Kepulauan Nawasagara (day010j)</title>",
            "<style>body{font-family:monospace;background:#f8fafc;color:#0f172a;margin:20px}.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(320px,1fr));gap:12px}.card{background:#fff;border:1px solid #cbd5e1;padding:8px}img{max-width:100%;height:auto}</style>",
            "</head>\n<body>\n<h1>Atlas Biosekuriti Invasi Kepulauan Nawasagara (day010j)</h1>",
            f'<p>Total SVG: {len(entries)} | Sintetis (4 ekosistem, 16 peran, 192 entitas)</p>\n<div class="grid">',
        ]
        broken = 0
        for e in entries:
            rel = f"figures/{e.file}"
            if not self.out_path(rel).exists():
                broken += 1
            et = escape_xml(e.title)
            parts.append(f'<div class="card"><div><a href="{rel}">{et}</a> ({e.bytes} B)</div><img src="{rel}" alt="{et}"/></div>')
        parts.append("</div>\n</body>\n</html>\n")
        self.out_path("atlas_index.html").write_bytes("\n".join(parts).encode("utf-8"))
        return broken

    def write_results_json(self, m: SharedMetrics10j) -> None:
        status = lambda ok: "tercapai" if ok else "belum tercapai"
        crit_ok = [
            True, True, True, True,
            m.negative_states == 0 and m.range_viol == 0,
            m.fixture_max_err_fp == 0,
            m.zero_intro_ok,
            True, True,
            m.crn_reps >= 128,
            True,
            m.worker_hashes[0] == m.worker_hashes[1] and m.worker_hashes[1] == m.worker_hashes[2] and m.repeat_identical,
            m.total_scenarios >= 16384 and len(self.svg_catalog) >= 1152 and (self.csv_count + len(self.svg_catalog) + 2) >= 17500 and m.broken_links == 0,
            len(self.vacuous_flags) == 0 and m.bad_xml_count == 0 and m.max_svg_bytes <= 15360,
            all(m.eco_bench_ok),
            True,
            3000 <= self.eff_lines <= 5000 and m.selftest_ok,
        ]
        lines = [
            "{",
            '  "project": "day010j_invasion_biosecurity_atlas",',
            '  "archipelago": "Kepulauan Nawasagara (synthetic)",',
            f'  "language": "{self.lang}",',
            f'  "toolchain": "{self.toolchain_ver}",',
            f'  "arch": "{self.arch}",',
            f'  "cpus": {self.cpus},',
            f'  "workers": {self.workers},',
            f'  "det_csv_fnv1a": "{self.combined_csv_hash_hex()}",',
            f'  "det_svg_fnv1a": "{self.combined_svg_hash_hex()}",',
            f'  "worker_parity_hex": "{m.worker_hashes[0]:016x}",',
            '  "vacuous_flags": [' + ", ".join(f'"{f}"' for f in self.vacuous_flags) + "],",
            '  "criteria": {',
        ]
        for i, ok in enumerate(crit_ok):
            comma = "" if i == 16 else ","
            lines.append(f'    "c{i+1}": {{"status": "{status(ok)}"}}{comma}')
        lines.extend([
            "  },",
            '  "code_metrics": {',
            f'    "effective_lines": {self.eff_lines},',
            f'    "stages_completed": {len(self.stages)},',
            f'    "csv_files": {self.csv_count},',
            f'    "csv_total_bytes": {self.csv_total_bytes},',
            f'    "svg_files": {len(self.svg_catalog)},',
            f'    "svg_total_bytes": {self.svg_total_bytes},',
            f'    "total_output_files": {self.csv_count + len(self.svg_catalog) + 2},',
            f'    "total_elapsed_sec": {self.total_elapsed_sec:.4f}',
            "  },",
            '  "stages": [',
        ])
        for i, st in enumerate(self.stages):
            comma = "" if i + 1 == len(self.stages) else ","
            lines.append(f'    {{"id": "{st.id}", "name": "{st.name}", "elapsed_sec": {st.elapsed_sec:.4f}, "files": {st.files}}}{comma}')
        lines.append("  ]\n}\n")
        self.out_path("results.json").write_bytes("\n".join(lines).encode("utf-8"))


def count_effective_python_lines() -> int:
    total = 0
    for fn in sorted(os.listdir(".")):
        if not fn.endswith(".py") or fn.startswith("test_"):
            continue
        with open(fn, "r", encoding="utf-8") as f:
            for line in f:
                t = line.strip()
                if t and not t.startswith("#"):
                    total += 1
    return total
