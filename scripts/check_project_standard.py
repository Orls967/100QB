#!/usr/bin/env python3
"""Pemeriksa kepatuhan proyek terhadap standar 200QB dan linter dokumen standar."""

from __future__ import annotations

import argparse
import csv
import gzip
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT_DEFAULT = Path(__file__).resolve().parents[1]
VALID_STATUSES = {"tercapai", "sebagian", "belum tercapai", "hampa", "belum diketahui"}
FORBIDDEN_VAGUE = ("sebaiknya", "idealnya", "kira-kira", "wajar")
RULE_LINE_RE = re.compile(r"^\s*-\s+\*\*([A-Z]+-\d+)\*\*\s+\[(wajib|opsional)\]:\s+(.+)$")
MAX_TRACKED_FILE_BYTES = 1048576
LEGACY_SIM_PROJECTS = {
    "day015a_hanse_c",
    "day015b_bocage_c",
    "day015c_limes_c",
    "day015d_terroir_c",
    "day015e_epidosis_c",
    "day015f_kleroterion_c",
    "day016a_cursus_c",
}
PRE_SIM17_PROJECTS = {
    "day016b_stoa_cpp",
}
SIM_MAKEFILE_TARGETS = ("all", "selftest", "small", "run", "workers", "verify")
QNT09_KEYS = (
    "project",
    "seed",
    "workers",
    "tests_count",
    "run_completed_without_errors",
    "spec_sha256",
    "grid_checksum_fnv1a",
    "anchors",
    "hypotheses",
    "criteria_summary",
    "criteria",
)
QNT15_KEYS = (
    "logic_lines_total",
    "logic_lines_catalog",
    "logic_lines_non_catalog",
    "theory_items_total",
    "theory_items_unique",
)
QNT17_EXTRA_KEYS = ("runtime", "data_source")
QNT13_ANCHOR_KEYS = ("anchor_value", "estimate", "abs_error", "tolerance", "method")
QNT13_METHODS = {"exact", "analytic", "independent_method"}
QNT_DATA_SOURCES = {"synthetic", "snapshot"}
QNT_SUMMARY_STATUS = {
    "tercapai": "tercapai",
    "sebagian": "sebagian",
    "belum_tercapai": "belum tercapai",
    "hampa": "hampa",
    "belum_diketahui": "belum diketahui",
}
LANG_SOURCE_EXTS: dict[str, tuple[str, ...]] = {
    "c": (".c", ".h"),
    "cpp": (".cpp", ".hpp", ".cc", ".hh", ".h"),
    "rust": (".rs",),
    "go": (".go",),
    "python": (".py",),
    "ruby": (".rb",),
    "typescript": (".ts",),
}
EVAL_CALL_RE = re.compile(
    r"\b(?:[a-zA-Z_]\w*\.)?(?:evaluate_all|evaluateAll|EvaluateAll|evaluate_criteria|EvaluateCriteria|iriai_evaluate_criteria)\s*\("
)
NAMED_BOOL_LIT_RE = re.compile(
    r"^\s*[a-zA-Z_]\w*(?:_ok|Ok|OK|_valid|Valid|archive_verified|archiveVerified|allocs_zero|AllocsZero)\s*[:=]\s*(?:true|True|1)\s*$"
)
POS_BOOL_LIT_RE = re.compile(r"^\s*(?:true|True|1)\s*$")
TRIVIAL_PARITY_RE = re.compile(
    r'(?:paritas|parity).{0,260}?(?:checksum\s*!=\s*""|1\.0\s+if\s+checksum\s+else\s+0\.0|checksum\.empty\?\s*\?\s*0\.0\s*:\s*1\.0|checksum\s*\?\s*1\.0\s*:\s*0\.0)',
    re.IGNORECASE | re.DOTALL,
)
SIM_THEORY_JACCARD_WARN = 0.50


def lint_standard(root: Path = ROOT_DEFAULT) -> list[str]:
    """Periksa semua berkas di docs/standar/: ID unik, Cek:, tanpa kata kabur, <=200 baris."""
    standar_dir = root / "docs" / "standar"
    if not standar_dir.exists():
        return [f"STD-00: direktori {standar_dir} tidak ditemukan"]

    errors: list[str] = []
    seen_ids: dict[str, str] = {}
    vague_re = re.compile(r"\b(" + "|".join(re.escape(w) for w in FORBIDDEN_VAGUE) + r")\b", re.IGNORECASE)

    for md in sorted(standar_dir.glob("*.md")):
        lines = md.read_text(encoding="utf-8").splitlines()
        if len(lines) > 200:
            errors.append(f"STD-LEN: {md.name} memiliki {len(lines)} baris (> 200)")
        for idx, line in enumerate(lines, start=1):
            m_vague = vague_re.search(line)
            if m_vague:
                errors.append(f"STD-VAGUE: {md.name}:{idx} mengandung kata kabur '{m_vague.group(1)}'")
            m_rule = RULE_LINE_RE.match(line)
            if m_rule:
                rid, _, body = m_rule.groups()
                if rid in seen_ids:
                    errors.append(f"STD-DUP: ID '{rid}' duplikat di {md.name}:{idx} (sudah ada di {seen_ids[rid]})")
                else:
                    seen_ids[rid] = f"{md.name}:{idx}"
                if "Cek:" not in body:
                    errors.append(f"STD-CEK: {rid} di {md.name}:{idx} tidak memiliki kolom 'Cek:'")
                if "Bukti:" not in body:
                    errors.append(f"STD-BUKTI: {rid} di {md.name}:{idx} tidak memiliki kolom 'Bukti:'")
    return errors


