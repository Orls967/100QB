#!/usr/bin/env python3
"""Bangun lapisan data JSON dan salinan SVG aman untuk Buku Arsip 100QB."""

from __future__ import annotations

import argparse
import json
import re
import shutil
import subprocess
import sys
import unicodedata
import xml.etree.ElementTree as ET
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Iterator

SCHEMA_VERSION = 1
REPO_URL = "https://github.com/Orls967/100QB"
TARGET_SESSIONS = 200
MAX_SVG_BYTES = 60 * 1024
MAX_TOTAL_FIG_BYTES = 25 * 1024 * 1024
VALID_BOOKS = ("quant", "sim")
CRIT_STATUSES = ("tercapai", "sebagian", "gagal", "hampa", "unknown")
HYP_STATUSES = ("didukung", "terbantah", "tidak_teruji", "unknown")
LANG_DIRS = ("rust", "go", "typescript", "ts", "cpp", "c", "ruby", "python")

ID_RE = re.compile(r"^\d{3}[a-z]$")
DAY_SESS_RE = re.compile(r"^(\d+)([a-z])$")
NB_RE = re.compile(r"^day(\d{3})([a-z])?_(quant|sim)_(.+)\.ipynb$")
PERCENT_RE = re.compile(r"\d\s*%")
EMOJI_RE = re.compile("[\U0001F300-\U0001FAFF\U00002600-\U000027BF\U0001F1E0-\U0001F1FF\uFE0F]")
FORBIDDEN_WORDS = (
    "menarik", "menakjubkan", "revolusioner", "canggih", "inovatif", "komprehensif",
    "holistik", "sinergi", "memanfaatkan kekuatan", "dunia yang terus berubah",
    "fascinating", "cutting-edge", "revolutionary", "innovative", "comprehensive",
    "holistic", "synergy", "leverage", "delve", "tapestry", "landscape",
    "in today's world", "seamless", "powerful", "robust",
)
FORBIDDEN_PATTERNS = (
    re.compile(r"\btidak hanya\b.*\btetapi juga\b", re.I | re.S),
    re.compile(r"\bnot only\b.*\bbut also\b", re.I | re.S),
)
FORBIDDEN_WORD_RES = tuple((w, re.compile(rf"\b{re.escape(w)}\b", re.I)) for w in FORBIDDEN_WORDS)
DUR_RES = (
    (re.compile(r"^\s*([0-9]+)\s*m(?:in)?\s*([0-9]+(?:\.[0-9]+)?)\s*s(?:ec)?\s*$", re.I), lambda m: int(m.group(1)) * 60.0 + float(m.group(2))),
    (re.compile(r"^\s*([0-9]+(?:\.[0-9]+)?)\s*ms\s*$", re.I), lambda m: float(m.group(1)) / 1000.0),
    (re.compile(r"^\s*([0-9]+(?:\.[0-9]+)?)\s*s(?:ec(?:onds?)?)?\s*$", re.I), lambda m: float(m.group(1))),
)
CRIT_MAP = {
    "vacuous": "hampa", "hampa": "hampa", "sebagian": "sebagian", "partial": "sebagian",
    "tercapai": "tercapai", "pass": "tercapai", "passed": "tercapai", "true": "tercapai", "ok": "tercapai",
    "gagal": "gagal", "fail": "gagal", "failed": "gagal", "false": "gagal", "belum tercapai": "gagal",
}
HYP_MAP = {
    "didukung": "didukung", "supported": "didukung", "corroborated": "didukung",
    "pass": "didukung", "passed": "didukung", "true": "didukung", "ok": "didukung",
    "terbantah": "terbantah", "refuted": "terbantah", "rejected": "terbantah",
    "fail": "terbantah", "failed": "terbantah", "false": "terbantah", "not_supported": "terbantah",
    "tidak_teruji": "tidak_teruji", "tidak teruji": "tidak_teruji",
    "untested": "tidak_teruji", "vacuous": "tidak_teruji", "hampa": "tidak_teruji", "skipped": "tidak_teruji",
}


@dataclass(frozen=True)
class RawRow:
    sid: str
    day: int
    session: str
    readme_no: int
    book: str
    language: str
    title_id: str
    date: str | None
    project_path: str | None
    extra_warnings: tuple[str, ...] = ()


@dataclass
class BuildOutcome:
    index: dict[str, Any]
    sessions: dict[str, dict[str, Any]]
    fig_copies: list[tuple[Path, str, int]]
    errors: list[str] = field(default_factory=list)
    warnings: list[str] = field(default_factory=list)


