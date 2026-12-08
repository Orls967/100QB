"""Tes unit untuk scripts/build_book_data.py memakai repo mini buatan di tmp_path."""

from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "scripts" / "build_book_data.py"

VALID_SUM_ID = (
    "Model sintetis ini menguji mekanisme antrean diskret pada sepuluh simpul dengan distribusi Poisson dan kontrol deterministik. "
    "Berbeda dari sesi lain, desainnya membandingkan dua aturan prioritas secara langsung."
)
VALID_SUM_EN = (
    "This synthetic model tests discrete queueing across ten nodes using Poisson arrivals and deterministic controls. "
    "Unlike other sessions, the design directly contrasts two priority rules under identical random streams."
)


def _init_git(repo: Path) -> None:
    subprocess.run(["git", "init", "-q"], cwd=repo, check=True)
    subprocess.run(["git", "config", "user.email", "test@example.com"], cwd=repo, check=True)
    subprocess.run(["git", "config", "user.name", "Test"], cwd=repo, check=True)
    subprocess.run(["git", "add", "."], cwd=repo, check=True)
    subprocess.run(["git", "commit", "-q", "-m", "init"], cwd=repo, check=True)


def _make_mini_repo(
    tmp_path: Path,
    *,
    duplicate_id: bool = False,
    extra_svgs: dict[str, str] | None = None,
    summaries_override: dict | None = None,
) -> Path:
    repo = tmp_path / "mini_repo"
    (repo / "projects/rust/day001a_alpha_rs").mkdir(parents=True)
    (repo / "projects/cpp/day001b_beta_cpp").mkdir(parents=True)
    (repo / "projects/go/day001c_gamma_go").mkdir(parents=True)
    (repo / "outputs/day001a/svgs").mkdir(parents=True)
    (repo / "outputs/day001b/svgs").mkdir(parents=True)
    (repo / "docs/project-explanations").mkdir(parents=True)
    (repo / "site/content").mkdir(parents=True)

    rows = [
        "| 1a | 001 | `quant` | `rust` | Alpha: Model Harga Sintetis | 2026-12-01 | [day001a_alpha_rs](projects/rust/day001a_alpha_rs) |",
        "| 1b | 002 | `sim` | `cpp` | Beta: Federasi Jaringan Sintetis | 2026-12-01 | [day001b_beta_cpp](projects/cpp/day001b_beta_cpp) |",
        "| 1c | 003 | `sim` | `go` | Gamma: Simulasi Tanpa Hasil | 2026-12-01 | [day001c_gamma_go](projects/go/day001c_gamma_go) |",
    ]
    if duplicate_id:
        rows.append(rows[0])

    readme = (
        "# Mini Repo\n\n<!-- PROGRESS:START -->\n"
        "| Hari | No. Sesi | Jenis | Bahasa | Topik | Tanggal | Notebook / Kode |\n"
        "|:----:|:--------:|:-----:|:------:|-------|---------|-----------------|\n"
        + "\n".join(rows)
        + "\n<!-- PROGRESS:END -->\n"
    )
    (repo / "README.md").write_text(readme, encoding="utf-8")

    (repo / "projects/rust/day001a_alpha_rs/meta.json").write_text(
        json.dumps({"day": 1, "session": "a", "type": "quant", "language": "rust", "topic": "Alpha: Model Harga Sintetis", "date": "2026-12-01"}),
        encoding="utf-8",
    )
    (repo / "projects/cpp/day001b_beta_cpp/meta.json").write_text(
        json.dumps({"day": 1, "session": "b", "type": "sim", "language": "cpp", "topic": "Beta: Federasi Jaringan Sintetis", "date": "2026-12-01"}),
        encoding="utf-8",
    )
    (repo / "projects/go/day001c_gamma_go/meta.json").write_text(
        json.dumps({"day": 1, "session": "c", "type": "sim", "language": "go", "topic": "Gamma: Simulasi Tanpa Hasil", "date": "2026-12-01"}),
        encoding="utf-8",
    )

    (repo / "outputs/day001a/results.json").write_text(
        json.dumps({
            "run_completed_without_errors": True,
            "runtime": {"elapsed_sec": 1.25},
            "anchors": {"a1_err": 1e-12},
            "criteria": [
                {"id": "C01", "description": "check pass", "status": "pass"},
                {"id": "C02", "description": "check vac", "status": "vacuous"},
                {"id": "C03", "description": "check alien", "status": "mystery_state"},
            ],
            "criteria_summary": {"tercapai": 99, "sebagian": 0, "gagal": 0, "hampa": 0, "unknown": 0},
        }),
        encoding="utf-8",
    )
    (repo / "outputs/day001b/results.json").write_text(
        json.dumps({
            "run_completed_without_errors": True,
            "runtime": {"elapsed_ms": 2500},
            "counts": {"scenario_rows": 120},
            "criteria": [{"id": "C01", "description": "ok", "status": "tercapai"}],
            "hypotheses": [{"id": "H1_Main", "description": "test", "supported": True}],
        }),
        encoding="utf-8",
    )

    (repo / "outputs/day001a/svgs/fig_01.svg").write_text(
        '<svg xmlns="http://www.w3.org/2000/svg" width="10" height="10"><rect width="10" height="10"/></svg>',
        encoding="utf-8",
    )
    if extra_svgs:
        for rel, content in extra_svgs.items():
            p = repo / rel
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(content, encoding="utf-8")

    summaries = summaries_override if summaries_override is not None else {
        "schema_version": 1,
        "sessions": {
            "001a": {"title_en": "Alpha: Synthetic Price Model", "summary_id": VALID_SUM_ID, "summary_en": VALID_SUM_EN},
            "001b": {"title_en": "Beta: Synthetic Network Federation", "summary_id": VALID_SUM_ID, "summary_en": VALID_SUM_EN},
            "001c": {"title_en": "Gamma: Simulation Without Results", "summary_id": VALID_SUM_ID, "summary_en": VALID_SUM_EN},
        },
    }
    (repo / "site/content/summaries.json").write_text(json.dumps(summaries), encoding="utf-8")
    _init_git(repo)
    return repo