def _count_test_functions(project_dir: Path, lang: str) -> int:
    if lang == "c":
        tests_dir = project_dir / "tests"
        if not tests_dir.exists():
            return 0
        count = 0
        for f in sorted(tests_dir.glob("*.c")):
            text = f.read_text(encoding="utf-8", errors="ignore")
            count += len(re.findall(r"\bint\s+main\s*\(", text))
        return count
    if lang == "cpp":
        tests_dir = project_dir / "tests"
        if not tests_dir.exists():
            return 0
        count = 0
        for f in sorted(tests_dir.glob("*.cpp")):
            text = f.read_text(encoding="utf-8", errors="ignore")
            count += len(re.findall(r"\bint\s+main\s*\(", text))
        return count
    if lang == "rust":
        count = 0
        for sub in ("src", "tests"):
            d = project_dir / sub
            if d.exists():
                for f in d.rglob("*.rs"):
                    text = f.read_text(encoding="utf-8", errors="ignore")
                    count += len(re.findall(r"#\[test\]", text))
        return count
    if lang == "go":
        count = 0
        for f in project_dir.rglob("*_test.go"):
            text = f.read_text(encoding="utf-8", errors="ignore")
            count += len(re.findall(r"^func\s+Test\w*\s*\(", text, flags=re.M))
        return count
    if lang == "python":
        count = 0
        for f in project_dir.rglob("test_*.py"):
            text = f.read_text(encoding="utf-8", errors="ignore")
            count += len(re.findall(r"^def\s+test_\w*\s*\(", text, flags=re.M))
        return count
    if lang == "ruby":
        count = 0
        test_dir = project_dir / "test"
        if test_dir.exists():
            for f in test_dir.rglob("*.rb"):
                text = f.read_text(encoding="utf-8", errors="ignore")
                count += len(re.findall(r"^\s*def\s+test_\w*", text, flags=re.M))
        return count
    if lang == "typescript":
        count = 0
        tests_dir = project_dir / "tests"
        if tests_dir.exists():
            for f in sorted(tests_dir.rglob("*.ts")):
                text = f.read_text(encoding="utf-8", errors="ignore")
                count += len(re.findall(r"^\s*test\s*\(", text, flags=re.M))
        return count
    return 0


def _tracked_files(project_dir: Path, root: Path) -> list[Path]:
    try:
        rel = project_dir.resolve().relative_to(root.resolve()).as_posix()
        res = subprocess.run(
            ["git", "ls-files", "--", rel],
            cwd=root,
            capture_output=True,
            text=True,
            check=False,
        )
        if res.returncode == 0 and res.stdout.strip():
            return [root / p for p in res.stdout.splitlines() if p.strip()]
    except (ValueError, OSError):
        pass
    # Fallback jika proyek belum di-commit di direktori sementara
    skip = {"target", "build", "__pycache__", ".pytest_cache", "out", ".git"}
    files: list[Path] = []
    for p in project_dir.rglob("*"):
        if p.is_file() and not any(part in skip for part in p.parts):
            files.append(p)
    return files


def _is_sim_post_15g(project_dir: Path, meta: dict) -> bool:
    """True untuk proyek sim sesi >= 15g di luar daftar pengecualian proyek lama."""
    if project_dir.name in LEGACY_SIM_PROJECTS:
        return False
    day = meta.get("day")
    sess = str(meta.get("session", ""))
    if isinstance(day, int) and sess:
        return (day, sess) >= (15, "g")
    m = re.match(r"^day(\d{3})([a-z])_", project_dir.name)
    if m:
        return (int(m.group(1)), m.group(2)) >= (15, "g")
    return False


def _read_csv_header(out_dir: Path) -> list[str] | None:
    csv_plain = out_dir / "scenarios_all.csv"
    csv_gz = out_dir / "scenarios_all.csv.gz"
    if csv_plain.exists():
        with csv_plain.open("r", encoding="utf-8", errors="ignore") as f:
            return next(csv.reader(f), None)
    if csv_gz.exists():
        with gzip.open(csv_gz, "rt", encoding="utf-8", errors="ignore") as f:
            return next(csv.reader(f), None)
    return None


def _is_number(x: object) -> bool:
    return isinstance(x, (int, float)) and not isinstance(x, bool)


def _null_ok(res_data: dict, key: str) -> bool:
    """True bila nilai `key` bernilai null dan alasannya tertulis di null_reasons (QNT-17)."""
    reasons = res_data.get("null_reasons")
    return isinstance(reasons, dict) and isinstance(reasons.get(key), str) and bool(reasons[key].strip())


def _is_test_source_path(rel_path: Path) -> bool:
    parts_low = [p.lower() for p in rel_path.parts]
    if any(p in ("tests", "test") for p in parts_low[:-1]):
        return True
    name = rel_path.name.lower()
    return name.endswith("_test.go") or name.startswith("test_") or "selftest" in name


def _iter_production_source_files(project_dir: Path, lang: str) -> list[Path]:
    exts = LANG_SOURCE_EXTS.get(lang, ())
    skip = {"target", "build", "__pycache__", ".pytest_cache", "out", ".git", "node_modules", "dist"}
    out: list[Path] = []
    for p in sorted(project_dir.rglob("*")):
        if not p.is_file():
            continue
        rel = p.relative_to(project_dir)
        if any(part in skip for part in rel.parts):
            continue
        if _is_test_source_path(rel):
            continue
        if p.suffix in exts or (lang == "ruby" and rel.parent.name == "bin"):
            out.append(p)
    return out