def _dump_json(obj: Any) -> str:
    return json.dumps(obj, ensure_ascii=False, sort_keys=True, indent=1) + "\n"


def _load_json(path: Path) -> Any:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        return None


def _fold_sort_key(text: str) -> str:
    return "".join(c for c in unicodedata.normalize("NFKD", text) if not unicodedata.combining(c)).casefold()


def _git_info(root: Path, global_warnings: list[str]) -> tuple[str | None, list[str]]:
    out: list[tuple[bool, str]] = []
    for args in (["rev-parse", "HEAD"], ["ls-files"]):
        try:
            p = subprocess.run(["git", *args], cwd=root, capture_output=True, text=True, check=False)
            out.append((p.returncode == 0, p.stdout))
        except OSError:
            out.append((False, ""))
    if not out[0][0] or not out[1][0]:
        global_warnings.append("git tidak tersedia; source_commit diset null")
        return None, []
    sha = out[0][1].strip()
    svgs = sorted(l.strip() for l in out[1][1].splitlines() if l.strip().lower().endswith(".svg"))
    return (sha if len(sha) == 40 else None), svgs


def _clean_cell(cell: str) -> str:
    val = cell.strip()
    if len(val) >= 2 and val[0] == "`" and val[-1] == "`":
        val = val[1:-1].strip()
    return val.replace("\\|", "|")


def _iter_table_rows(text: str) -> Iterator[tuple[int, str, str, list[str]]]:
    for line in text.splitlines():
        if not line.startswith("|"):
            continue
        parts = [p.strip() for p in line.strip().strip("|").split("|")]
        if len(parts) < 7 or parts[0].startswith(":") or parts[0].lower().startswith("hari"):
            continue
        if m := DAY_SESS_RE.match(parts[0].lower()):
            day, sess = int(m.group(1)), m.group(2)
            yield day, sess, f"{day:03d}{sess}", parts


def _read_readme_rows(root: Path, errors: list[str]) -> tuple[list[RawRow], bool]:
    readme = root / "README.md"
    if not readme.exists():
        errors.append("README.md tidak ditemukan")
        return [], False
    text = readme.read_text(encoding="utf-8")
    bm = re.search(r"<!-- PROGRESS:START -->(.*?)<!-- PROGRESS:END -->", text, re.S)
    section = bm.group(1) if bm else text
    has_rekap = "docs/REKAP_100QB.md" in section and (root / "docs/REKAP_100QB.md").exists()
    rows, seen = [], set()
    for day, sess, sid, parts in _iter_table_rows(section):
        if sid in seen:
            errors.append(f"id sesi ganda di README.md: {sid}")
            continue
        seen.add(sid)
        try:
            readme_no = int(parts[1])
        except ValueError:
            errors.append(f"nomor sesi tidak valid di README.md untuk {sid}: {parts[1]!r}")
            continue
        book = _clean_cell(parts[2]).lower()
        if book not in VALID_BOOKS:
            errors.append(f"tipe sesi tidak valid di README.md untuk {sid}: {book!r}")
            continue
        dr = _clean_cell(parts[5])
        lm = re.search(r"\[[^\]]*\]\(([^)]+)\)", parts[6])
        rows.append(RawRow(sid, day, sess, readme_no, book, _clean_cell(parts[3]) or "unknown", _clean_cell(parts[4]), None if dr in ("", "-", "—") else dr, lm.group(1).strip() if lm else None))
    return rows, has_rekap


def _scan_local_assets(root: Path) -> tuple[dict[str, list[tuple[str, dict[str, Any]]]], dict[str, str]]:
    metas: dict[str, list[tuple[str, dict[str, Any]]]] = {}
    for lang in LANG_DIRS:
        ld = root / "projects" / lang
        if not ld.exists():
            continue
        for mp in sorted(ld.glob("*/meta.json")):
            data = _load_json(mp)
            if isinstance(data, dict) and "day" in data:
                sid = f"{int(data['day']):03d}{str(data.get('session') or 'a').lower()}"
                metas.setdefault(sid, []).append((str(data.get("link") or mp.parent.relative_to(root).as_posix()), data))
    nbs: dict[str, str] = {}
    if (days_dir := root / "days").exists():
        for nb in sorted(days_dir.glob("day*.ipynb")):
            if m := NB_RE.match(nb.name):
                nbs[f"{int(m.group(1)):03d}{(m.group(2) or 'a').lower()}"] = nb.relative_to(root).as_posix()
    return metas, nbs


