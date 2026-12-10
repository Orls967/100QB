#!/usr/bin/env python3
"""Gerbang praflight 200QB: catat baseline, validasi prompt & repo, atau rollback jika gagal."""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import unicodedata
import subprocess
import sys
from datetime import datetime
from pathlib import Path
from zoneinfo import ZoneInfo

sys.path.insert(0, str(Path(__file__).resolve().parent))
import rollback  # noqa: E402

ROOT_DEFAULT = Path(__file__).resolve().parents[1]
REQUIRED_CARD_FIELDS = (
    "jenis",
    "bahasa",
    "kode_konsep",
    "nama_proyek",
    "skala",
    "jumlah_kriteria",
    "maks_commit",
    "maks_berkas_terlacak",
    "jumlah_tes",
    "versi_standar",
    "tanggal_wita",
    "nomor_hari_sesi",
)
LANG_FILES = {
    "c": "BAHASA_C.md",
    "cpp": "BAHASA_CPP.md",
    "rust": "BAHASA_RUST.md",
    "go": "BAHASA_GO.md",
    "python": "BAHASA_PYTHON.md",
    "ruby": "BAHASA_RUBY.md",
    "typescript": "BAHASA_TYPESCRIPT.md",
}
# Pelajaran Day 18 & Day 21: ID wajib quant yang harus disebut prompt (atau lewat `Ikuti standar <versi_standar>`)
QUANT_DAY18_RULE_IDS = tuple(f"QNT-{i}" for i in range(11, 20))


def _git(root: Path, *args: str) -> subprocess.CompletedProcess[str]:
    return subprocess.run(["git", *args], cwd=root, capture_output=True, text=True, check=False)


def record_baseline(root: Path) -> Path:
    head_res = _git(root, "rev-parse", "HEAD")
    head_commit = head_res.stdout.strip()
    dirty_tracked, untracked = rollback._current_porcelain(root)
    baseline_path = root / ".git" / "qb_baseline.json"
    baseline_path.write_text(
        json.dumps(
            {
                "head_commit": head_commit,
                "dirty_tracked": dirty_tracked,
                "untracked": untracked,
            },
            indent=2,
        )
        + "\n",
        encoding="utf-8",
    )
    return baseline_path


def parse_card(prompt_text: str) -> dict[str, str]:
    card: dict[str, str] = {}
    in_card = False
    for line in prompt_text.splitlines():
        stripped = line.strip()
        if re.match(r"^#{1,3}\s+KARTU STANDAR\b", stripped, re.IGNORECASE):
            in_card = True
            continue
        if in_card:
            if stripped.startswith("#"):
                break
            if not stripped:
                if card:
                    break
                continue
            if ":" in stripped:
                k, v = stripped.split(":", 1)
                card[k.strip()] = v.strip()
    return card


def _verify_standar_lock(root: Path) -> tuple[str | None, list[str]]:
    lock_path = root / "docs" / "standar" / "STANDAR.lock"
    if not lock_path.exists():
        return None, ["UMM-04: docs/standar/STANDAR.lock tidak ditemukan"]
    errs: list[str] = []
    entries: list[tuple[str, str]] = []
    combined_recorded: str | None = None
    for line in lock_path.read_text(encoding="utf-8").splitlines():
        s = line.strip()
        if not s or s.startswith("#"):
            continue
        if s.startswith("versi_standar:"):
            combined_recorded = s.split(":", 1)[1].strip()
            continue
        parts = s.split()
        if len(parts) == 2:
            fhash, fname = parts[0], parts[1]
            entries.append((fname, fhash))
            fpath = root / "docs" / "standar" / fname
            if not fpath.exists():
                errs.append(f"UMM-04: berkas standar '{fname}' hilang")
            else:
                actual = hashlib.sha256(fpath.read_bytes()).hexdigest()
                if actual != fhash:
                    errs.append(f"UMM-04: hash '{fname}' berubah dari STANDAR.lock")
    if not entries or not combined_recorded:
        errs.append("UMM-04: format STANDAR.lock tidak lengkap")
        return None, errs
    payload = "\n".join(f"{name}  {h}" for name, h in sorted(entries)) + "\n"
    computed = hashlib.sha256(payload.encode("utf-8")).hexdigest()
    if computed != combined_recorded:
        errs.append("UMM-04: hash gabungan STANDAR.lock tidak konsisten")
    return combined_recorded, errs