def _count_production_logic_lines(project_dir: Path, lang: str) -> tuple[int, int]:
    """Hitung (jumlah_berkas_produksi, baris_logika_produksi) tanpa folder tests/test/selftest."""
    files = _iter_production_source_files(project_dir, lang)
    c_style = lang in ("c", "cpp", "rust", "go", "typescript")
    total = 0
    for f in files:
        in_block = False
        for raw in f.read_text(encoding="utf-8", errors="ignore").splitlines():
            s = raw.strip()
            if not s:
                continue
            if c_style:
                if in_block:
                    end_idx = s.find("*/")
                    if end_idx == -1:
                        continue
                    s = s[end_idx + 2 :].strip()
                    in_block = False
                    if not s:
                        continue
                while "/*" in s:
                    start_idx = s.find("/*")
                    end_idx = s.find("*/", start_idx + 2)
                    if end_idx == -1:
                        s = s[:start_idx].strip()
                        in_block = True
                        break
                    s = (s[:start_idx] + " " + s[end_idx + 2 :]).strip()
                if not s or s.startswith("//"):
                    continue
                total += 1
            else:
                if s.startswith("#"):
                    continue
                total += 1
    return len(files), total


def _split_top_level_args(arg_str: str) -> list[str]:
    args: list[str] = []
    depth = 0
    in_str: str | None = None
    esc = False
    cur: list[str] = []
    for ch in arg_str:
        if in_str is not None:
            cur.append(ch)
            if esc:
                esc = False
            elif ch == "\\":
                esc = True
            elif ch == in_str:
                in_str = None
            continue
        if ch in ('"', "'", "`"):
            in_str = ch
            cur.append(ch)
            continue
        if ch in "([{":
            depth += 1
            cur.append(ch)
        elif ch in ")]}":
            depth = max(0, depth - 1)
            cur.append(ch)
        elif ch == "," and depth == 0:
            args.append("".join(cur).strip())
            cur = []
        else:
            cur.append(ch)
    tail = "".join(cur).strip()
    if tail:
        args.append(tail)
    return args


def _strip_line_comments(text: str, lang: str) -> str:
    prefix = "#" if lang in ("python", "ruby") else "//"
    out: list[str] = []
    for line in text.splitlines():
        in_str: str | None = None
        esc = False
        cut = len(line)
        i = 0
        while i < len(line):
            ch = line[i]
            if in_str is not None:
                if esc:
                    esc = False
                elif ch == "\\":
                    esc = True
                elif ch == in_str:
                    in_str = None
                i += 1
                continue
            if ch in ('"', "'"):
                in_str = ch
                i += 1
                continue
            if line.startswith(prefix, i):
                cut = i
                break
            i += 1
        out.append(line[:cut])
    return "\n".join(out)


def _check_literal_bool_eval_calls(project_dir: Path, lang: str) -> list[str]:
    """QNT-18: larang literal boolean true/True/1 pada pemanggilan evaluasi kriteria di jalur run."""
    errors: list[str] = []
    for f in _iter_production_source_files(project_dir, lang):
        rel = f.relative_to(project_dir).as_posix()
        raw = f.read_text(encoding="utf-8", errors="ignore")
        cleaned = _strip_line_comments(raw, lang)
        for m in EVAL_CALL_RE.finditer(cleaned):
            # Lewati definisi fungsi (def/func/function/auto/EvalBundle/void/std::vector/Iriai...)
            line_start = cleaned.rfind("\n", 0, m.start()) + 1
            prefix_on_line = cleaned[line_start : m.start()].strip()
            if re.match(r"^(?:def|func|export\s+function|function|void|EvalBundle|std::vector|static\s+\w+)\b", prefix_on_line):
                continue
            start_idx = m.end()
            depth = 1
            i = start_idx
            in_str: str | None = None
            esc = False
            while i < len(cleaned) and depth > 0:
                ch = cleaned[i]
                if in_str is not None:
                    if esc:
                        esc = False
                    elif ch == "\\":
                        esc = True
                    elif ch == in_str:
                        in_str = None
                else:
                    if ch in ('"', "'", "`"):
                        in_str = ch
                    elif ch == "(":
                        depth += 1
                    elif ch == ")":
                        depth -= 1
                i += 1
            if depth != 0:
                continue
            arg_str = cleaned[start_idx : i - 1]
            args = _split_top_level_args(arg_str)
            line_no = cleaned.count("\n", 0, m.start()) + 1
            for idx, arg in enumerate(args, start=1):
                if NAMED_BOOL_LIT_RE.match(arg) or POS_BOOL_LIT_RE.match(arg):
                    errors.append(
                        f"QNT-18: {rel}:{line_no} meneruskan literal boolean '{arg}' (arg #{idx}) ke pemanggilan evaluasi kriteria di jalur run"
                    )
        for m_par in TRIVIAL_PARITY_RE.finditer(cleaned):
            line_no = cleaned.count("\n", 0, m_par.start()) + 1
            errors.append(
                f"QNT-18: {rel}:{line_no} mengevaluasi kriteria paritas hanya dari keberadaan checksum tanpa uji multi-worker nyata"
            )
    return errors


def _extract_sec9_bullets(doc_path: Path) -> list[tuple[str, set[str]]]:
    text = doc_path.read_text(encoding="utf-8", errors="ignore")
    m = re.search(r"^##\s+9\..*?(?=^##\s+10\.|\Z)", text, flags=re.M | re.S)
    if not m:
        return []
    bullets = re.findall(r"^(?:\d+\.|-|\*)\s+(.+)$", m.group(0), flags=re.M)
    out: list[tuple[str, set[str]]] = []
    for b in bullets:
        norm = re.sub(r"\W+", " ", b.lower()).strip()
        toks = set(norm.split())
        if toks:
            out.append((b[:80], toks))
    return out