def _read_rekap_rows(root: Path, readme_sids: set[str], metas: dict[str, list[tuple[str, dict[str, Any]]]], nbs: dict[str, str], errors: list[str]) -> tuple[list[RawRow], int]:
    grouped: dict[str, list[tuple[int, int, str, str, str, str]]] = {}
    raw_count = 0
    for day, sess, sid, parts in _iter_table_rows((root / "docs/REKAP_100QB.md").read_text(encoding="utf-8")):
        if sid in readme_sids:
            continue
        try:
            no = int(parts[1])
        except ValueError:
            errors.append(f"nomor sesi tidak valid di REKAP_100QB.md untuk {sid}")
            continue
        book = _clean_cell(parts[2]).lower()
        if book not in VALID_BOOKS:
            errors.append(f"tipe sesi tidak valid di REKAP_100QB.md untuk {sid}: {book!r}")
            continue
        raw_count += 1
        grouped.setdefault(sid, []).append((no, day, sess, book, _clean_cell(parts[3]), _clean_cell(parts[4])))

    rows: list[RawRow] = []
    for sid, entries in sorted(grouped.items()):
        entries_sorted = sorted(entries, key=lambda e: e[0])
        no, day, sess, book, lang, title = entries_sorted[-1]
        warns: list[str] = []
        if len(entries_sorted) > 1:
            langs = [e[4] for e in entries_sorted]
            if any("+" in x for x in langs):
                lang = next(x for x in reversed(langs) if "+" in x)
                warns.append(f"entri ganda REKAP_100QB digabung (notebook pendamping + proyek poliglot: {', '.join(langs)})")
            else:
                lang = "+".join(dict.fromkeys(langs))
                warns.append(f"entri ganda REKAP_100QB digabung lintas bahasa ({lang})")

        proj_path, date, meta_list = None, None, metas.get(sid, [])
        if meta_list:
            proj_path, md = meta_list[0]
            if md.get("topic"):
                title = str(md["topic"])
            if len(meta_list) > 1 and title.endswith(")"):
                title = re.sub(r"\s*\([^)]+\)\s*$", "", title)
            dr = str(md.get("date") or "").strip()
            date = None if dr in ("", "-", "—") else dr
        elif sid in nbs:
            proj_path = nbs[sid]
            nb_raw = _load_json(root / proj_path)
            nb_meta = nb_raw.get("metadata", {}).get("qb100", {}) if isinstance(nb_raw, dict) else {}
            if isinstance(nb_meta, dict):
                if nb_meta.get("topic"):
                    title = str(nb_meta["topic"])
                dr = str(nb_meta.get("date") or "").strip()
                date = None if dr in ("", "-", "—") else dr
        rows.append(RawRow(sid, day, sess, no, book, lang, title, date, proj_path, tuple(warns)))
    return rows, raw_count


def _derive_name(title: str, proj_path: str | None) -> str:
    for sep, max_words in ((":", 3), ("—", 2)):
        if sep in title:
            prefix = re.sub(r"\s*\([^)]*\)\s*$", "", title.split(sep, 1)[0]).strip()
            if prefix and len(prefix.split()) <= max_words:
                return prefix
    if proj_path:
        slug = Path(proj_path).stem if proj_path.endswith(".ipynb") else Path(proj_path).name
        slug = re.sub(r"_(?:c|cpp|go|rs|rust|py|python|ts|ruby)$", "", re.sub(r"^day\d{3}[a-z]?_(?:quant_|sim_)?", "", slug))
        if token := re.split(r"[_-]+", slug)[0]:
            for word in re.findall(r"[A-Za-z0-9-]+", title):
                if word.lower().replace("-", "") == token.lower() and not word.islower():
                    return word
            return token.capitalize() if token.islower() else token
    return (re.sub(r"[^A-Za-z0-9-]+", "", title.split()[0]) if title.split() else "") or "Session"


def _normalize_status(raw: Any, table: dict[str, str], t_val: str, f_val: str) -> tuple[str, str]:
    if isinstance(raw, bool):
        return (t_val if raw else f_val), ("true" if raw else "false")
    if raw is None:
        return "unknown", "null"
    s = str(raw).strip()
    return table.get(s.lower(), "unknown"), s


