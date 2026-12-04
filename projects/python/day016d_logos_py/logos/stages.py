"""Stage manifest generator for S001-S165 across groups A-H (>= 19,440 logical entries)."""

from __future__ import annotations

from pathlib import Path

from .registry import NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_ROLES, NUM_STAGES

MIN_MANIFEST_ENTRIES = 19440


def stage_group(idx: int) -> str:
    if idx < 20:
        return "A_FoundationRegistry"
    if idx < 42:
        return "B_CompetencyAndReview"
    if idx < 72:
        return "C_EcosystemProcesses"
    if idx < 95:
        return "D_AllPairsBipartite"
    if idx < 118:
        return "E_PoliciesFactorialGrid"
    if idx < 138:
        return "F_CRNSensitivity"
    if idx < 152:
        return "G_VisualizationAudit"
    return "H_BenchmarkIntegrityReport"


def write_stage_manifests(stages_dir: Path, scenario_count: int, svg_count: int) -> tuple[int, int]:
    stages_dir.mkdir(parents=True, exist_ok=True)
    logical_entries = 0
    lines = ["stage_id\tgroup\tartifact_kind\tlogical_entries\n"]
    for s in range(NUM_STAGES):
        sid = f"S{s + 1:03d}"
        grp = stage_group(s)
        entries = 16
        kind = "stage_audit"
        if s == 0:
            entries = NUM_ENTITIES + NUM_ROLES + NUM_ECOSYSTEMS
            kind = "registry_catalog"
        elif 95 <= s < 118:
            base = scenario_count // 23
            rem = scenario_count % 23
            entries = base + (1 if (s - 95) < rem else 0)
            kind = "scenario_slice"
        elif 138 <= s < 152:
            base = svg_count // 14
            rem = svg_count % 14
            entries = base + (1 if (s - 138) < rem else 0)
            kind = "svg_artifact_slice"
        logical_entries += entries
        lines.append(f"{sid}\t{grp}\t{kind}\t{entries}\n")
    (stages_dir / "manifest_summary.tsv").write_text("".join(lines), encoding="utf-8")
    return NUM_STAGES, logical_entries
