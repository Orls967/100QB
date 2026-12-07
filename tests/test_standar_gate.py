"""Gate tests for preflight.py, rollback.py, and check_project_standard.py."""

from __future__ import annotations

import hashlib
import json
import subprocess
import sys
from datetime import datetime
from pathlib import Path
from zoneinfo import ZoneInfo

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

import check_project_standard  # noqa: E402
import compare_sim_code  # noqa: E402
import preflight  # noqa: E402
import rollback  # noqa: E402


def _git(repo: Path, *args: str) -> str:
    res = subprocess.run(["git", *args], cwd=repo, capture_output=True, text=True, check=True)
    return res.stdout.strip()


def _init_temp_repo(tmp_path: Path) -> Path:
    repo = tmp_path / "repo"
    repo.mkdir()
    _git(repo, "init", "-b", "main")
    _git(repo, "config", "user.name", "Orls967")
    _git(repo, "config", "user.email", "2410817210017@mhs.ulm.ac.id")
    (repo / "tracked.txt").write_text("base\n", encoding="utf-8")
    (repo / "dirty_before.txt").write_text("clean\n", encoding="utf-8")
    _git(repo, "add", ".")
    _git(repo, "commit", "-m", "chore: initial commit")
    return repo


def test_preflight(tmp_path: Path) -> None:
    repo = _init_temp_repo(tmp_path)
    standar = repo / "docs" / "standar"
    standar.mkdir(parents=True)
    (standar / "UMUM.md").write_text("- **UMM-01** [wajib]: Satu tes. Bukti: `x`. Cek: `y`.\n", encoding="utf-8")
    (standar / "SIM.md").write_text("- **SIM-01** [wajib]: Skala 11e. Bukti: `x`. Cek: `y`.\n", encoding="utf-8")
    (standar / "BAHASA_C.md").write_text("- **C-01** [wajib]: Layout C. Bukti: `x`. Cek: `y`.\n", encoding="utf-8")

    entries = []
    lock_lines = ["# STANDAR.lock", ""]
    for name in sorted(("BAHASA_C.md", "SIM.md", "UMUM.md")):
        h = hashlib.sha256((standar / name).read_bytes()).hexdigest()
        entries.append((name, h))
        lock_lines.append(f"{h}  {name}")
    combined = hashlib.sha256(
        ("\n".join(f"{n}  {h}" for n, h in sorted(entries)) + "\n").encode("utf-8")
    ).hexdigest()
    lock_lines += ["", f"versi_standar: {combined}"]
    (standar / "STANDAR.lock").write_text("\n".join(lock_lines) + "\n", encoding="utf-8")

    (repo / "docs" / "PENGEMBANGAN_200QB.md").write_text(
        "| S01 | Penjadwalan dermaga | slot sandar | ContainerPorts |\n", encoding="utf-8"
    )
    (repo / "reference.md").write_text("- **Kaizen (改善)** — perbaikan.\n", encoding="utf-8")
    proj_meta = repo / "projects" / "c" / "day014c_gongsheng_c"
    proj_meta.mkdir(parents=True)
    (proj_meta / "meta.json").write_text(
        json.dumps({"day": 14, "session": "c", "date": "2026-12-03"}), encoding="utf-8"
    )
    (repo / "tests").mkdir()
    (repo / "tests" / "test_ok.py").write_text("def test_ok():\n    assert True\n", encoding="utf-8")
    _git(repo, "add", ".")
    _git(repo, "commit", "-m", "chore: setup standard fixture")

    today_wita = datetime.now(ZoneInfo("Asia/Makassar")).strftime("%Y-%m-%d")
    valid_prompt = tmp_path / "valid_prompt.md"
    valid_prompt.write_text(
        f"## KARTU STANDAR\n\n"
        f"jenis: sim\nbahasa: c\nkode_konsep: S01\nnama_proyek: Kaizen\n"
        f"skala: 11e\njumlah_kriteria: 15\nmaks_commit: 10\nmaks_berkas_terlacak: 60\n"
        f"jumlah_tes: 1\nversi_standar: {combined}\ntanggal_wita: {today_wita}\n"
        f"nomor_hari_sesi: day015a\n\n## Tugas\n\nIkuti standar {combined}.\n",
        encoding="utf-8",
    )
    assert preflight.run_preflight(valid_prompt, root=repo) == 0
    assert (repo / ".git" / "qb_baseline.json").exists()

    bad_prompt = tmp_path / "bad_prompt.md"
    bad_prompt.write_text(valid_prompt.read_text(encoding="utf-8").replace("skala: 11e", "skala: 13a"), encoding="utf-8")
    assert preflight.run_preflight(bad_prompt, root=repo) == 1
    assert not (repo / ".git" / "qb_baseline.json").exists()