def _parse_runtime(data: dict[str, Any], warnings: list[str]) -> float | None:
    def _coerce(val: Any, unit: str = "s") -> float | None:
        if isinstance(val, bool):
            return None
        if isinstance(val, (int, float)):
            return round(float(val) / (1000.0 if unit == "ms" else 1.0), 6)
        if isinstance(val, str):
            for rx, fn in DUR_RES:
                if m := rx.match(val):
                    return round(fn(m), 6)
            warnings.append(f"format runtime tidak dikenali: {val!r}")
        return None

    rt = data.get("runtime")
    keys = (("elapsed_sec", "s"), ("elapsed_seconds", "s"), ("runtime_seconds", "s"), ("total_sec", "s"), ("elapsed_ms", "ms"))
    if isinstance(rt, dict):
        for k, u in keys:
            if k in rt:
                return _coerce(rt[k], u)
    elif rt is not None:
        return _coerce(rt, "s")
    for k, u in keys:
        if k in data:
            return _coerce(data[k], u)
    for k, u in (("timings_seconds", "s"), ("timings_sec", "s"), ("timingsSec", "s"), ("timings_ms", "ms"), ("timings", "s")):
        if isinstance(val := data.get(k), dict):
            for tk in ("total", "total_sec", "total_ms", "elapsed"):
                if tk in val and isinstance(val[tk], (int, float)) and not isinstance(val[tk], bool):
                    return _coerce(val[tk], "ms" if "ms" in tk or u == "ms" else "s")
            if nums := [v for v in val.values() if isinstance(v, (int, float)) and not isinstance(v, bool)]:
                return _coerce(sum(nums), u)
    return None


def _parse_scenarios(data: dict[str, Any]) -> int | None:
    for ck in ("counts", "scale"):
        if isinstance(sub := data.get(ck), dict):
            for k in ("scenario_rows", "scenarios", "scenarios_run", "total_grid_scenarios", "scenario_csvs"):
                if isinstance(v := sub.get(k), int) and not isinstance(v, bool):
                    return v
    for k in ("scenarios", "total_scenarios", "n_paths"):
        if isinstance(v := data.get(k), int) and not isinstance(v, bool):
            return v
    return None


def _extract_criteria(data: dict[str, Any]) -> list[dict[str, str]]:
    pairs: list[tuple[str, str, Any]] = []
    if "criteria" in data:
        crit = data["criteria"]
        if isinstance(crit, list):
            for idx, item in enumerate(crit, start=1):
                if isinstance(item, dict):
                    code = str(item.get("id") or item.get("code") or f"C{idx:02d}")
                    pairs.append((code, str(item.get("description") or item.get("name") or item.get("note") or code), item["status"] if "status" in item else item.get("passed", item.get("pass"))))
        elif isinstance(crit, dict):
            for k, v in crit.items():
                if not k.startswith("all_") and k not in ("note", "disclaimer", "summary"):
                    if isinstance(v, dict):
                        pairs.append((str(v.get("id") or k), str(v.get("description") or v.get("name") or k), v["status"] if "status" in v else v.get("passed", v.get("pass"))))
                    else:
                        pairs.append((k, k, v))
    elif isinstance(ac := data.get("acceptance_criteria"), dict):
        by_pfx = {k[:-7]: v for k, v in ac.items() if k.endswith("_status") and isinstance(v, str)}
        for k, v in ac.items():
            if not k.endswith(("_status", "_note")) and not k.startswith("all_") and k not in ("note", "disclaimer"):
                m = re.match(r"^(c\d+[a-z]?)(?:_|$)", k, re.I)
                pairs.append((m.group(1).upper() if m else k, k, by_pfx.get(m.group(1), v) if m else v))
    else:
        for k, v in data.items():
            if re.match(r"^C\d+", k):
                pairs.append((k.split("_", 1)[0], str(v.get("description") or v.get("name") or k) if isinstance(v, dict) else k, v.get("status", v.get("passed")) if isinstance(v, dict) else v))
    return [{"code": c, "name": n, "status": s, "status_raw": r} for c, n, raw in pairs for s, r in [_normalize_status(raw, CRIT_MAP, "tercapai", "gagal")]]


def _extract_hypotheses(data: dict[str, Any]) -> list[dict[str, str]]:
    raw_h, items = data.get("hypotheses"), []
    if isinstance(raw_h, list):
        for idx, it in enumerate(raw_h, start=1):
            if isinstance(it, dict):
                hid = str(it.get("id") or f"H{idx}")
                raw = next((it[sk] for sk in ("status", "supported", "corroborated", "passed", "ok", "pass") if sk in it), None)
                items.append((hid.split("_", 1)[0], str(it.get("description") or it.get("scope") or it.get("detail") or hid), raw, bool(it.get("vacuous", False))))
    elif isinstance(raw_h, dict):
        for k, v in raw_h.items():
            if k in ("z_crit_bonf", "m_tests", "placebo_ok"):
                continue
            raw = next((v[sk] for sk in ("status", "supported", "corroborated", "passed", "ok", "pass") if sk in v), None) if isinstance(v, dict) else v
            items.append((k.split("_", 1)[0].upper(), k, raw, bool(v.get("vacuous", False)) if isinstance(v, dict) else False))
    return [
        {"code": c, "name": n, "status": st, "status_raw": rs}
        for c, n, raw, vac in items
        for st, rs in [("tidak_teruji", "vacuous") if vac else _normalize_status(raw, HYP_MAP, "didukung", "terbantah")]
    ]


