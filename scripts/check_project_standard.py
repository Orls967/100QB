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
                if isinstance(vac_flags, list) and len(vac_flags) > 0:
                    for cid, c in criteria_items:
                        if str(cid).startswith("C12") and isinstance(c, dict) and c.get("status") == "tercapai":
                            errors.append("SIM-08: vacuous_flags tidak kosong tetapi C12 masih berstatus 'tercapai' (wajib 'hampa')")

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
    if errs:
        for e in errs:
            print(f"[{args.project_dir.name}] {e}", file=sys.stderr)
        print(f"Total pelanggaran: {len(errs)}", file=sys.stderr)
        return 1
    print(f"{args.project_dir.name}: 0 pelanggaran.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
