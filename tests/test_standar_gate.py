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
    sim_ts_errs = preflight.validate_prompt(sim_ts, root=repo)
    assert any("SIM-04" in e and "typescript" in e for e in sim_ts_errs)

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

    sim_ts_errs = check_project_standard.check_project(ts_proj, "sim", "typescript", root=tmp_path)
    assert any("typescript" in e and "sim" in e for e in sim_ts_errs)