def _extract_quant_anchors(data: dict[str, Any]) -> list[dict[str, Any]]:
    src = next((data[k] for k in ("anchors", "part1_anchors", "exact_anchors", "part1_exact_anchors_and_verification") if isinstance(data.get(k), dict)), {})
    anchors: list[dict[str, Any]] = []
    for k, v in sorted(src.items()):
        if isinstance(v, (int, float)) and not isinstance(v, bool):
            anchors.append({"name": k, "value": float(v)})
        elif isinstance(v, dict):
            for sk, sv in sorted(v.items()):
                if isinstance(sv, (int, float)) and not isinstance(sv, bool):
                    anchors.append({"name": f"{k}.{sk}", "value": float(sv)})
                    break
    return anchors[:12]


def _extract_concept_code(root: Path, book: str, proj_path: str | None, doc_path: str | None) -> str | None:
    pfx = "S" if book == "sim" else "Q"
    pat, explicit = re.compile(rf"\b({pfx}\d{{2}})\b"), re.compile(rf"(?:Konsep|Concept|Kode)\s*[:#]?\s*`?({pfx}\d{{2}})`?", re.I)
    texts = [(root / rel).read_text(encoding="utf-8", errors="ignore")[:lim] for rel, lim in ((f"{proj_path}/SPEC.md" if proj_path else None, 2000), (doc_path, 2500)) if rel and (root / rel).is_file()]
    for txt in texts:
        if m := explicit.search(txt):
            return m.group(1)
    for txt in texts:
        if len(found := sorted(set(pat.findall(txt)))) == 1:
            return found[0]
    return None


def _check_doc_discrepancy(root: Path, doc_path: str | None, crit_summary: dict[str, int], warnings: list[str]) -> None:
    if not doc_path or sum(crit_summary.values()) == 0 or not (root / doc_path).is_file():
        return
    sec7 = re.search(r"^##\s+7\.\s+.*?(?=^##\s+8\.)", (root / doc_path).read_text(encoding="utf-8", errors="ignore"), flags=re.M | re.S)
    raw_statuses = re.findall(r"^\|\s*[^|]+\|\s*`([^`]+)`\s*\|", sec7.group(0), flags=re.M) if sec7 else []
    if not raw_statuses:
        return
    doc_counts = {k: 0 for k in CRIT_STATUSES}
    for st in raw_statuses:
        doc_counts[_normalize_status(st, CRIT_MAP, "tercapai", "gagal")[0]] += 1
    if doc_counts != crit_summary:
        warnings.append(f"status kriteria di dokumen berbeda dari results.json (doc={doc_counts}, results={crit_summary}); dipakai results.json")


def _is_safe_svg(svg_path: Path, warnings: list[str]) -> bool:
    try:
        elem = ET.fromstring(svg_path.read_bytes())
    except (OSError, ET.ParseError):
        warnings.append(f"SVG tidak valid XML, dilewati: {svg_path.name}")
        return False
    for node in elem.iter():
        if node.tag.rsplit("}", 1)[-1].lower() == "script":
            warnings.append(f"SVG mengandung <script>, dibuang: {svg_path.name}")
            return False
        for attr, val in node.attrib.items():
            aname = attr.rsplit("}", 1)[-1].lower()
            if aname.startswith("on") or (aname == "href" and val.strip().lower().startswith("javascript:")):
                warnings.append(f"SVG mengandung atribut tidak aman {aname}, dibuang: {svg_path.name}")
                return False
    return True


def _select_svgs(root: Path, sid: str, proj_path: str | None, tracked_svgs: list[str], warnings: list[str]) -> list[tuple[Path, str, int]]:
    prefixes = [f"outputs/day{sid}/", f"outputs/figures/day{sid}_"] + ([f"{proj_path.rstrip('/')}/"] if proj_path and not proj_path.endswith(".ipynb") else [])
    chosen: list[tuple[Path, str, int]] = []
    for rel in tracked_svgs:
        if len(chosen) >= 2:
            break
        if any(rel.startswith(p) for p in prefixes) and (full := root / rel).is_file() and (sz := full.stat().st_size) <= MAX_SVG_BYTES and _is_safe_svg(full, warnings):
            chosen.append((full, rel, sz))
    return chosen