def warn_sim_theory_overlap(project_dir: Path, meta: dict, root: Path) -> list[str]:
    """Hitung Jaccard butir Bagian 9 antar dokumen penjelasan sim; kembalikan daftar peringatan (>= 0.50)."""
    expl_dir = root / "docs" / "project-explanations"
    if not expl_dir.is_dir():
        return []
    day = meta.get("day")
    sess = str(meta.get("session", ""))
    if not isinstance(day, int) or not sess:
        return []
    prefix = f"day{day:03d}{sess}_"
    own_docs = sorted(expl_dir.glob(f"{prefix}*.md"))
    if not own_docs:
        return []
    own_doc = own_docs[0]
    own_bullets = _extract_sec9_bullets(own_doc)
    if not own_bullets:
        return []
    warnings: list[str] = []
    for other in sorted(expl_dir.glob("day*_sim_*.md")):
        if other.resolve() == own_doc.resolve():
            continue
        other_bullets = _extract_sec9_bullets(other)
        hit_count = 0
        max_jac = 0.0
        for _, s1 in own_bullets:
            for _, s2 in other_bullets:
                jac = len(s1 & s2) / len(s1 | s2)
                if jac >= SIM_THEORY_JACCARD_WARN:
                    hit_count += 1
                    if jac > max_jac:
                        max_jac = jac
        if hit_count > 0:
            warnings.append(
                f"SIM-THEORY-DUP: {own_doc.name} vs {other.name} memiliki {hit_count} pasangan butir Bagian 9 dengan Jaccard >= {SIM_THEORY_JACCARD_WARN:.2f} (maks {max_jac:.2f})"
            )
    return warnings