def test_rollback(tmp_path: Path) -> None:
    repo = _init_temp_repo(tmp_path)
    (repo / "dirty_before.txt").write_text("user_dirty_before\n", encoding="utf-8")
    (repo / "untracked_before.txt").write_text("keep_me\n", encoding="utf-8")

    preflight.record_baseline(repo)

    (repo / "tracked.txt").write_text("modified_after\n", encoding="utf-8")
    (repo / "new_after_dir").mkdir()
    (repo / "new_after_dir" / "new_file.txt").write_text("delete_me\n", encoding="utf-8")
    _git(repo, "add", "tracked.txt")
    _git(repo, "commit", "-m", "feat: commit after baseline")

    assert rollback.run_rollback(repo) == 0
    assert (repo / "dirty_before.txt").read_text(encoding="utf-8") == "user_dirty_before\n"
    assert (repo / "untracked_before.txt").read_text(encoding="utf-8") == "keep_me\n"
    assert (repo / "tracked.txt").read_text(encoding="utf-8") == "base\n"
    assert not (repo / "new_after_dir").exists()
    assert not (repo / ".git" / "qb_baseline.json").exists()


def test_check_project_standard(tmp_path: Path) -> None:
    repo = _init_temp_repo(tmp_path)
    proj = repo / "projects" / "python" / "day015a_kaizen"
    (proj / "tests").mkdir(parents=True)
    spec_text = "# SPEC\n"
    (proj / "SPEC.md").write_text(spec_text, encoding="utf-8")
    (proj / "README.md").write_text("# Kaizen\n", encoding="utf-8")
    (proj / "run.py").write_text("print('ok')\n", encoding="utf-8")
    (proj / "tests" / "test_selftest.py").write_text("def test_selftest():\n    assert True\n", encoding="utf-8")
    (proj / "meta.json").write_text(
        json.dumps(
            {
                "day": 15,
                "session": "a",
                "topic_no": None,
                "type": "quant",
                "language": "python",
                "topic": "Kaizen test",
                "date": "2026-12-04",
            }
        ),
        encoding="utf-8",
    )
    out_dir = repo / "outputs" / "day015a"
    out_dir.mkdir(parents=True)
    spec_sha = hashlib.sha256(spec_text.encode("utf-8")).hexdigest()
    (out_dir / "results.json").write_text(
        json.dumps(
            {
                "spec_sha256": spec_sha,
                "criteria_summary": {
                    "total": 14,
                    "tercapai": 14,
                    "sebagian": 0,
                    "belum_tercapai": 0,
                    "hampa": 0,
                    "belum_diketahui": 0,
                },
                "criteria": [{"id": f"C{i:02d}", "status": "tercapai"} for i in range(1, 15)],
            }
        ),
        encoding="utf-8",
    )
    _git(repo, "add", ".")
    _git(repo, "commit", "-m", "feat: add compliant mock project")

    assert check_project_standard.check_project(proj, "quant", "python", root=repo) == []

    (proj / "tests" / "test_selftest.py").write_text(
        "def test_one():\n    assert True\n\ndef test_two():\n    assert True\n",
        encoding="utf-8",
    )
    errs = check_project_standard.check_project(proj, "quant", "python", root=repo)
    assert any("UMM-01" in e for e in errs)