def validate_summary_text(sid: str, field_name: str, text: str) -> list[str]:
    errs: list[str] = []
    if not (180 <= len(text) <= 520):
        errs.append(f"summaries[{sid}].{field_name}: panjang {len(text)} di luar 180-520 karakter")
    cleaned = re.sub(r"\b(?:e\.g|i\.e|vs|dst|dkk|dr|prof|mr|mrs|ms)\.", "ABBR", text, flags=re.I)
    sc = len([p for p in re.split(r"[.!?]+", re.sub(r"\d+\.\d+", "NUM", cleaned)) if p.strip()])
    if not (2 <= sc <= 4):
        errs.append(f"summaries[{sid}].{field_name}: jumlah kalimat {sc} di luar 2-4")
    if "!" in text or "?" in text:
        errs.append(f"summaries[{sid}].{field_name}: mengandung tanda seru atau tanya")
    if EMOJI_RE.search(text):
        errs.append(f"summaries[{sid}].{field_name}: mengandung emoji")
    if PERCENT_RE.search(text):
        errs.append(f"summaries[{sid}].{field_name}: mengandung angka persen")
    errs.extend(f"summaries[{sid}].{field_name}: mengandung kata terlarang '{w}'" for w, rx in FORBIDDEN_WORD_RES if rx.search(text))
    errs.extend(f"summaries[{sid}].{field_name}: mengandung pola terlarang" for pat in FORBIDDEN_PATTERNS if pat.search(text))
    return errs


def _load_summaries(root: Path, valid_ids: set[str], errors: list[str]) -> dict[str, dict[str, str]]:
    path = root / "site/content/summaries.json"
    if not path.exists():
        return {}
    raw = _load_json(path)
    if not isinstance(raw, dict) or raw.get("schema_version") != SCHEMA_VERSION or not isinstance(raw.get("sessions"), dict):
        errors.append("summaries.json tidak valid atau tidak sesuai skema (schema_version=1, sessions=dict)")
        return {}
    entries: dict[str, dict[str, str]] = {}
    for sid, entry in raw["sessions"].items():
        if sid not in valid_ids:
            errors.append(f"summaries.json memuat id tidak dikenal README: {sid}")
            continue
        if not isinstance(entry, dict):
            errors.append(f"summaries.json[{sid}] bukan objek")
            continue
        for req in ("title_en", "summary_id", "summary_en"):
            if not isinstance(entry.get(req), str) or not entry[req].strip():
                errors.append(f"summaries.json[{sid}].{req} wajib string non-kosong")
        for f in ("summary_id", "summary_en"):
            if isinstance(entry.get(f), str):
                errors.extend(validate_summary_text(sid, f, entry[f]))
        entries[sid] = entry
    return entries


def _validate_schema(index: dict[str, Any], sessions: dict[str, dict[str, Any]]) -> list[str]:
    errs = [f"index.json kehilangan kunci wajib: {k}" for k in ("schema_version", "source_commit", "repo_url", "counts", "books", "glossary", "languages") if k not in index]
    if index.get("schema_version") != SCHEMA_VERSION:
        errs.append("index.json schema_version != 1")
    c = index.get("counts", {})
    if c.get("total") != c.get("quant", 0) + c.get("sim", 0):
        errs.append("index.json counts.total tidak sama dengan quant + sim")
    re_cnt = c.get("readme_entries")
    if not isinstance(re_cnt, int) or isinstance(re_cnt, bool) or re_cnt < c.get("total", 0):
        errs.append("index.json counts.readme_entries tidak valid")
    req_s = ("schema_version", "id", "book", "day", "session", "readme_no", "name", "title", "summary", "language", "date", "concept_code", "paths", "urls", "run", "criteria", "criteria_summary", "hypotheses", "figures", "warnings")
    for sid, s in sessions.items():
        if not ID_RE.match(sid):
            errs.append(f"format id tidak sah: {sid}")
        errs.extend(f"sessions/{sid}.json kehilangan kunci wajib: {k}" for k in req_s if k not in s)
        if s.get("book") not in VALID_BOOKS:
            errs.append(f"sessions/{sid}.json book tidak sah: {s.get('book')!r}")
        if (s.get("book") == "quant") != ("quant" in s):
            errs.append(f"sessions/{sid}.json kunci 'quant' tidak sesuai buku {s.get('book')!r}")
        errs.extend(f"sessions/{sid}.json status kriteria tidak sah: {x.get('status')!r}" for x in s.get("criteria", []) if x.get("status") not in CRIT_STATUSES)
        errs.extend(f"sessions/{sid}.json status hipotesis tidak sah: {x.get('status')!r}" for x in s.get("hypotheses", []) if x.get("status") not in HYP_STATUSES)
    return errs