def _check_quant_day18(
    project_dir: Path,
    root: Path,
    res_data: dict,
    criteria_items: list[tuple[object, object]],
) -> list[str]:
    """Pemeriksaan murah QNT-11 s.d. QNT-17 (pelajaran Day 18) pada results.json quant."""
    errors: list[str] = []
    crit_dicts = [(str(cid), c) for cid, c in criteria_items if isinstance(c, dict)]

    # QNT-11: status identik wajib disertai measured + threshold pada setiap entri
    statuses = [c.get("status") for _, c in crit_dicts]
    if len(statuses) in (10, 14) and len(set(statuses)) == 1:
        lacking = [
            cid
            for cid, c in crit_dicts
            if any(c.get(k) is None or not str(c.get(k)).strip() for k in ("measured", "threshold"))
        ]
        if lacking:
            errors.append(
                f"QNT-11: seluruh {len(statuses)} kriteria berstatus identik '{statuses[0]}' tetapi "
                f"{len(lacking)} entri tanpa 'measured'/'threshold' (contoh {lacking[:3]}; indikasi hardcode)"
            )

    # QNT-12: criteria_summary == hitungan status di criteria; klaim N/total di README proyek
    cs = res_data.get("criteria_summary")
    if isinstance(cs, dict):
        if "total" in cs and cs.get("total") != len(crit_dicts):
            errors.append(f"QNT-12: criteria_summary.total = {cs.get('total')} != jumlah entri criteria {len(crit_dicts)}")
        for skey, sval in QNT_SUMMARY_STATUS.items():
            actual = sum(1 for s in statuses if s == sval)
            if skey in cs and cs.get(skey) != actual:
                errors.append(f"QNT-12: criteria_summary.{skey} = {cs.get(skey)} != hitungan status '{sval}' di criteria ({actual})")
        readme = project_dir / "README.md"
        total = cs.get("total")
        if readme.exists() and isinstance(total, int):
            txt = readme.read_text(encoding="utf-8", errors="ignore")
            for m in re.finditer(r"\b(\d+)\s*/\s*(\d+)\s+(?:kriteria\s+)?tercapai\b", txt, flags=re.IGNORECASE):
                if int(m.group(2)) == total and int(m.group(1)) != cs.get("tercapai"):
                    errors.append(
                        f"QNT-12: README.md proyek mengklaim '{m.group(0)}' tetapi criteria_summary.tercapai = {cs.get('tercapai')}"
                    )

    # QNT-13: kriteria jangkar
    anchors = [(cid, c) for cid, c in crit_dicts if c.get("kind") == "anchor" or "anchor_value" in c]
    if not anchors:
        errors.append("QNT-13: tidak ada kriteria jangkar (entri criteria dengan \"kind\": \"anchor\" atau 'anchor_value')")
    for cid, c in anchors:
        missing = [k for k in QNT13_ANCHOR_KEYS if k not in c]
        if missing:
            errors.append(f"QNT-13: kriteria jangkar {cid} kehilangan kunci {missing}")
        if "method" in c and c.get("method") not in QNT13_METHODS:
            errors.append(f"QNT-13: kriteria jangkar {cid} memakai method '{c.get('method')}' (wajib exact, analytic, atau independent_method)")
        err_v, tol_v = c.get("abs_error"), c.get("tolerance")
        av_v, est_v = c.get("anchor_value"), c.get("estimate")
        if _is_number(av_v) and _is_number(est_v) and _is_number(err_v):
            if abs(abs(est_v - av_v) - err_v) > 1e-9:
                errors.append(
                    f"QNT-13: kriteria jangkar {cid} abs_error ({err_v}) != |estimate - anchor_value| ({abs(est_v - av_v)})"
                )
        if _is_number(err_v) and _is_number(tol_v):
            ok = err_v <= tol_v
            st = c.get("status")
            if ok and st != "tercapai":
                errors.append(f"QNT-13: kriteria jangkar {cid} abs_error {err_v} <= tolerance {tol_v} tetapi status '{st}'")
            if not ok and st == "tercapai":
                errors.append(f"QNT-13: kriteria jangkar {cid} abs_error {err_v} > tolerance {tol_v} tetapi status 'tercapai'")

    # QNT-13 (QNT-19): periksa juga entri di top-level anchors bila memiliki anchor_value, estimate, abs_error
    top_anchors = res_data.get("anchors")
    top_anchor_items: list[tuple[str, dict]] = []
    if isinstance(top_anchors, list):
        for idx, a in enumerate(top_anchors):
            if isinstance(a, dict):
                top_anchor_items.append((str(a.get("id") or a.get("name") or f"#{idx}"), a))
    elif isinstance(top_anchors, dict):
        for k, a in top_anchors.items():
            if isinstance(a, dict):
                top_anchor_items.append((str(k), a))
    for aid, a in top_anchor_items:
        av_v, est_v, err_v, tol_v = a.get("anchor_value"), a.get("estimate"), a.get("abs_error"), a.get("tolerance")
        if _is_number(av_v) and _is_number(est_v) and _is_number(err_v):
            if abs(abs(est_v - av_v) - err_v) > 1e-9:
                errors.append(
                    f"QNT-13: jangkar {aid} abs_error ({err_v}) != |estimate - anchor_value| ({abs(est_v - av_v)})"
                )
        if _is_number(err_v) and _is_number(tol_v) and isinstance(a.get("status"), str):
            ok = err_v <= tol_v
            st = a["status"]
            if ok and st != "tercapai":
                errors.append(f"QNT-13: jangkar {aid} abs_error {err_v} <= tolerance {tol_v} tetapi status '{st}'")
            if not ok and st == "tercapai":
                errors.append(f"QNT-13: jangkar {aid} abs_error {err_v} > tolerance {tol_v} tetapi status 'tercapai'")

    # QNT-14 (QNT-19): vacuous_flags dan pemicu hampa pada criteria maupun hypotheses
    by_id = dict(crit_dicts)
    hyp_by_id: dict[str, dict] = {}
    hyps_raw = res_data.get("hypotheses")
    if isinstance(hyps_raw, list):
        for idx, h in enumerate(hyps_raw):
            if isinstance(h, dict):
                hyp_by_id[str(h.get("id") or h.get("name") or f"H#{idx}")] = h
    elif isinstance(hyps_raw, dict):
        for hk, h in hyps_raw.items():
            if isinstance(h, dict):
                hyp_by_id[str(hk)] = h

    if "vacuous_flags" not in res_data:
        errors.append("QNT-14: results.json tidak memiliki kunci 'vacuous_flags'")
    elif not isinstance(res_data["vacuous_flags"], list):
        errors.append("QNT-14: 'vacuous_flags' wajib berupa daftar (boleh kosong)")
    else:
        for flag in res_data["vacuous_flags"]:
            if isinstance(flag, dict) and flag.get("criterion") is not None:
                fid = str(flag["criterion"])
                fc = by_id.get(fid)
                fh = hyp_by_id.get(fid)
                if fc is not None and fc.get("status") != "hampa":
                    errors.append(f"QNT-14: kriteria {fid} disebut di vacuous_flags tetapi status '{fc.get('status')}' (wajib 'hampa')")
                if fh is not None and fh.get("status") != "hampa":
                    errors.append(f"QNT-14: hipotesis {fid} disebut di vacuous_flags tetapi status '{fh.get('status')}' (wajib 'hampa')")
                if fc is None and fh is None:
                    errors.append(f"QNT-14: vacuous_flags menyebut '{fid}' yang tidak ditemukan di criteria maupun hypotheses")
    for cid, c in crit_dicts:
        triggers: list[str] = []
        se, floor = c.get("se"), c.get("se_floor")
        if _is_number(se) and _is_number(floor) and se < floor:
            triggers.append(f"se {se} < se_floor {floor}")
        if _is_number(c.get("t_stat")) and abs(c["t_stat"]) > 1e3:
            triggers.append(f"|t_stat| {abs(c['t_stat'])} > 1e3")
        if _is_number(c.get("cohen_d")) and abs(c["cohen_d"]) > 50:
            triggers.append(f"|cohen_d| {abs(c['cohen_d'])} > 50")
        if triggers and c.get("status") != "hampa":
            errors.append(f"QNT-14: kriteria {cid} memenuhi pemicu hampa ({'; '.join(triggers)}) tetapi status '{c.get('status')}'")
    for hid, h in hyp_by_id.items():
        if "status" not in h:
            continue
        htriggers: list[str] = []
        hse = h.get("se")
        hfloor = h.get("se_floor") if _is_number(h.get("se_floor")) else 1e-12
        if _is_number(hse) and (hse <= 0 or hse < hfloor):
            htriggers.append(f"se {hse} <= 0 atau < se_floor {hfloor}")
        if _is_number(h.get("t_stat")) and abs(h["t_stat"]) > 1e3:
            htriggers.append(f"|t_stat| {abs(h['t_stat'])} > 1e3")
        if _is_number(h.get("cohen_d")) and abs(h["cohen_d"]) > 50:
            htriggers.append(f"|cohen_d| {abs(h['cohen_d'])} > 50")
        if htriggers and h.get("status") != "hampa":
            errors.append(
                f"QNT-14: hipotesis {hid} memenuhi pemicu hampa ({'; '.join(htriggers)}) tetapi status '{h.get('status')}' (wajib 'hampa' atau hapus se/t_stat/cohen_d bila analitik)"
            )

    # QNT-15: volume jujur
    vals: dict[str, object] = {}
    for k in QNT15_KEYS:
        if k not in res_data:
            errors.append(f"QNT-15: results.json tidak memiliki kunci '{k}'")
            continue
        v = res_data[k]
        if v is None:
            if not _null_ok(res_data, k):
                errors.append(f"QNT-15/QNT-17: '{k}' bernilai null tanpa alasan di null_reasons")
            continue
        if not isinstance(v, int) or isinstance(v, bool) or v < 0:
            errors.append(f"QNT-15: '{k}' wajib bilangan bulat >= 0 (tercatat {v!r})")
            continue
        vals[k] = v
    if all(k in vals for k in QNT15_KEYS[:3]):
        if vals["logic_lines_total"] != vals["logic_lines_catalog"] + vals["logic_lines_non_catalog"]:
            errors.append(
                f"QNT-15: logic_lines_total {vals['logic_lines_total']} != catalog {vals['logic_lines_catalog']} + "
                f"non_catalog {vals['logic_lines_non_catalog']}"
            )
    if "theory_items_total" in vals and "theory_items_unique" in vals:
        if vals["theory_items_unique"] != vals["theory_items_total"]:
            errors.append(
                f"QNT-15: butir teori tidak unik (theory_items_unique {vals['theory_items_unique']} != total {vals['theory_items_total']})"
            )

    # QNT-16: snapshot data nyata
    ds = res_data.get("data_source")
    snap_sha = res_data.get("data_snapshot_sha256")
    if snap_sha is not None or ds == "snapshot":
        snap_path = res_data.get("data_snapshot_path")
        if not snap_sha or not snap_path:
            errors.append("QNT-16: data snapshot wajib mencatat 'data_snapshot_path' dan 'data_snapshot_sha256'")
        else:
            cands = [project_dir / str(snap_path), root / str(snap_path)]
            fpath = next((p for p in cands if p.is_file()), None)
            if fpath is None:
                errors.append(f"QNT-16: berkas snapshot '{snap_path}' tidak ditemukan")
            else:
                actual = hashlib.sha256(fpath.read_bytes()).hexdigest()
                if actual != str(snap_sha).lower():
                    errors.append(f"QNT-16: SHA-256 snapshot tidak cocok (tercatat={snap_sha}, aktual={actual[:16]}...)")
                if fpath.stat().st_size > MAX_TRACKED_FILE_BYTES and not fpath.name.endswith(".gz"):
                    errors.append(f"QNT-16: snapshot '{fpath.name}' > {MAX_TRACKED_FILE_BYTES} byte wajib dikompres .gz")
        if ds != "snapshot":
            errors.append(f"QNT-16: data_snapshot_sha256 ada tetapi data_source = {ds!r} (wajib 'snapshot')")

    # QNT-17: skema lengkap (vacuous_flags dan kunci QNT-15 sudah diperiksa di atas)
    for k in QNT09_KEYS + QNT17_EXTRA_KEYS:
        if k not in res_data:
            errors.append(f"QNT-17: results.json tidak memiliki kunci wajib '{k}'")
        elif res_data[k] is None and not _null_ok(res_data, k):
            errors.append(f"QNT-17: kunci '{k}' bernilai null tanpa alasan di null_reasons")
    if "data_source" in res_data and ds is not None and ds not in QNT_DATA_SOURCES:
        errors.append(f"QNT-17: data_source = {ds!r} (wajib 'synthetic' atau 'snapshot')")
    if ds == "synthetic" and res_data.get("seed") is None:
        errors.append("QNT-16: data sintetis wajib mencatat seed tetap")
    return errors