def test_preflight_cpp_and_typescript_languages(tmp_path: Path) -> None:
    repo = _init_temp_repo(tmp_path)
    standar = repo / "docs" / "standar"
    standar.mkdir(parents=True)
    files_content = {
        "UMUM.md": "- **UMM-01** [wajib]: Satu tes. Bukti: `x`. Cek: `y`.\n",
        "SIM.md": "- **SIM-01** [wajib]: Skala 11e. Bukti: `x`. Cek: `y`.\n",
        "QUANT.md": "- **QNT-07** [wajib]: Quant. Bukti: `x`. Cek: `y`.\n",
        "BAHASA_CPP.md": "- **CPP-01** [wajib]: Layout C++. Bukti: `x`. Cek: `y`.\n",
        "BAHASA_TYPESCRIPT.md": "- **TS-01** [wajib]: Layout TS. Bukti: `x`. Cek: `y`.\n",
    }
    entries = []
    lock_lines = ["# STANDAR.lock", ""]
    for name in sorted(files_content):
        (standar / name).write_text(files_content[name], encoding="utf-8")
        h = hashlib.sha256((standar / name).read_bytes()).hexdigest()
        entries.append((name, h))
        lock_lines.append(f"{h}  {name}")
    combined = hashlib.sha256(
        ("\n".join(f"{n}  {h}" for n, h in sorted(entries)) + "\n").encode("utf-8")
    ).hexdigest()
    lock_lines += ["", f"versi_standar: {combined}"]
    (standar / "STANDAR.lock").write_text("\n".join(lock_lines) + "\n", encoding="utf-8")

    (repo / "docs" / "PENGEMBANGAN_200QB.md").write_text(
        "| S01 | Penjadwalan dermaga | slot sandar | ContainerPorts |\n"
        "| Q01 | Volatility surface | vol | VolSurf |\n",
        encoding="utf-8",
    )
    (repo / "reference.md").write_text("- **Kaizen (改善)** — perbaikan.\n", encoding="utf-8")
    proj_meta = repo / "projects" / "c" / "day014c_gongsheng_c"
    proj_meta.mkdir(parents=True)
    (proj_meta / "meta.json").write_text(
        json.dumps({"day": 14, "session": "c", "date": "2026-12-03"}), encoding="utf-8"
    )
    (repo / "tests").mkdir()
    (repo / "tests" / "test_ok.py").write_text("def test_ok():\n    assert True\n", encoding="utf-8")
    _git(repo, "add", ".")
    _git(repo, "commit", "-m", "chore: setup cpp/ts fixture")

    today_wita = datetime.now(ZoneInfo("Asia/Makassar")).strftime("%Y-%m-%d")

    def _write_card(name: str, jenis: str, bahasa: str, kode: str, skala: str, k: int, mc: int) -> Path:
        p = tmp_path / name
        p.write_text(
            f"## KARTU STANDAR\n\n"
            f"jenis: {jenis}\nbahasa: {bahasa}\nkode_konsep: {kode}\nnama_proyek: Kaizen\n"
            f"skala: {skala}\njumlah_kriteria: {k}\nmaks_commit: {mc}\nmaks_berkas_terlacak: 60\n"
            f"jumlah_tes: 1\nversi_standar: {combined}\ntanggal_wita: {today_wita}\n"
            f"nomor_hari_sesi: day015a\n\n## Tugas\n\nIkuti standar {combined}.\n",
            encoding="utf-8",
        )
        return p

    sim_cpp = _write_card("sim_cpp.md", "sim", "cpp", "S01", "11e", 15, 10)
    assert preflight.validate_prompt(sim_cpp, root=repo) == []

    sim_ts = _write_card("sim_ts.md", "sim", "typescript", "S01", "11e", 15, 10)
    assert preflight.validate_prompt(sim_ts, root=repo) == []

    quant_ts = _write_card("quant_ts.md", "quant", "typescript", "Q01", "penuh", 14, 5)
    assert preflight.validate_prompt(quant_ts, root=repo) == []

    quant_cpp = _write_card("quant_cpp.md", "quant", "cpp", "Q01", "penuh", 14, 5)
    assert preflight.validate_prompt(quant_cpp, root=repo) == []


def test_count_test_functions_cpp_and_typescript(tmp_path: Path) -> None:
    cpp_proj = tmp_path / "cpp_proj"
    (cpp_proj / "tests").mkdir(parents=True)
    (cpp_proj / "tests" / "selftest.cpp").write_text("int main(void) { return 0; }\n", encoding="utf-8")
    assert check_project_standard._count_test_functions(cpp_proj, "cpp") == 1

    ts_proj = tmp_path / "ts_proj"
    (ts_proj / "tests").mkdir(parents=True)
    (ts_proj / "tests" / "selftest.test.ts").write_text(
        'import test from "node:test";\ntest("selftest", () => {});\n',
        encoding="utf-8",
    )
    assert check_project_standard._count_test_functions(ts_proj, "typescript") == 1

    (ts_proj / "tests" / "selftest.test.ts").write_text(
        'import test from "node:test";\ntest("one", () => {});\n  test("two", () => {});\n',
        encoding="utf-8",
    )
    assert check_project_standard._count_test_functions(ts_proj, "typescript") == 2