def build_all(root: Path) -> BuildOutcome:
    errors, global_warnings = [], []
    sha, tracked_svgs = _git_info(root, global_warnings)
    readme_rows, has_rekap = _read_readme_rows(root, errors)
    metas, nbs = _scan_local_assets(root)
    rekap_rows, rekap_raw_count = _read_rekap_rows(root, {r.sid for r in readme_rows}, metas, nbs, errors) if has_rekap else ([], 0)
    readme_entries = len(readme_rows) + rekap_raw_count
    all_rows = sorted(readme_rows + rekap_rows, key=lambda r: (r.day, r.session))

    summaries = _load_summaries(root, {r.sid for r in all_rows}, errors)
    exp_dir = root / "docs/project-explanations"
    sessions_out: dict[str, dict[str, Any]] = {}
    per_sess_svgs: dict[str, list[tuple[Path, str, int]]] = {}
    all_warnings = list(global_warnings)

    for row in all_rows:
        warns = list(row.extra_warnings)
        proj_path = row.project_path if (row.project_path and (root / row.project_path).exists()) else None
        if not proj_path:
            warns.append(f"folder proyek tidak ada: {row.project_path}")
        meta_data = _load_json(root / proj_path / "meta.json") if proj_path and (root / proj_path / "meta.json").is_file() else {}
        if not isinstance(meta_data, dict):
            warns.append("meta.json gagal dibaca")
            meta_data = {}

        book = str(meta_data.get("type") or row.book).lower()
        if book not in VALID_BOOKS:
            errors.append(f"tipe tidak sah untuk {row.sid}: {book!r}")
            continue
        doc_matches = sorted(exp_dir.glob(f"day{row.sid}_*.md")) if exp_dir.exists() else []
        doc_path = doc_matches[0].relative_to(root).as_posix() if doc_matches else None
        if not doc_path:
            warns.append("dokumen penjelasan tidak ada")

        res_rel: str | None = f"outputs/day{row.sid}/results.json"
        res_data = _load_json(root / res_rel) if (root / res_rel).is_file() else None
        if res_data is None:
            warns.append("results.json gagal dibaca" if (root / res_rel).is_file() else "results.json tidak ada")
            if not (root / res_rel).is_file():
                res_rel = None

        criteria = _extract_criteria(res_data) if isinstance(res_data, dict) else []
        crit_summary = {k: sum(1 for c in criteria if c["status"] == k) for k in CRIT_STATUSES}
        _check_doc_discrepancy(root, doc_path, crit_summary, warns)
        run_info = (
            {"completed": res_data["run_completed_without_errors"] if isinstance(res_data.get("run_completed_without_errors"), bool) else True, "runtime_seconds": _parse_runtime(res_data, warns), "scenarios": _parse_scenarios(res_data)}
            if isinstance(res_data, dict)
            else {"completed": False, "runtime_seconds": None, "scenarios": None}
        )
        per_sess_svgs[row.sid] = _select_svgs(root, row.sid, proj_path, tracked_svgs, warns)
        se = summaries.get(row.sid)
        if not se:
            warns.append("ringkasan belum ada di summaries.json")
        proj_url = f"{REPO_URL}/{'blob' if (root / proj_path).is_file() else 'tree'}/main/{proj_path}" if proj_path else None

        rec: dict[str, Any] = {
            "schema_version": SCHEMA_VERSION, "id": row.sid, "book": book, "day": row.day, "session": row.session,
            "readme_no": row.readme_no, "name": _derive_name(row.title_id, proj_path),
            "title": {"id": row.title_id, "en": se["title_en"] if se else None},
            "summary": {"id": se["summary_id"] if se else None, "en": se["summary_en"] if se else None},
            "language": row.language, "date": row.date, "concept_code": _extract_concept_code(root, book, proj_path, doc_path),
            "paths": {"project": proj_path, "doc": doc_path, "results": res_rel},
            "urls": {"project": proj_url, "doc": f"{REPO_URL}/blob/main/{doc_path}" if doc_path else None},
            "run": run_info, "criteria": criteria, "criteria_summary": crit_summary,
            "hypotheses": _extract_hypotheses(res_data) if isinstance(res_data, dict) else [],
            "figures": [], "warnings": warns,
        }
        if book == "quant":
            rec["quant"] = {"anchors": _extract_quant_anchors(res_data) if isinstance(res_data, dict) else []}
        sessions_out[row.sid] = rec
        all_warnings.extend(f"{row.sid}: {w}" for w in warns)

    max_per = 1 if sum(sz for items in per_sess_svgs.values() for _, _, sz in items) > MAX_TOTAL_FIG_BYTES else 2
    fig_copies, books_days, lang_counts, glossary = [], {"quant": {}, "sim": {}}, {}, []
    for sid in sorted(sessions_out, key=lambda k: (sessions_out[k]["day"], sessions_out[k]["session"])):
        rec = sessions_out[sid]
        for idx, (src_full, src_rel, sz) in enumerate(per_sess_svgs.get(sid, [])[:max_per], start=1):
            rel_fig = f"fig/{sid}/{idx}.svg"
            rec["figures"].append({"file": rel_fig, "source": src_rel})
            fig_copies.append((src_full, rel_fig, sz))
        books_days[rec["book"]].setdefault(rec["day"], []).append({
            "id": sid, "day": rec["day"], "session": rec["session"], "readme_no": rec["readme_no"],
            "name": rec["name"], "title": rec["title"], "language": rec["language"],
            "date": rec["date"], "complete": bool(rec["paths"]["project"] and rec["paths"]["results"]),
        })
        lang_counts[rec["language"]] = lang_counts.get(rec["language"], 0) + 1
        glossary.append({"term": rec["name"], "book": rec["book"], "id": sid})

    glossary.sort(key=lambda g: (_fold_sort_key(g["term"]), g["id"]))
    q_n, s_n = sum(len(v) for v in books_days["quant"].values()), sum(len(v) for v in books_days["sim"].values())
    index_out: dict[str, Any] = {
        "schema_version": SCHEMA_VERSION, "source_commit": sha, "repo_url": REPO_URL,
        "counts": {"total": q_n + s_n, "quant": q_n, "sim": s_n, "target": TARGET_SESSIONS, "readme_entries": readme_entries},
        "books": {b: {"days": [{"day": d, "sessions": books_days[b][d]} for d in sorted(books_days[b])]} for b in VALID_BOOKS},
        "glossary": glossary, "languages": dict(sorted(lang_counts.items())),
    }
    errors.extend(_validate_schema(index_out, sessions_out))
    return BuildOutcome(index_out, sessions_out, fig_copies, errors, all_warnings)