def _load_concepts(root: Path) -> dict[str, str]:
    """Return {kode_konsep: pegangan_or_domain} from docs/PENGEMBANGAN_200QB.md."""
    p = root / "docs" / "PENGEMBANGAN_200QB.md"
    concepts: dict[str, str] = {}
    if not p.exists():
        return concepts
    for line in p.read_text(encoding="utf-8").splitlines():
        m = re.match(r"^\|\s*([QS]\d{2})\s*\|\s*([^|]+?)\s*\|", line)
        if m:
            concepts[m.group(1)] = m.group(2).strip()
    return concepts


def _is_concept_used(root: Path, code: str, pegangan: str, kind: str) -> bool:
    for pdir in (root / "projects").rglob("*"):
        if pdir.is_dir() and (code.lower() in pdir.name.lower()):
            return True
    roadmap = root / "docs" / "ROADMAP.md"
    if roadmap.exists() and re.search(rf"\b{re.escape(code)}\b", roadmap.read_text(encoding="utf-8", errors="ignore")):
        return True
    if kind == "quant":
        for pdir in (root / "projects").glob("*/*"):
            if pdir.is_dir() and re.search(rf"(?:^|_){re.escape(pegangan.lower())}(?:_|$)", pdir.name.lower()):
                return True
    return False


def _reference_words(root: Path) -> set[str]:
    """Kumpulkan semua nama satu kata bertanda **tebal** di reference.md (sebelum bagian usulan pasangan)."""
    ref = root / "reference.md"
    if not ref.exists():
        return set()
    text = ref.read_text(encoding="utf-8", errors="ignore").split("## Usulan pasangan", 1)[0]
    words: set[str] = set()
    for line in text.splitlines():
        if not line.lstrip().startswith("-"):
            continue
        for content in re.findall(r"\*\*([^*]+)\*\*", line):
            m = re.fullmatch(r"(\S+)(?:\s*\(.*\))?", content.strip())
            if not m:
                continue  # nama multi-kata tidak dihitung
            tok = unicodedata.normalize("NFKD", m.group(1))
            tok = "".join(c for c in tok if not unicodedata.combining(c))
            if re.fullmatch(r"[A-Za-z]+", tok):
                words.add(tok.lower())
    return words


def _is_project_name_used(root: Path, name: str) -> bool:
    low = name.lower()
    for pdir in (root / "projects").glob("*/*"):
        if pdir.is_dir() and re.search(rf"(?:^|_){re.escape(low)}(?:_|$)", pdir.name.lower()):
            return True
    return False


def _expected_day_session(root: Path, today_wita: str) -> str | None:
    latest_day = 0
    latest_sess = ""
    latest_date = ""
    for meta_path in (root / "projects").glob("*/*/meta.json"):
        try:
            m = json.loads(meta_path.read_text(encoding="utf-8"))
            d = int(m.get("day", 0))
            s = str(m.get("session", ""))
            dt = str(m.get("date", ""))
        except (ValueError, json.JSONDecodeError, TypeError):
            continue
        if (d, s) > (latest_day, latest_sess):
            latest_day, latest_sess, latest_date = d, s, dt
    if latest_day == 0:
        return "day001a"
    if latest_date == today_wita:
        next_sess = chr(ord(latest_sess) + 1) if latest_sess else "a"
        return f"day{latest_day:03d}{next_sess}"
    return f"day{latest_day + 1:03d}a"


def _required_rule_ids(root: Path, kind: str, lang: str) -> set[str]:
    files = ["UMUM.md", "SIM.md" if kind == "sim" else "QUANT.md"]
    if kind == "sim":
        files.append("SIM_BAHASA.md")
    if lang in LANG_FILES:
        files.append(LANG_FILES[lang])
    ids: set[str] = set()
    for fname in files:
        fpath = root / "docs" / "standar" / fname
        if fpath.exists():
            for line in fpath.read_text(encoding="utf-8").splitlines():
                m = re.match(r"^\s*-\s+\*\*([A-Z]+-\d+)\*\*\s+\[wajib\]:", line)
                if m:
                    ids.add(m.group(1))
    if kind == "quant":
        ids.update(QUANT_DAY18_RULE_IDS)
    return ids