def _make_sim_mock(
    repo: Path,
    folder_name: str,
    day: int,
    sess: str,
    *,
    self_pairs: int = 0,
    include_small_hash: bool = True,
    makefile_out_dir: str = "OUT_DIR ?= out\n",
    include_manifest_entries: bool = True,
    include_measured_criteria: bool = True,
) -> Path:
    proj = repo / "projects" / "c" / folder_name
    (proj / "tests").mkdir(parents=True, exist_ok=True)
    spec_text = "# SPEC\n"
    (proj / "SPEC.md").write_text(spec_text, encoding="utf-8")
    (proj / "README.md").write_text("# Mock Sim\n", encoding="utf-8")
    (proj / "Makefile").write_text(
        makefile_out_dir
        + "all:\n\t@true\nselftest:\n\t@true\nsmall:\n\t@true\nrun:\n\t@true\nworkers:\n\t@true\nverify:\n\t@true\n",
        encoding="utf-8",
    )
    (proj / "tests" / "selftest.c").write_text("int main(void) { return 0; }\n", encoding="utf-8")
    (proj / "meta.json").write_text(
        json.dumps(
            {
                "day": day,
                "session": sess,
                "topic_no": None,
                "type": "sim",
                "language": "c",
                "topic": "Mock sim",
                "date": "2026-12-05",
            }
        ),
        encoding="utf-8",
    )
    out_dir = repo / "outputs" / f"day{day:03d}{sess}"
    out_dir.mkdir(parents=True, exist_ok=True)
    spec_sha = hashlib.sha256(spec_text.encode("utf-8")).hexdigest()
    det = {"det_csv_fnv1a": "1111222233334444", "run1_hash": "1111222233334444", "run2_hash": "1111222233334444"}
    if include_small_hash:
        det["small_csv_fnv1a"] = "5555666677778888"
    counts = {"logical_lines": 2800, "total_lines": 3200}
    if include_manifest_entries:
        counts["manifest_entries"] = 105500
    if include_measured_criteria:
        criteria = [
            {"id": f"C{i:02d}", "status": "tercapai" if i < 15 else "sebagian", "value": float(i)}
            for i in range(1, 16)
        ]
    else:
        criteria = [{"id": f"C{i:02d}", "status": "tercapai"} for i in range(1, 16)]
    (out_dir / "results.json").write_text(
        json.dumps(
            {
                "spec_lock_hash": spec_sha,
                "counts": counts,
                "all_pairs_audit": {"self_pairs": self_pairs, "missing_pairs": 0},
                "determinism": det,
                "criteria": criteria,
            }
        ),
        encoding="utf-8",
    )
    return proj


def test_sim_post_15g_rules_and_legacy_exemption(tmp_path: Path) -> None:
    repo = _init_temp_repo(tmp_path)

    # Compliant >= 15g
    ok_proj = _make_sim_mock(repo, "day015g_ok_c", 15, "g")
    assert check_project_standard.check_project(ok_proj, "sim", "c", root=repo) == []

    # (a) self_pairs=1020 rejected by SIM-11
    bad_sp = _make_sim_mock(repo, "day015h_badsp_c", 15, "h", self_pairs=1020)
    errs_sp = check_project_standard.check_project(bad_sp, "sim", "c", root=repo)
    assert any("SIM-11" in e for e in errs_sp)

    # (b) missing small_csv_fnv1a rejected by SIM-12
    bad_hash = _make_sim_mock(repo, "day015i_badhash_c", 15, "i", include_small_hash=False)
    errs_hash = check_project_standard.check_project(bad_hash, "sim", "c", root=repo)
    assert any("SIM-12" in e for e in errs_hash)

    # (c) hardcoded OUT_DIR rejected by SIM-15
    bad_mk = _make_sim_mock(repo, "day015j_badmk_c", 15, "j", makefile_out_dir="OUT_DIR := ../../../outputs/day015j\n")
    errs_mk = check_project_standard.check_project(bad_mk, "sim", "c", root=repo)
    assert any("SIM-15" in e for e in errs_mk)

    # (d) LEGACY_SIM_PROJECTS exempt from SIM-11/12/15
    legacy_proj = _make_sim_mock(
        repo,
        "day016a_cursus_c",
        16,
        "a",
        self_pairs=1020,
        include_small_hash=False,
        makefile_out_dir="OUT_DIR := ../../../outputs/day016a\n",
    )
    assert check_project_standard.check_project(legacy_proj, "sim", "c", root=repo) == []