def check_project(
    project_dir: Path,
    kind: str,
    lang: str,
    root: Path = ROOT_DEFAULT,
    results_path: Path | None = None,
) -> list[str]:
    """Periksa proyek terhadap aturan terukur standar 200QB."""
    errors: list[str] = []
    if not project_dir.is_dir():
        return [f"UMM-00: folder proyek tidak ditemukan: {project_dir}"]

    for req in ("SPEC.md", "meta.json", "README.md"):
        if not (project_dir / req).exists():
            errors.append(f"UMM-04/UMM-11: berkas wajib '{req}' tidak ada di {project_dir}")

    # Layout per bahasa
    lang_req: dict[str, tuple[str, list[str]]] = {
        "c": ("C-01", ["Makefile", "tests/selftest.c"]),
        "cpp": ("CPP-01", ["Makefile", "tests/selftest.cpp", "src/main.cpp"]),
        "rust": ("RST-01", ["Cargo.toml", "src/lib.rs", "src/main.rs", "tests/selftest.rs"]),
        "go": ("GO-01", ["go.mod", "selftest_test.go"]),
        "python": ("PY-01", ["run.py", "tests/test_selftest.py"]),
        "ruby": ("RB-01", ["Rakefile", "test/test_selftest.rb"]),
        "typescript": ("TS-01", ["package.json", "tsconfig.json", "src/main.ts", "tests/selftest.test.ts"]),
    }
    rule_id, reqs = lang_req[lang]
    for r in reqs:
        if not (project_dir / r).exists():
            errors.append(f"{rule_id}: berkas/folder wajib '{r}' tidak ada")

    # meta.json keys
    meta: dict = {}
    meta_file = project_dir / "meta.json"
    if meta_file.exists():
        try:
            meta = json.loads(meta_file.read_text(encoding="utf-8"))
        except json.JSONDecodeError as exc:
            errors.append(f"UMM-11: meta.json tidak valid ({exc})")
        else:
            for k in ("day", "session", "topic_no", "type", "language", "topic", "date"):
                if k not in meta:
                    errors.append(f"UMM-11: meta.json kehilangan kunci wajib '{k}'")

    # Test function count == 1
    test_count = _count_test_functions(project_dir, lang)
    if test_count != 1:
        errors.append(f"UMM-01: jumlah fungsi tes = {test_count} (wajib tepat 1)")

    # Tracked files count and size
    tracked = _tracked_files(project_dir, root)
    max_files = 60
    res_file = results_path
    if res_file is None and "day" in meta and "session" in meta:
        day_str = f"day{int(meta['day']):03d}{meta['session']}"
        res_file = root / "outputs" / day_str / "results.json"

    res_data: dict | None = None
    if res_file and res_file.exists():
        try:
            res_data = json.loads(res_file.read_text(encoding="utf-8"))
        except json.JSONDecodeError as exc:
            errors.append(f"UMM-02: {res_file} tidak valid ({exc})")

    if kind == "quant" and res_data and isinstance(res_data.get("criteria_summary"), dict):
        if res_data["criteria_summary"].get("total") == 10:
            max_files = 40

    if len(tracked) > max_files:
        errors.append(f"UMM-06: jumlah berkas terlacak = {len(tracked)} (> batas {max_files})")

    for tf in tracked:
        if tf.exists() and not tf.name.endswith(".gz") and tf.stat().st_size > MAX_TRACKED_FILE_BYTES:
            errors.append(f"UMM-06: berkas '{tf.name}' berukuran {tf.stat().st_size} byte (> {MAX_TRACKED_FILE_BYTES} tanpa .gz)")

    # Periksa juga berkas terlacak > 1 MiB tanpa .gz di outputs/dayXXX/
    if res_file is not None and res_file.parent.exists():
        for otf in _tracked_files(res_file.parent, root):
            if otf.exists() and not otf.name.endswith(".gz") and otf.stat().st_size > MAX_TRACKED_FILE_BYTES:
                errors.append(f"UMM-06: berkas keluaran '{otf.name}' berukuran {otf.stat().st_size} byte (> {MAX_TRACKED_FILE_BYTES} tanpa .gz)")

    # results.json checks
    if res_data is not None:
        spec_file = project_dir / "SPEC.md"
        if spec_file.exists():
            actual_sha = hashlib.sha256(spec_file.read_bytes()).hexdigest()
            rec_sha = res_data.get("spec_sha256") or res_data.get("spec_lock_hash")
            if not rec_sha:
                errors.append("UMM-04: results.json tidak mencatat spec_sha256 atau spec_lock_hash")
            elif not actual_sha.startswith(str(rec_sha)):
                errors.append(f"UMM-04: hash SPEC.md tidak cocok (tercatat={rec_sha}, aktual={actual_sha[:16]}...)")

        criteria = res_data.get("criteria", [])
        if kind == "sim" and len(criteria) != 15:
            errors.append(f"SIM-02: jumlah kriteria sim = {len(criteria)} (wajib 15)")
        if kind == "quant":
            if len(criteria) not in (10, 14):
                errors.append(f"QNT-07: jumlah kriteria quant = {len(criteria)} (wajib 14 atau 10)")
            cs = res_data.get("criteria_summary")
            if not isinstance(cs, dict):
                errors.append("QNT-09: results.json tidak memiliki objek criteria_summary")
            else:
                for ck in ("total", "tercapai", "sebagian", "belum_tercapai", "hampa", "belum_diketahui"):
                    if ck not in cs:
                        errors.append(f"QNT-09: criteria_summary kehilangan kunci '{ck}'")

        if isinstance(criteria, dict):
            criteria_items = list(criteria.items())
        else:
            criteria_items = [
                (c.get("id", f"#{idx}") if isinstance(c, dict) else f"#{idx}", c)
                for idx, c in enumerate(criteria)
            ]
        for cid, c in criteria_items:
            st = c.get("status") if isinstance(c, dict) else None
            if st not in VALID_STATUSES:
                errors.append(f"UMM-02: kriteria {cid} memakai status tidak sah '{st}'")

        if kind == "quant":
            errors.extend(_check_quant_day18(project_dir, root, res_data, criteria_items))

    # QNT-18: larang literal boolean true/True/1 pada pemanggilan evaluasi kriteria di jalur run (quant & sim >= 15g)
    if kind == "quant" or (kind == "sim" and _is_sim_post_15g(project_dir, meta)):
        errors.extend(_check_literal_bool_eval_calls(project_dir, lang))

    # SIM-11, SIM-12, SIM-15, SIM-17 (khusus sesi >= 15g; SIM-17 dikecualikan untuk PRE_SIM17_PROJECTS)
    if kind == "sim" and _is_sim_post_15g(project_dir, meta):
        enforce_sim17 = project_dir.name not in PRE_SIM17_PROJECTS
        if res_data is not None:
            apa = res_data.get("all_pairs_audit", {})
            if not isinstance(apa, dict) or apa.get("self_pairs") != 0:
                errors.append(f"SIM-11: all_pairs_audit.self_pairs = {apa.get('self_pairs') if isinstance(apa, dict) else None} (wajib 0)")
            if res_file is not None:
                hdr = _read_csv_header(res_file.parent)
                if hdr is not None:
                    missing_cols = [col for col in ("observed_pairs", "missing_pairs", "self_pairs") if col not in hdr]
                    if missing_cols:
                        errors.append(f"SIM-11: scenarios_all.csv kehilangan kolom pasangan {missing_cols}")

            det = res_data.get("determinism", {})
            if not isinstance(det, dict):
                errors.append("SIM-12: results.json kehilangan objek determinism")
            else:
                for dk in ("det_csv_fnv1a", "run1_hash", "run2_hash", "small_csv_fnv1a"):
                    if not det.get(dk):
                        errors.append(f"SIM-12: determinism kehilangan kunci wajib '{dk}'")
                if det.get("run1_hash") and det.get("det_csv_fnv1a") and det["run1_hash"] != det["det_csv_fnv1a"]:
                    if not (det.get("run_hash_definition") or res_data.get("run_hash_definition")):
                        errors.append("SIM-12: run1_hash != det_csv_fnv1a tanpa bidang 'run_hash_definition'")

            if enforce_sim17:
                counts = res_data.get("counts", {})
                if not isinstance(counts, dict) or not isinstance(counts.get("logical_lines"), int) or counts["logical_lines"] <= 0:
                    errors.append("SIM-17: results.json.counts wajib memuat 'logical_lines' > 0")
                if not isinstance(counts, dict) or not isinstance(counts.get("total_lines"), int) or counts["total_lines"] <= 0:
                    errors.append("SIM-17: results.json.counts wajib memuat 'total_lines' > 0")
                man_val = counts.get("manifest_entries") if isinstance(counts, dict) else None
                if not isinstance(man_val, int) or man_val <= 0:
                    man_val = counts.get("logical_manifest_entries") if isinstance(counts, dict) else None
                if not isinstance(man_val, int) or man_val <= 0:
                    errors.append("SIM-10: results.json.counts wajib memuat 'manifest_entries' atau 'logical_manifest_entries' > 0")

                if len(criteria_items) == 15:
                    statuses = {c.get("status") for _, c in criteria_items if isinstance(c, dict)}
                    has_measured = any(
                        isinstance(c, dict) and any(k in c and str(c[k]).strip() for k in ("measured", "value", "evidence", "actual", "terukur"))
                        for _, c in criteria_items
                    )
                    if len(statuses) == 1 and not has_measured:
                        errors.append("UMM-03: seluruh 15 kriteria memakai status identik tanpa nilai terukur (indikasi hardcode)")

                vac_flags = res_data.get("vacuous_flags")
                if "vacuous_flags" in res_data and not isinstance(vac_flags, list):
                    errors.append("SIM-08: 'vacuous_flags' wajib berupa daftar (bukan null)")
                if isinstance(vac_flags, list) and len(vac_flags) > 0:
                    for cid, c in criteria_items:
                        if str(cid).startswith("C12") and isinstance(c, dict) and c.get("status") == "tercapai":
                            errors.append("SIM-08: vacuous_flags tidak kosong tetapi C12 masih berstatus 'tercapai' (wajib 'hampa')")

                # SIM-10: baris logika produksi non-tes (folder tests/ dan test/ tidak dihitung)
                n_prod_files, prod_logic_lines = _count_production_logic_lines(project_dir, lang)
                if n_prod_files > 0 and isinstance(counts, dict):
                    claimed_nc = counts.get("logic_lines_non_catalog")
                    claimed_ll = counts.get("logical_lines")
                    if isinstance(claimed_nc, int) and claimed_nc > prod_logic_lines + 5:
                        errors.append(
                            f"SIM-10: counts.logic_lines_non_catalog ({claimed_nc}) melebihi baris logika produksi non-tes ({prod_logic_lines}); folder tests/ tidak boleh dihitung"
                        )
                    elif isinstance(claimed_ll, int) and claimed_ll > prod_logic_lines + 5:
                        errors.append(
                            f"SIM-10: counts.logical_lines ({claimed_ll}) melebihi baris logika produksi non-tes ({prod_logic_lines}); folder tests/ tidak boleh dihitung"
                        )
                    if prod_logic_lines < 2775 and counts.get("scenario_rows") == 97200:
                        for cid, c in criteria_items:
                            if isinstance(c, dict) and "2775" in str(c.get("threshold", "")) and c.get("status") == "tercapai":
                                errors.append(
                                    f"SIM-10: kriteria {cid} berstatus 'tercapai' untuk ambang >=2775 tetapi baris logika produksi non-tes hanya {prod_logic_lines}"
                                )

        mk = project_dir / "Makefile"
        if not mk.exists():
            if enforce_sim17:
                errors.append("SIM-17: proyek sim wajib memiliki Makefile dengan 6 target seragam")
        else:
            mk_txt = mk.read_text(encoding="utf-8", errors="ignore")
            if not re.search(r"^\s*OUT_DIR\s*\?=\s*out\b", mk_txt, flags=re.M):
                errors.append("SIM-15: Makefile wajib memakai 'OUT_DIR ?= out'")
            if enforce_sim17:
                missing_targets = [
                    t for t in SIM_MAKEFILE_TARGETS if not re.search(rf"^\s*{t}\s*:", mk_txt, flags=re.M)
                ]
                if missing_targets:
                    errors.append(f"SIM-17: Makefile kehilangan target wajib {missing_targets}")

    return errors