def validate_prompt(prompt_path: Path, root: Path = ROOT_DEFAULT) -> list[str]:
    errors: list[str] = []
    if not prompt_path.exists():
        return [f"PRE-00: berkas prompt tidak ditemukan: {prompt_path}"]

    text = prompt_path.read_text(encoding="utf-8")
    card = parse_card(text)

    for f in REQUIRED_CARD_FIELDS:
        val = card.get(f, "")
        if not val or (val.startswith("<") and val.endswith(">")):
            errors.append(f"PRE-01: bidang KARTU STANDAR '{f}' kosong atau belum diisi")

    lock_hash, lock_errs = _verify_standar_lock(root)
    errors.extend(lock_errs)
    if lock_hash and card.get("versi_standar") and card["versi_standar"] != lock_hash:
        errors.append(f"UMM-04: versi_standar '{card['versi_standar']}' != STANDAR.lock '{lock_hash}'")

    jenis = card.get("jenis", "")
    bahasa = card.get("bahasa", "")
    skala = card.get("skala", "")

    if jenis == "sim":
        sim_full_langs = {"c", "cpp", "rust", "go", "typescript"}
        sim_light_langs = {"python", "ruby"}
        sim_all_langs = sim_full_langs | sim_light_langs
        if bahasa not in sim_all_langs:
            errors.append(
                f"SIM-04: bahasa '{bahasa}' tidak sah untuk sim "
                "(wajib salah satu dari c, cpp, rust, go, typescript, python, ruby)"
            )
            if skala not in ("11e", "11e15", "11e15r"):
                errors.append(f"SIM-01/SIM-10/SIM-16: bidang 'skala'='{skala}' wajib '11e', '11e15', atau '11e15r' untuk sim")
        elif bahasa in sim_light_langs:
            if skala != "11e15r":
                errors.append(f"SIM-16: bahasa '{bahasa}' wajib memakai skala '11e15r', bukan '{skala}'")
        else:
            if skala not in ("11e", "11e15"):
                errors.append(f"SIM-01/SIM-10/SIM-16: bahasa '{bahasa}' wajib memakai skala '11e' atau '11e15', bukan '{skala}'")
        expected = {
            "jumlah_kriteria": "15",
            "maks_commit": "15" if skala in ("11e15", "11e15r") else "10",
            "maks_berkas_terlacak": "60",
            "jumlah_tes": "1",
        }
        for k, exp in expected.items():
            if card.get(k) != exp:
                errors.append(f"SIM-01/SIM-02/SIM-16: bidang '{k}'='{card.get(k)}' wajib '{exp}' untuk sim")
    elif jenis == "quant":
        if bahasa not in {"rust", "go", "python", "ruby", "cpp", "typescript"}:
            errors.append(f"QNT-07: bahasa '{bahasa}' tidak sah untuk quant")
        if card.get("jumlah_tes") != "1":
            errors.append(f"QNT-08: jumlah_tes='{card.get('jumlah_tes')}' wajib '1'")
        if skala == "penuh":
            exp_q = {"jumlah_kriteria": "14", "maks_commit": "5", "maks_berkas_terlacak": "60"}
        elif skala == "setengah":
            exp_q = {"jumlah_kriteria": "10", "maks_commit": "3", "maks_berkas_terlacak": "40"}
        else:
            exp_q = {}
            errors.append(f"QNT-07: skala '{skala}' wajib 'penuh' atau 'setengah'")
        for k, exp in exp_q.items():
            if card.get(k) != exp:
                errors.append(f"QNT-07: bidang '{k}'='{card.get(k)}' wajib '{exp}' untuk quant skala {skala}")
    elif jenis:
        errors.append(f"PRE-02: jenis '{jenis}' wajib 'sim' atau 'quant'")

    concepts = _load_concepts(root)
    code = card.get("kode_konsep", "")
    if code:
        prefix = "S" if jenis == "sim" else "Q"
        if not code.startswith(prefix) or code not in concepts:
            errors.append(f"SIM-07/QNT-01: kode_konsep '{code}' tidak ada di tabel {prefix} PENGEMBANGAN_200QB.md")
        elif _is_concept_used(root, code, concepts[code], jenis):
            errors.append(f"SIM-07/QNT-01: kode_konsep '{code}' sudah pernah dipakai")

    pname = card.get("nama_proyek", "")
    if pname:
        if not re.match(r"^[A-Za-z][A-Za-z0-9_-]*$", pname):
            errors.append(f"UMM-07: nama_proyek '{pname}' bukan satu kata valid")
        else:
            ref_words = _reference_words(root)
            if pname.lower() not in ref_words:
                errors.append(f"UMM-07: nama_proyek '{pname}' tidak ditemukan di reference.md")
            if _is_project_name_used(root, pname):
                errors.append(f"UMM-07: nama_proyek '{pname}' sudah dipakai proyek lain")

    today_wita = datetime.now(ZoneInfo("Asia/Makassar")).strftime("%Y-%m-%d")
    if card.get("tanggal_wita") and card["tanggal_wita"] != today_wita:
        errors.append(f"UMM-10: tanggal_wita '{card['tanggal_wita']}' != tanggal WITA '{today_wita}'")
    exp_day = _expected_day_session(root, today_wita)
    if card.get("nomor_hari_sesi") and exp_day and card["nomor_hari_sesi"] != exp_day:
        errors.append(f"UMM-10: nomor_hari_sesi '{card['nomor_hari_sesi']}' != harapan '{exp_day}'")

    # Step 4: Check prompt body references standard version or all wajib IDs, and no conflicting numbers
    if lock_hash:
        has_ver_ref = bool(re.search(rf"ikuti\s+standar\s+`?{re.escape(lock_hash)}`?", text, re.IGNORECASE))
        req_ids = _required_rule_ids(root, jenis, bahasa)
        missing_ids = [rid for rid in sorted(req_ids) if rid not in text]
        if not has_ver_ref and missing_ids:
            errors.append(f"PRE-04: prompt tidak menyebut 'ikuti standar {lock_hash}' atau ID wajib: {missing_ids[:5]}")

    if jenis == "sim" and re.search(r"\bskala\s*[:=]?\s*13a\b", text, re.IGNORECASE):
        errors.append("SIM-01: isi prompt menyebut skala '13a' yang bertentangan dengan '11e'/'11e15'/'11e15r'")
    if jenis == "sim" and skala == "11e15r" and re.search(r"(?<!\d)97[.,]?200(?!\d)", text):
        errors.append("SIM-16: isi prompt menyebut skenario 97.200 yang bertentangan dengan skala '11e15r' (9.720)")
    if jenis == "sim" and skala == "11e15" and re.search(r"(?<!\d)9[.,]?720(?!\d)", text):
        errors.append("SIM-16: isi prompt menyebut skenario 9.720 yang bertentangan dengan skala '11e15' (97.200)")
    if re.search(r"\bjumlah_tes\s*[:=]\s*[2-9]\d*\b", text, re.IGNORECASE):
        errors.append("UMM-01: isi prompt menyebut jumlah_tes > 1")

    # Step 5: Repo condition
    branch_res = _git(root, "rev-parse", "--abbrev-ref", "HEAD")
    if branch_res.stdout.strip() != "main":
        errors.append(f"PRE-05: HEAD berada di branch '{branch_res.stdout.strip()}', wajib 'main'")
    unmerged = _git(root, "ls-files", "--unmerged")
    if unmerged.stdout.strip():
        errors.append("PRE-05: terdapat konflik merge pada indeks git")

    pytest_bin = root / ".venv" / "bin" / "pytest"
    cmd = [str(pytest_bin), "-q"] if pytest_bin.exists() else [sys.executable, "-m", "pytest", "-q"]
    pt = subprocess.run(cmd, cwd=root, capture_output=True, text=True, check=False)
    if pt.returncode != 0:
        errors.append(f"UMM-12: pytest -q gagal sebelum mulai (kode {pt.returncode})")

    return errors


def run_preflight(prompt_path: Path, root: Path = ROOT_DEFAULT) -> int:
    record_baseline(root)
    errors = validate_prompt(prompt_path, root=root)
    if errors:
        for e in errors:
            print(f"[PELANGGARAN] {e}", file=sys.stderr)
        rollback.run_rollback(root)
        print("GAGAL PRAFLIGHT", file=sys.stderr)
        return 1
    print("PRAFLIGHT LULUS: baseline tercatat di .git/qb_baseline.json")
    return 0


def main(argv: list[str] | None = None) -> int:
    p = argparse.ArgumentParser(description="Gerbang praflight 200QB.")
    p.add_argument("--prompt", required=True, type=Path, help="Path berkas prompt sesi")
    p.add_argument("--root", type=Path, default=ROOT_DEFAULT, help="Root direktori repo")
    args = p.parse_args(argv)
    return run_preflight(args.prompt.resolve(), root=args.root.resolve())


if __name__ == "__main__":
    raise SystemExit(main())