def _run_builder(repo: Path, out: Path, check: bool = False) -> subprocess.CompletedProcess[str]:
    cmd = [sys.executable, str(SCRIPT), "--root", str(repo), "--out", str(out)]
    if check:
        cmd.append("--check")
    return subprocess.run(cmd, capture_output=True, text=True, check=False)


def test_deterministic_output(tmp_path: Path) -> None:
    repo = _make_mini_repo(tmp_path)
    out1 = tmp_path / "run1" / "data"
    out2 = tmp_path / "run2" / "data"
    assert _run_builder(repo, out1).returncode == 0
    assert _run_builder(repo, out2).returncode == 0
    files1 = sorted(p.relative_to(out1) for p in out1.rglob("*") if p.is_file())
    files2 = sorted(p.relative_to(out2) for p in out2.rglob("*") if p.is_file())
    assert files1 == files2
    for rel in files1:
        assert (out1 / rel).read_bytes() == (out2 / rel).read_bytes()


def test_status_normalization_and_criteria_summary(tmp_path: Path) -> None:
    repo = _make_mini_repo(tmp_path)
    out = tmp_path / "out" / "data"
    assert _run_builder(repo, out).returncode == 0
    s = json.loads((out / "sessions/001a.json").read_text(encoding="utf-8"))
    by_code = {c["code"]: c for c in s["criteria"]}
    assert by_code["C01"]["status"] == "tercapai"
    assert by_code["C02"]["status"] == "hampa"
    assert by_code["C02"]["status_raw"] == "vacuous"
    assert by_code["C03"]["status"] == "unknown"
    assert s["criteria_summary"] == {"tercapai": 1, "sebagian": 0, "gagal": 0, "hampa": 1, "unknown": 1}


def test_incomplete_session_preserved_with_warning(tmp_path: Path) -> None:
    repo = _make_mini_repo(tmp_path)
    out = tmp_path / "out" / "data"
    assert _run_builder(repo, out).returncode == 0
    idx = json.loads((out / "index.json").read_text(encoding="utf-8"))
    assert idx["counts"]["readme_entries"] == 3
    assert idx["counts"]["total"] == 3
    sim_refs = [ref for day in idx["books"]["sim"]["days"] for ref in day["sessions"]]
    gamma = next(ref for ref in sim_refs if ref["id"] == "001c")
    assert gamma["complete"] is False
    detail = json.loads((out / "sessions/001c.json").read_text(encoding="utf-8"))
    assert any("results.json tidak ada" in w for w in detail["warnings"])


def test_summary_validation_rejects_forbidden_bang_and_percent(tmp_path: Path) -> None:
    bad_cases = [
        VALID_SUM_ID + " Pendekatan ini sangat menarik bagi pembaca.",
        VALID_SUM_ID + " Hasil ini luar biasa!",
        VALID_SUM_ID + " Akurasi mencapai 95% pada semua uji.",
    ]
    for i, bad_id in enumerate(bad_cases):
        case_dir = tmp_path / f"case_{i}"
        bad_sum = {
            "schema_version": 1,
            "sessions": {
                "001a": {"title_en": "Alpha", "summary_id": bad_id, "summary_en": VALID_SUM_EN},
                "001b": {"title_en": "Beta", "summary_id": VALID_SUM_ID, "summary_en": VALID_SUM_EN},
                "001c": {"title_en": "Gamma", "summary_id": VALID_SUM_ID, "summary_en": VALID_SUM_EN},
            },
        }
        repo = _make_mini_repo(case_dir, summaries_override=bad_sum)
        res = _run_builder(repo, case_dir / "out" / "data", check=True)
        assert res.returncode == 1


def test_unsafe_svg_not_copied(tmp_path: Path) -> None:
    svgs = {
        "outputs/day001b/svgs/01_script.svg": '<svg xmlns="http://www.w3.org/2000/svg"><script>alert(1)</script></svg>',
        "outputs/day001b/svgs/02_onload.svg": '<svg xmlns="http://www.w3.org/2000/svg" onload="alert(1)"><rect/></svg>',
        "outputs/day001b/svgs/03_safe.svg": '<svg xmlns="http://www.w3.org/2000/svg"><circle r="5"/></svg>',
    }
    repo = _make_mini_repo(tmp_path, extra_svgs=svgs)
    out = tmp_path / "pub" / "data"
    assert _run_builder(repo, out).returncode == 0
    s = json.loads((out / "sessions/001b.json").read_text(encoding="utf-8"))
    assert len(s["figures"]) == 1
    assert s["figures"][0]["source"].endswith("03_safe.svg")
    assert (tmp_path / "pub/fig/001b/1.svg").is_file()
    assert not (tmp_path / "pub/fig/001b/2.svg").exists()


def test_check_exits_one_for_duplicate_id(tmp_path: Path) -> None:
    repo = _make_mini_repo(tmp_path, duplicate_id=True)
    res = _run_builder(repo, tmp_path / "out" / "data", check=True)
    assert res.returncode == 1
    assert "ganda" in res.stderr.lower()