def test_sim_manifest_entries_guard_sim10(tmp_path: Path) -> None:
    repo = _init_temp_repo(tmp_path)
    bad_manifest = _make_sim_mock(repo, "day015k_nomanifest_c", 15, "k", include_manifest_entries=False)
    errs = check_project_standard.check_project(bad_manifest, "sim", "c", root=repo)
    assert any("SIM-10" in e for e in errs)


def test_sim_hardcoded_identical_criteria_guard_umm03(tmp_path: Path) -> None:
    repo = _init_temp_repo(tmp_path)
    bad_criteria = _make_sim_mock(repo, "day015l_hardcoded_c", 15, "l", include_measured_criteria=False)
    errs = check_project_standard.check_project(bad_criteria, "sim", "c", root=repo)
    assert any("UMM-03" in e for e in errs)


def test_compare_sim_code(tmp_path: Path) -> None:
    pa = tmp_path / "proj_a"
    pb = tmp_path / "proj_b"
    (pa / "src").mkdir(parents=True)
    (pb / "src").mkdir(parents=True)
    (pa / "src" / "main.c").write_text(
        "// comment\nint hs_step(int x) {\n    return x + 1;\n}\nint hs_unique_a(void) { return 42; }\n",
        encoding="utf-8",
    )
    (pb / "src" / "main.c").write_text(
        "/* block */\nint bc_step(int x) {\n    return x + 1;\n}\nint bc_unique_b(void) { return 99; }\n",
        encoding="utf-8",
    )
    res = compare_sim_code.compare_projects(pa, pb)
    assert res["total_lines_a"] == 3
    assert res["identical_lines"] == 2
    assert 60.0 < float(res["identical_pct"]) < 70.0
    assert 30.0 < float(res["domain_specific_pct"]) < 40.0


def test_preflight_multilang_sim_tiers(tmp_path: Path) -> None:
    repo = _init_temp_repo(tmp_path)
    standar = repo / "docs" / "standar"
    standar.mkdir(parents=True)
    files_content = {
        "UMUM.md": "- **UMM-01** [wajib]: Satu tes. Bukti: `x`. Cek: `y`.\n",
        "SIM.md": "- **SIM-16** [wajib]: Tier 11e15r. Bukti: `x`. Cek: `y`.\n",
        "SIM_BAHASA.md": "- **SLB-01** [wajib]: Rust sim. Bukti: `x`. Cek: `y`.\n",
        "BAHASA_RUST.md": "- **RST-01** [wajib]: Layout Rust. Bukti: `x`. Cek: `y`.\n",
        "BAHASA_PYTHON.md": "- **PY-01** [wajib]: Layout Python. Bukti: `x`. Cek: `y`.\n",
        "BAHASA_RUBY.md": "- **RB-01** [wajib]: Layout Ruby. Bukti: `x`. Cek: `y`.\n",
    }
    entries = []
    lock_lines = ["# STANDAR.lock", ""]
    for name in sorted(files_content):
        (standar / name).write_text(files_content[name], encoding="utf-8")
        h = hashlib.sha256((standar / name).read_bytes()).hexdigest()
        entries.append((name, h))
        lock_lines.append(f"{h}  {name}")
    combined = hashlib.sha256(
        ("\n".join(f"{n}  {h}" for n, h in sorted(entries)) + "\n").encode("utf-8")
    ).hexdigest()
    lock_lines += ["", f"versi_standar: {combined}"]
    (standar / "STANDAR.lock").write_text("\n".join(lock_lines) + "\n", encoding="utf-8")

    (repo / "docs" / "PENGEMBANGAN_200QB.md").write_text(
        "| S01 | Penjadwalan dermaga | slot sandar | ContainerPorts |\n", encoding="utf-8"
    )
    (repo / "reference.md").write_text("- **Kaizen (改善)** — perbaikan.\n", encoding="utf-8")
    proj_meta = repo / "projects" / "c" / "day014c_gongsheng_c"
    proj_meta.mkdir(parents=True)
    (proj_meta / "meta.json").write_text(
        json.dumps({"day": 14, "session": "c", "date": "2026-12-03"}), encoding="utf-8"
    )
    (repo / "tests").mkdir()
    (repo / "tests" / "test_ok.py").write_text("def test_ok():\n    assert True\n", encoding="utf-8")
    _git(repo, "add", ".")
    _git(repo, "commit", "-m", "chore: setup multilang sim fixture")

    today_wita = datetime.now(ZoneInfo("Asia/Makassar")).strftime("%Y-%m-%d")

    def _card(name: str, bahasa: str, skala: str, body_extra: str = "") -> Path:
        p = tmp_path / name
        p.write_text(
            f"## KARTU STANDAR\n\n"
            f"jenis: sim\nbahasa: {bahasa}\nkode_konsep: S01\nnama_proyek: Kaizen\n"
            f"skala: {skala}\njumlah_kriteria: 15\nmaks_commit: 15\nmaks_berkas_terlacak: 60\n"
            f"jumlah_tes: 1\nversi_standar: {combined}\ntanggal_wita: {today_wita}\n"
            f"nomor_hari_sesi: day015a\n\n## Tugas\n\nIkuti standar {combined}.\n{body_extra}\n",
            encoding="utf-8",
        )
        return p

    assert preflight.validate_prompt(_card("sim_rs.md", "rust", "11e15"), root=repo) == []

    py_11e15_errs = preflight.validate_prompt(_card("sim_py_bad.md", "python", "11e15"), root=repo)
    assert any("SIM-16" in e for e in py_11e15_errs)

    assert preflight.validate_prompt(_card("sim_rb.md", "ruby", "11e15r"), root=repo) == []

    bad_97200 = preflight.validate_prompt(
        _card("sim_rb_97200.md", "ruby", "11e15r", "Grid total 97.200 skenario."), root=repo
    )
    assert any("SIM-16" in e and "97.200" in e for e in bad_97200)


