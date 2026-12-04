#!/usr/bin/env python3
"""Pembanding keragaman kode logika antar dua proyek sim C/C++ (baca-saja, untuk SIM-14)."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

SYMBOL_PREFIX_RE = re.compile(r"\b[a-zA-Z]{2,4}_(?=[A-Za-z0-9])")


def extract_normalized_lines(project_dir: Path) -> list[str]:
    """Ambil baris logika src/*.c atau src/*.cpp dengan komentar, spasi, dan prefiks simbol dinormalkan."""
    src_dir = project_dir / "src"
    if not src_dir.is_dir():
        return []
    files = sorted(list(src_dir.glob("*.c")) + list(src_dir.glob("*.cpp")))
    lines: list[str] = []
    for f in files:
        in_block = False
        for raw in f.read_text(encoding="utf-8", errors="ignore").splitlines():
            s = raw.strip()
            if in_block:
                if "*/" in s:
                    s = s.split("*/", 1)[1].strip()
                    in_block = False
                else:
                    continue
            if "/*" in s:
                before, after = s.split("/*", 1)
                if "*/" in after:
                    s = (before + " " + after.split("*/", 1)[1]).strip()
                else:
                    s = before.strip()
                    in_block = True
            if "//" in s:
                s = s.split("//", 1)[0].strip()
            if not s or s in ("{", "}", "};", ");"):
                continue
            norm = SYMBOL_PREFIX_RE.sub("", s)
            norm = re.sub(r"\s+", " ", norm)
            lines.append(norm)
    return lines


def compare_projects(dir_a: Path, dir_b: Path) -> dict[str, float | int]:
    """Hitung persentase baris logika identik dan domain-spesifik untuk dir_a terhadap dir_b."""
    lines_a = extract_normalized_lines(dir_a)
    lines_b = set(extract_normalized_lines(dir_b))
    total_a = len(lines_a)
    if total_a == 0:
        return {"total_lines_a": 0, "identical_lines": 0, "identical_pct": 0.0, "domain_specific_pct": 0.0}
    identical = sum(1 for ln in lines_a if ln in lines_b)
    identical_pct = 100.0 * identical / total_a
    return {
        "total_lines_a": total_a,
        "identical_lines": identical,
        "identical_pct": identical_pct,
        "domain_specific_pct": 100.0 - identical_pct,
    }


def main(argv: list[str] | None = None) -> int:
    p = argparse.ArgumentParser(description="Bandingkan keragaman baris logika dua proyek sim C/C++.")
    p.add_argument("proj_a", type=Path, help="Folder proyek pertama")
    p.add_argument("proj_b", type=Path, help="Folder proyek kedua")
    args = p.parse_args(argv)

    res = compare_projects(args.proj_a.resolve(), args.proj_b.resolve())
    print(
        f"{args.proj_a.name} vs {args.proj_b.name}: "
        f"baris={res['total_lines_a']}, identik={res['identical_lines']} ({res['identical_pct']:.1f}%), "
        f"domain_spesifik={res['domain_specific_pct']:.1f}%"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
