"""Explicit 88-stage (S01-S88) catalog and metadata validator for day011d."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, Tuple

from config import NUM_STAGES


@dataclass(frozen=True)
class StageCatalogEntry:
    stage_id: str
    group: str
    name: str
    description: str


STAGE_CATALOG_88: Tuple[StageCatalogEntry, ...] = (
    StageCatalogEntry(
        stage_id="S01",
        group="A",
        name="config_snapshot",
        description="Stage S01 (Group A): config snapshot",
    ),
    StageCatalogEntry(
        stage_id="S02",
        group="A",
        name="units_spec",
        description="Stage S02 (Group A): units spec",
    ),
    StageCatalogEntry(
        stage_id="S03",
        group="A",
        name="master_seed",
        description="Stage S03 (Group A): master seed",
    ),
    StageCatalogEntry(
        stage_id="S04",
        group="A",
        name="roles_176",
        description="Stage S04 (Group A): roles 176",
    ),
    StageCatalogEntry(
        stage_id="S05",
        group="A",
        name="entities_544",
        description="Stage S05 (Group A): entities 544",
    ),
    StageCatalogEntry(
        stage_id="S06",
        group="A",
        name="ecosystems_16",
        description="Stage S06 (Group A): ecosystems 16",
    ),
    StageCatalogEntry(
        stage_id="S07",
        group="A",
        name="schema_lock",
        description="Stage S07 (Group A): schema lock",
    ),
    StageCatalogEntry(
        stage_id="S08",
        group="A",
        name="registry_fixture",
        description="Stage S08 (Group A): registry fixture",
    ),
    StageCatalogEntry(
        stage_id="S09",
        group="A",
        name="initial_ledger",
        description="Stage S09 (Group A): initial ledger",
    ),
    StageCatalogEntry(
        stage_id="S10",
        group="A",
        name="selftest_gate",
        description="Stage S10 (Group A): selftest gate",
    ),
    StageCatalogEntry(
        stage_id="S11",
        group="A",
        name="id_audit",
        description="Stage S11 (Group A): id audit",
    ),
    StageCatalogEntry(
        stage_id="S12",
        group="B",
        name="material_categories",
        description="Stage S12 (Group B): material categories",
    ),
    StageCatalogEntry(
        stage_id="S13",
        group="B",
        name="quality_model",
        description="Stage S13 (Group B): quality model",
    ),
    StageCatalogEntry(
        stage_id="S14",
        group="B",
        name="contamination_rules",
        description="Stage S14 (Group B): contamination rules",
    ),
    StageCatalogEntry(
        stage_id="S15",
        group="B",
        name="degradation_rules",
        description="Stage S15 (Group B): degradation rules",
    ),
    StageCatalogEntry(
        stage_id="S16",
        group="B",
        name="conversion_fixture",
        description="Stage S16 (Group B): conversion fixture",
    ),
    StageCatalogEntry(
        stage_id="S17",
        group="B",
        name="zero_contam_ctrl",
        description="Stage S17 (Group B): zero contam ctrl",
    ),
    StageCatalogEntry(
        stage_id="S18",
        group="B",
        name="zero_cap_ctrl",
        description="Stage S18 (Group B): zero cap ctrl",
    ),
    StageCatalogEntry(
        stage_id="S19",
        group="B",
        name="range_audit",
        description="Stage S19 (Group B): range audit",
    ),
    StageCatalogEntry(
        stage_id="S20",
        group="B",
        name="mass_balance_check",
        description="Stage S20 (Group B): mass balance check",
    ),
    StageCatalogEntry(
        stage_id="S21",
        group="B",
        name="process_summary",
        description="Stage S21 (Group B): process summary",
    ),
    StageCatalogEntry(
        stage_id="S22",
        group="B",
        name="material_ledger",
        description="Stage S22 (Group B): material ledger",
    ),
    StageCatalogEntry(
        stage_id="S23",
        group="C",
        name="eco_rule_E0",
        description="Stage S23 (Group C): eco rule E0",
    ),
    StageCatalogEntry(
        stage_id="S24",
        group="C",
        name="eco_rule_E1",
        description="Stage S24 (Group C): eco rule E1",
    ),
    StageCatalogEntry(
        stage_id="S25",
        group="C",
        name="eco_rule_E2",
        description="Stage S25 (Group C): eco rule E2",
    ),
    StageCatalogEntry(
        stage_id="S26",
        group="C",
        name="eco_rule_E3",
        description="Stage S26 (Group C): eco rule E3",
    ),
    StageCatalogEntry(
        stage_id="S27",
        group="C",
        name="eco_rule_E4",
        description="Stage S27 (Group C): eco rule E4",
    ),
    StageCatalogEntry(
        stage_id="S28",
        group="C",
        name="eco_rule_E5",
        description="Stage S28 (Group C): eco rule E5",
    ),
    StageCatalogEntry(
        stage_id="S29",
        group="C",
        name="eco_rule_E6",
        description="Stage S29 (Group C): eco rule E6",
    ),
    StageCatalogEntry(
        stage_id="S30",
        group="C",
        name="eco_rule_E7",
        description="Stage S30 (Group C): eco rule E7",
    ),
    StageCatalogEntry(
        stage_id="S31",
        group="C",
        name="eco_rule_E8",
        description="Stage S31 (Group C): eco rule E8",
    ),
    StageCatalogEntry(
        stage_id="S32",
        group="C",
        name="eco_rule_E9",
        description="Stage S32 (Group C): eco rule E9",
    ),
    StageCatalogEntry(
        stage_id="S33",
        group="C",
        name="all_16_eco_benchmarks",
        description="Stage S33 (Group C): all 16 eco benchmarks",
    ),
    StageCatalogEntry(
        stage_id="S34",
        group="D",
        name="pair_generator",
        description="Stage S34 (Group D): pair generator",
    ),
    StageCatalogEntry(
        stage_id="S35",
        group="D",
        name="offer_response",
        description="Stage S35 (Group D): offer response",
    ),
    StageCatalogEntry(
        stage_id="S36",
        group="D",
        name="compatibility_gate",
        description="Stage S36 (Group D): compatibility gate",
    ),
    StageCatalogEntry(
        stage_id="S37",
        group="D",
        name="contract_rules",
        description="Stage S37 (Group D): contract rules",
    ),
    StageCatalogEntry(
        stage_id="S38",
        group="D",
        name="rejection_rules",
        description="Stage S38 (Group D): rejection rules",
    ),
    StageCatalogEntry(
        stage_id="S39",
        group="D",
        name="pair_fixture",
        description="Stage S39 (Group D): pair fixture",
    ),
    StageCatalogEntry(
        stage_id="S40",
        group="D",
        name="bitmap_audit",
        description="Stage S40 (Group D): bitmap audit",
    ),
    StageCatalogEntry(
        stage_id="S41",
        group="D",
        name="count_295392",
        description="Stage S41 (Group D): count 295392",
    ),
    StageCatalogEntry(
        stage_id="S42",
        group="D",
        name="reference_trace",
        description="Stage S42 (Group D): reference trace",
    ),
    StageCatalogEntry(
        stage_id="S43",
        group="D",
        name="missing_self_audit",
        description="Stage S43 (Group D): missing self audit",
    ),
    StageCatalogEntry(
        stage_id="S44",
        group="D",
        name="interaction_summary",
        description="Stage S44 (Group D): interaction summary",
    ),
    StageCatalogEntry(
        stage_id="S45",
        group="E",
        name="policies_9",
        description="Stage S45 (Group E): policies 9",
    ),
    StageCatalogEntry(
        stage_id="S46",
        group="E",
        name="policy_cost_audit",
        description="Stage S46 (Group E): policy cost audit",
    ),
    StageCatalogEntry(
        stage_id="S47",
        group="E",
        name="job_generator",
        description="Stage S47 (Group E): job generator",
    ),
    StageCatalogEntry(
        stage_id="S48",
        group="E",
        name="job_count_check",
        description="Stage S48 (Group E): job count check",
    ),
    StageCatalogEntry(
        stage_id="S49",
        group="E",
        name="deterministic_exec",
        description="Stage S49 (Group E): deterministic exec",
    ),
    StageCatalogEntry(
        stage_id="S50",
        group="E",
        name="scenario_csvs",
        description="Stage S50 (Group E): scenario csvs",
    ),
    StageCatalogEntry(
        stage_id="S51",
        group="E",
        name="aggregates",
        description="Stage S51 (Group E): aggregates",
    ),
    StageCatalogEntry(
        stage_id="S52",
        group="E",
        name="policy_contrast",
        description="Stage S52 (Group E): policy contrast",
    ),
    StageCatalogEntry(
        stage_id="S53",
        group="E",
        name="eco_results_16",
        description="Stage S53 (Group E): eco results 16",
    ),
    StageCatalogEntry(
        stage_id="S54",
        group="E",
        name="grid_manifest",
        description="Stage S54 (Group E): grid manifest",
    ),
    StageCatalogEntry(
        stage_id="S55",
        group="E",
        name="ledger_audit",
        description="Stage S55 (Group E): ledger audit",
    ),
    StageCatalogEntry(
        stage_id="S56",
        group="F",
        name="sentinels_48",
        description="Stage S56 (Group F): sentinels 48",
    ),
    StageCatalogEntry(
        stage_id="S57",
        group="F",
        name="sentinel_traces",
        description="Stage S57 (Group F): sentinel traces",
    ),
    StageCatalogEntry(
        stage_id="S58",
        group="F",
        name="replications",
        description="Stage S58 (Group F): replications",
    ),
    StageCatalogEntry(
        stage_id="S59",
        group="F",
        name="crn_paired",
        description="Stage S59 (Group F): crn paired",
    ),
    StageCatalogEntry(
        stage_id="S60",
        group="F",
        name="ci95_intervals",
        description="Stage S60 (Group F): ci95 intervals",
    ),
    StageCatalogEntry(
        stage_id="S61",
        group="F",
        name="sens_quality",
        description="Stage S61 (Group F): sens quality",
    ),
    StageCatalogEntry(
        stage_id="S62",
        group="F",
        name="sens_virgin_price",
        description="Stage S62 (Group F): sens virgin price",
    ),
    StageCatalogEntry(
        stage_id="S63",
        group="F",
        name="sens_rlog_capacity",
        description="Stage S63 (Group F): sens rlog capacity",
    ),
    StageCatalogEntry(
        stage_id="S64",
        group="F",
        name="sens_contamination",
        description="Stage S64 (Group F): sens contamination",
    ),
    StageCatalogEntry(
        stage_id="S65",
        group="F",
        name="convergence",
        description="Stage S65 (Group F): convergence",
    ),
    StageCatalogEntry(
        stage_id="S66",
        group="F",
        name="equity_gini",
        description="Stage S66 (Group F): equity gini",
    ),
    StageCatalogEntry(
        stage_id="S67",
        group="G",
        name="viz_16_ecosystems",
        description="Stage S67 (Group G): viz 16 ecosystems",
    ),
    StageCatalogEntry(
        stage_id="S68",
        group="G",
        name="viz_material_flow",
        description="Stage S68 (Group G): viz material flow",
    ),
    StageCatalogEntry(
        stage_id="S69",
        group="G",
        name="viz_quality",
        description="Stage S69 (Group G): viz quality",
    ),
    StageCatalogEntry(
        stage_id="S70",
        group="G",
        name="viz_capacity",
        description="Stage S70 (Group G): viz capacity",
    ),
    StageCatalogEntry(
        stage_id="S71",
        group="G",
        name="viz_virgin_sub",
        description="Stage S71 (Group G): viz virgin sub",
    ),
    StageCatalogEntry(
        stage_id="S72",
        group="G",
        name="viz_cost_emission",
        description="Stage S72 (Group G): viz cost emission",
    ),
    StageCatalogEntry(
        stage_id="S73",
        group="G",
        name="gallery_html",
        description="Stage S73 (Group G): gallery html",
    ),
    StageCatalogEntry(
        stage_id="S74",
        group="G",
        name="xml_size_audit",
        description="Stage S74 (Group G): xml size audit",
    ),
    StageCatalogEntry(
        stage_id="S75",
        group="G",
        name="determinism",
        description="Stage S75 (Group G): determinism",
    ),
    StageCatalogEntry(
        stage_id="S76",
        group="G",
        name="hash_manifest",
        description="Stage S76 (Group G): hash manifest",
    ),
    StageCatalogEntry(
        stage_id="S77",
        group="G",
        name="criteria_eval",
        description="Stage S77 (Group G): criteria eval",
    ),
    StageCatalogEntry(
        stage_id="S78",
        group="H",
        name="bench_role_eco",
        description="Stage S78 (Group H): bench role eco",
    ),
    StageCatalogEntry(
        stage_id="S79",
        group="H",
        name="full_run_validation",
        description="Stage S79 (Group H): full run validation",
    ),
    StageCatalogEntry(
        stage_id="S80",
        group="H",
        name="anti_vacuous_audit",
        description="Stage S80 (Group H): anti vacuous audit",
    ),
    StageCatalogEntry(
        stage_id="S81",
        group="H",
        name="size_audit",
        description="Stage S81 (Group H): size audit",
    ),
    StageCatalogEntry(
        stage_id="S82",
        group="H",
        name="policy_comparison",
        description="Stage S82 (Group H): policy comparison",
    ),
    StageCatalogEntry(
        stage_id="S83",
        group="H",
        name="interaction_recap",
        description="Stage S83 (Group H): interaction recap",
    ),
    StageCatalogEntry(
        stage_id="S84",
        group="H",
        name="replay_check",
        description="Stage S84 (Group H): replay check",
    ),
    StageCatalogEntry(
        stage_id="S85",
        group="H",
        name="final_manifest",
        description="Stage S85 (Group H): final manifest",
    ),
    StageCatalogEntry(
        stage_id="S86",
        group="H",
        name="metric_docs",
        description="Stage S86 (Group H): metric docs",
    ),
    StageCatalogEntry(
        stage_id="S87",
        group="H",
        name="results_json_prep",
        description="Stage S87 (Group H): results json prep",
    ),
    StageCatalogEntry(
        stage_id="S88",
        group="H",
        name="run_report",
        description="Stage S88 (Group H): run report",
    ),
)


def verify_stage_catalog_88() -> Dict[str, object]:
    """Verify all 88 stages S01..S88 are uniquely defined across groups A..H."""
    ids = {s.stage_id for s in STAGE_CATALOG_88}
    grps = {s.group for s in STAGE_CATALOG_88}
    return {"count": len(STAGE_CATALOG_88), "unique_ids": len(ids), "groups": len(grps), "ok": len(ids) == NUM_STAGES and len(grps) == 8}
