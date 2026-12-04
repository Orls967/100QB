"""Single selftest function for Logos (PY-04, SIM-05, SIM-13)."""

from __future__ import annotations

import os

os.environ["OMP_NUM_THREADS"] = "1"
os.environ["OPENBLAS_NUM_THREADS"] = "1"

from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from logos.audit import check_hand_fixtures, verify_all_scenario_bounds
from logos.bipartite_metrics import verify_bipartite_invariants
from logos.competency_curves import verify_competency_trajectory_invariants
from logos.complexity_model import verify_complexity_fixtures
from logos.dispatch_rules import verify_dispatch_rules_fixtures
from logos.domain_diagnostics import run_full_grid_diagnostics
from logos.eco_rules import verify_ecosystem_rules_fixtures
from logos.ecosystem_profiles import audit_all_ecosystem_profiles, check_ecosystem_profile_invariants
from logos.federation_ledger import check_federation_conservation
from logos.output import hash_results_fnv1a
from logos.pairs import PairsWorkspace
from logos.policy_analysis import verify_pol8_interaction_stress_fixture, verify_tradeoff_detector_fixture
from logos.queue_analytics import compute_queue_stability, verify_ledger_totals
from logos.registry import DIRECTED_PAIRS, audit_registry, build_registry
from logos.review_triage import verify_triage_fixtures
from logos.rng import derive_seed, fnv1a_bytes, make_generator
from logos.routing_latency import verify_routing_latency_fixtures
from logos.scenarios import ScenarioParams, build_small_grid, run_batch, run_ecosystem_benchmarks, run_one
from logos.schedule_capacity import verify_shift_overlap_fixtures
from logos.terminology_memory import verify_terminology_fixtures


def test_logos_selftest() -> None:
    # 1. PCG64 PRNG determinism & FNV-1a check
    g1 = make_generator(derive_seed(12345, 7))
    g2 = make_generator(derive_seed(12345, 7))
    assert (g1.random(16) == g2.random(16)).all()
    assert fnv1a_bytes(b"logos") != 0

    # 2. Registry audit (1020 entities, 330 roles >=3x, unique jobdesks, 30 ecos x 34)
    reg = build_registry()
    unused, min_role, dup_jobs, eco_mis = audit_registry(reg)
    assert unused == 0 and min_role >= 3 and dup_jobs == 0 and eco_mis == 0

    # 3. Hand-calculated fixtures & domain invariant checks
    assert check_hand_fixtures()
    assert run_full_grid_diagnostics(reg).all_ok()
    assert verify_ecosystem_rules_fixtures(reg)
    assert verify_bipartite_invariants(reg)
    assert verify_competency_trajectory_invariants()
    assert verify_triage_fixtures()
    assert verify_terminology_fixtures()
    assert verify_dispatch_rules_fixtures()
    assert verify_shift_overlap_fixtures(reg)
    assert verify_routing_latency_fixtures()
    assert verify_complexity_fixtures()
    assert verify_tradeoff_detector_fixture()
    assert verify_pol8_interaction_stress_fixture()
    benches = run_ecosystem_benchmarks(reg)
    assert check_ecosystem_profile_invariants(audit_all_ecosystem_profiles(reg, benches))

    # 4. All-pairs bitmap, independent ledgers, negative hole control, & pair sensitivity
    ws = PairsWorkspace(reg)
    p0 = ScenarioParams(0, 0, 0, 0, 0, 0, 0)
    r0 = run_one(ws, reg, p0)
    assert r0.observed_pairs == DIRECTED_PAIRS and r0.missing_pairs == 0 and r0.self_pairs == 0
    assert r0.request_residual == 0 and r0.review_residual == 0

    r_hole = run_one(ws, reg, p0, inject_hole=(1, 2))
    assert r_hole.missing_pairs == 1 and r_hole.observed_pairs == DIRECTED_PAIRS - 1

    reg_sens = build_registry()
    reg_sens.ent_beta_a[:34] += 4.0
    reg_sens.ent_lang_pair[0] = (reg_sens.ent_lang_pair[0] + 1) % 12
    ws_sens = PairsWorkspace(reg_sens)
    r_sens = run_one(ws_sens, reg_sens, p0)
    assert abs(r_sens.pair_score_index - r0.pair_score_index) > 1e-9

    # 5. Worker parity 1 vs 4 (multiprocessing spawn) & ledger/queue conservation
    sub_grid = build_small_grid()[:24]
    out1 = run_batch(sub_grid, 1)
    out4 = run_batch(sub_grid, 4)
    assert hash_results_fnv1a(out1) == hash_results_fnv1a(out4)
    ok_led, _, _ = verify_ledger_totals(out1)
    ok_bnd, bad_bnd = verify_all_scenario_bounds(out1)
    assert ok_bnd and bad_bnd == 0
    assert ok_led and check_federation_conservation(out1) and compute_queue_stability(out1).is_finite

    # 6. Placebo bit-identical to POL_0 control on zero-label path (SIM-13)
    p_plac = ScenarioParams(0, 0, 0, 0, 0, 0, 5, is_placebo=True)
    r_plac = run_one(ws, reg, p_plac)
    for attr in ("first_pass_quality_rate", "postreview_defect_rate", "requests_completed_per_tick", "request_wait_median_tick"):
        b_ctrl = struct.pack(">d", getattr(r0, attr))
        b_plac = struct.pack(">d", getattr(r_plac, attr))
        assert b_ctrl == b_plac