def main(argv: list[str] | None = None) -> int:
    p = argparse.ArgumentParser(description="Pemeriksa standar proyek dan dokumen standar 200QB.")
    p.add_argument("--lint-standard", action="store_true", help="Periksa berkas di docs/standar/")
    p.add_argument("--kind", choices=("sim", "quant"), help="Jenis proyek")
    p.add_argument("--lang", choices=("c", "cpp", "rust", "go", "python", "ruby", "typescript"), help="Bahasa proyek")
    p.add_argument("--root", type=Path, default=ROOT_DEFAULT, help="Root direktori repo")
    p.add_argument("--results", type=Path, default=None, help="Path opsional ke results.json")
    p.add_argument("project_dir", nargs="?", type=Path, help="Folder proyek yang diperiksa")
    args = p.parse_args(argv)

    root = args.root.resolve()
    if args.lint_standard:
        errs = lint_standard(root)
        if errs:
            for e in errs:
                print(f"[ERROR] {e}", file=sys.stderr)
            print(f"lint-standard: {len(errs)} pelanggaran.", file=sys.stderr)
            return 1
        print("lint-standard: 0 pelanggaran.")
        return 0

    if not args.kind or not args.lang or not args.project_dir:
        p.error("--kind, --lang, dan <folder-proyek> wajib diisi bila tidak memakai --lint-standard")

    errs = check_project(args.project_dir.resolve(), args.kind, args.lang, root=root, results_path=args.results)
    if args.kind == "sim":
        meta_p = args.project_dir.resolve() / "meta.json"
        if meta_p.exists():
            try:
                m_obj = json.loads(meta_p.read_text(encoding="utf-8"))
                for w in warn_sim_theory_overlap(args.project_dir.resolve(), m_obj, root):
                    print(f"[WARN] {w}", file=sys.stderr)
            except json.JSONDecodeError:
                pass
    if errs:
        for e in errs:
            print(f"[{args.project_dir.name}] {e}", file=sys.stderr)
        print(f"Total pelanggaran: {len(errs)}", file=sys.stderr)
        return 1
    print(f"{args.project_dir.name}: 0 pelanggaran.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