def _write_outputs(out_dir: Path, outcome: BuildOutcome) -> None:
    sessions_dir, fig_root = out_dir / "sessions", out_dir.parent / "fig"
    for d in (sessions_dir, fig_root):
        if d.exists():
            shutil.rmtree(d)
    sessions_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "index.json").write_text(_dump_json(outcome.index), encoding="utf-8")
    for sid, rec in sorted(outcome.sessions.items()):
        (sessions_dir / f"{sid}.json").write_text(_dump_json(rec), encoding="utf-8")
    for src_full, rel_fig, _ in outcome.fig_copies:
        dst = out_dir.parent / rel_fig
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(src_full, dst)


def main(argv: list[str] | None = None) -> int:
    default_root = Path(__file__).resolve().parents[1]
    p = argparse.ArgumentParser(description="Bangun lapisan data JSON untuk Buku Arsip 100QB.")
    p.add_argument("--out", type=Path, default=default_root / "site/public/data", help="folder keluaran data JSON")
    p.add_argument("--root", type=Path, default=default_root, help="root direktori repo")
    p.add_argument("--check", action="store_true", help="validasi saja tanpa menulis berkas")
    args = p.parse_args(argv)

    outcome = build_all(args.root.resolve())
    counts = outcome.index["counts"]
    missing_en = sum(1 for s in outcome.sessions.values() if not s["summary"]["en"])
    print(f"sessions: total={counts['total']} quant={counts['quant']} sim={counts['sim']}")
    print(f"warnings: {len(outcome.warnings)}")
    print(f"missing_en_summary: {missing_en}")
    print(f"errors: {len(outcome.errors)}")
    if outcome.errors:
        for err in outcome.errors[:30]:
            print(f"ERROR: {err}", file=sys.stderr)
        return 1
    if not args.check:
        _write_outputs(args.out, outcome)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
