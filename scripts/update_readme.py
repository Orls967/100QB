#!/usr/bin/env python
"""Regenerasi tabel progres di README.md dari isi folder ``days/``.

Metadata tiap notebook dibaca dari ``notebook.metadata["qb100"]`` (diisi oleh
``new_day.py``); bila tidak ada, jatuh balik ke informasi dari nama file.
Tabel ditulis di antara marker ``<!-- PROGRESS:START -->`` dan ``<!-- PROGRESS:END -->``.

Contoh:
    python scripts/update_readme.py           # tulis ke README.md
    python scripts/update_readme.py --check   # exit 1 bila README belum up to date
    python scripts/update_readme.py --dry-run # tampilkan tabel tanpa menulis
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path

import nbformat

ROOT = Path(__file__).resolve().parents[1]
DAYS_DIR = ROOT / "days"
LANG_DIRS = tuple(f"projects/{name}" for name in ("rust", "go", "typescript", "ts", "cpp", "c", "ruby", "python"))
README = ROOT / "README.md"
BASELINE_TOTAL = 200  # target sesi; fase 1 (001-100) selesai, sekarang diperluas ke 200QB
FIRST_SHOWN = 101  # sesi 001-100 sudah dirangkum di docs/REKAP_100QB.md, tabel README mulai dari sini
TOTAL_DAYS = BASELINE_TOTAL

START = "<!-- PROGRESS:START -->"
END = "<!-- PROGRESS:END -->"
DAY_FILE_RE = re.compile(r"^day(\d{3})([a-z])?_(quant|sim)_(.+)\.ipynb$")


def _normalize_session(raw: str | None) -> str:
    """Sesi pertama hari = 'a'; metadata lama ('' atau None) dibaca sebagai 'a'."""
    return "a" if not raw else str(raw).lower()


def _session_rank(session: str | None) -> int:
    if not session:
        return 0
    return ord(session.lower()) - ord("a")


def collect_days(
    days_dir: Path = DAYS_DIR,
    lang_roots: list[Path] | None = None,
) -> list[dict]:
    """Kumpulkan metadata semua notebook harian dan modul bahasa lain, urut (day, session)."""
    rows = []
    if days_dir.exists():
        for path in sorted(days_dir.glob("day*.ipynb")):
            m = DAY_FILE_RE.match(path.name)
            if not m:
                continue
            meta = {}
            try:
                meta = nbformat.read(path, as_version=4).metadata.get("qb100", {}) or {}
            except Exception as exc:  # notebook rusak tidak boleh menggagalkan tabel
                print(f"Peringatan: gagal membaca {path.name}: {exc}", file=sys.stderr)
            day = int(meta.get("day") or m.group(1))
            raw_sess = meta.get("session") if meta.get("session") is not None else (m.group(2) or "")
            session = _normalize_session(raw_sess)
            if "topic_no" in meta:
                raw_tno = meta["topic_no"]
                topic_no = None if raw_tno in (None, "bonus") else int(raw_tno)
            else:
                topic_no = day
            rows.append(
                {
                    "day": day,
                    "session": session,
                    "topic_no": topic_no,
                    "type": meta.get("type") or m.group(3),
                    "language": meta.get("language") or "python",
                    "topic": meta.get("topic") or m.group(4).replace("-", " ").title(),
                    "date": meta.get("date") or "-",
                    "file": path.relative_to(ROOT).as_posix(),
                }
            )

    if lang_roots is None:
        lang_roots = [ROOT / name for name in LANG_DIRS] if days_dir == DAYS_DIR else []
    for lang_dir in lang_roots:
        if not lang_dir.exists():
            continue
        for meta_path in sorted(lang_dir.glob("*/meta.json")):
            try:
                meta = json.loads(meta_path.read_text(encoding="utf-8"))
            except Exception as exc:
                print(f"Peringatan: gagal membaca {meta_path}: {exc}", file=sys.stderr)
                continue
            day = int(meta["day"])
            raw_sess = meta.get("session") or ""
            session = _normalize_session(raw_sess)
            raw_tno = meta.get("topic_no")
            topic_no = None if raw_tno in (None, "bonus") else int(raw_tno)
            link = meta.get("link") or meta_path.parent.relative_to(ROOT).as_posix()
            rows.append(
                {
                    "day": day,
                    "session": session,
                    "topic_no": topic_no,
                    "type": meta.get("type", "quant"),
                    "language": meta.get("language") or lang_dir.name,
                    "topic": meta.get("topic", meta_path.parent.name),
                    "date": meta.get("date", "-"),
                    "file": link,
                }
            )

    return sorted(rows, key=lambda r: (r["day"], _session_rank(r["session"]), r["file"]))


def render_table(rows: list[dict], total: int = BASELINE_TOTAL, first_shown: int = FIRST_SHOWN) -> str:
    """Render ringkasan + tabel markdown progres (string kosong bila belum ada notebook)."""
    if not rows:
        return ""
    type_counts = Counter(str(r.get("type") or "unknown") for r in rows)
    counts_summary = " · ".join(f"{kind}: {type_counts[kind]}" for kind in sorted(type_counts))
    done = len(rows)
    pct = round(100 * done / total) if total else 0
    lines = [
        f"**Progres: {done}/{total} sesi ({pct}%)** · {counts_summary}",
        "",
        "Sesi 001–100 sudah selesai dan dirangkum di [docs/REKAP_100QB.md](docs/REKAP_100QB.md); tabel di bawah mulai dari sesi 101.",
        "",
        "| Hari | No. Sesi | Jenis | Bahasa | Topik | Tanggal | Notebook / Kode |",
        "|:----:|:--------:|:-----:|:------:|-------|---------|-----------------|",
    ]
    for idx, r in enumerate(rows, start=1):
        if idx < first_shown:
            continue
        topic = str(r["topic"]).replace("|", "\\|")
        day_label = f"{r['day']}{r.get('session', '')}"
        sess_no = f"{idx:03d}"
        lang = r.get("language") or "python"
        lines.append(
            f"| {day_label} | {sess_no} | `{r['type']}` | `{lang}` | {topic} | {r['date']} | "
            f"[{Path(r['file']).name}]({r['file']}) |"
        )
    return "\n".join(lines)


def replace_block(text: str, block: str) -> str:
    """Ganti isi di antara marker START/END dengan ``block``."""
    pattern = re.compile(re.escape(START) + r".*?" + re.escape(END), re.DOTALL)
    if not pattern.search(text):
        raise ValueError(f"Marker {START} / {END} tidak ditemukan di README.md")
    body = f"\n{block}\n" if block else "\n"
    return pattern.sub(lambda _: f"{START}{body}{END}", text, count=1)


def main(argv=None) -> int:
    p = argparse.ArgumentParser(description="Regenerasi tabel progres di README.md.")
    p.add_argument("--readme", type=Path, default=README, help="path README (default: README.md)")
    p.add_argument("--check", action="store_true", help="exit 1 bila README belum up to date")
    p.add_argument("--dry-run", action="store_true", help="cetak tabel tanpa menulis file")
    args = p.parse_args(argv)

    rows = collect_days()
    block = render_table(rows)
    if args.dry_run:
        print(block)
        return 0

    old = args.readme.read_text(encoding="utf-8")
    try:
        new = replace_block(old, block)
    except ValueError as exc:
        print(exc, file=sys.stderr)
        return 2

    if args.check:
        if new != old:
            print("README.md belum up to date. Jalankan: python scripts/update_readme.py")
            return 1
        print("README.md sudah up to date.")
        return 0

    if new != old:
        args.readme.write_text(new, encoding="utf-8")
        print(f"README.md diperbarui ({len(rows)} notebook).")
    else:
        print(f"README.md sudah up to date ({len(rows)} notebook).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