def test_sim_makefile_and_multilang_test_counts(tmp_path: Path) -> None:
    repo = _init_temp_repo(tmp_path)

    # Sim Rust tanpa Makefile ditolak SIM-17
    rs_proj = repo / "projects" / "rust" / "day017a_kaizen_rs"
    (rs_proj / "src").mkdir(parents=True)
    (rs_proj / "tests").mkdir(parents=True)
    (rs_proj / "SPEC.md").write_text("# SPEC\n", encoding="utf-8")
    (rs_proj / "README.md").write_text("# Kaizen\n", encoding="utf-8")
    (rs_proj / "Cargo.toml").write_text('[package]\nname = "kaizen"\nversion = "0.1.0"\n', encoding="utf-8")
    (rs_proj / "src" / "lib.rs").write_text("pub fn run() {}\n", encoding="utf-8")
    (rs_proj / "src" / "main.rs").write_text("fn main() {}\n", encoding="utf-8")
    (rs_proj / "tests" / "selftest.rs").write_text("#[test]\nfn test_all() {}\n", encoding="utf-8")
    (rs_proj / "meta.json").write_text(
        json.dumps(
            {
                "day": 17,
                "session": "a",
                "topic_no": None,
                "type": "sim",
                "language": "rust",
                "topic": "Kaizen",
                "date": "2026-12-06",
            }
        ),
        encoding="utf-8",
    )
    errs_no_mk = check_project_standard.check_project(rs_proj, "sim", "rust", root=repo)
    assert any("SIM-17" in e and "Makefile" in e for e in errs_no_mk)

    # Penghitungan tes = 1 untuk Rust, Go, Python, Ruby, TypeScript
    assert check_project_standard._count_test_functions(rs_proj, "rust") == 1

    go_proj = tmp_path / "go_sim"
    go_proj.mkdir()
    (go_proj / "selftest_test.go").write_text("package sim\nimport \"testing\"\nfunc TestSelftest(t *testing.T) {}\n", encoding="utf-8")
    assert check_project_standard._count_test_functions(go_proj, "go") == 1

    py_proj = tmp_path / "py_sim"
    (py_proj / "tests").mkdir(parents=True)
    (py_proj / "tests" / "test_selftest.py").write_text("def test_selftest():\n    assert True\n", encoding="utf-8")
    assert check_project_standard._count_test_functions(py_proj, "python") == 1

    rb_proj = tmp_path / "rb_sim"
    (rb_proj / "test").mkdir(parents=True)
    (rb_proj / "test" / "test_selftest.rb").write_text("class T\n  def test_selftest\n  end\nend\n", encoding="utf-8")
    assert check_project_standard._count_test_functions(rb_proj, "ruby") == 1

    ts_proj = tmp_path / "ts_sim"
    (ts_proj / "tests").mkdir(parents=True)
    (ts_proj / "tests" / "selftest.test.ts").write_text('import test from "node:test";\ntest("selftest", () => {});\n', encoding="utf-8")
    assert check_project_standard._count_test_functions(ts_proj, "typescript") == 1
