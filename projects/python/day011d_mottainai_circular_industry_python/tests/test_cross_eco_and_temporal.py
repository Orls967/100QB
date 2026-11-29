"""Unit tests for material_specs_db, cross_eco_synergy, temporal_scheduler, entity_state_tracker, and dispatch."""

import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(__file__)), "src"))

from cross_eco_synergy import audit_cross_ecosystem_coverage, build_synergy_lookup
from entities_registry import build_entities_registry
from entity_state_tracker import audit_entity_symmetry, compute_entity_activity_summaries
from interactions import build_all_pairs_tables
from material_specs_db import build_material_quality_matrix, lookup_material_quality, summarize_quality_pass_rates
from policy_mechanisms import evaluate_all_9_policy_cashflows
from role_dispatch_engine import audit_all_22_family_protocols
from roles_catalog import build_role_compat_matrix, build_roles_catalog
from temporal_scheduler import analyze_temporal_schedule, compute_step_series


class TestCrossEcoTemporalAndSpecs(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.roles = build_roles_catalog()
        cls.entities = build_entities_registry(cls.roles)
        cls.compat = build_role_compat_matrix(cls.roles)
        cls.tables = build_all_pairs_tables(cls.entities, cls.roles, cls.compat)

    def test_material_quality_matrix_144(self) -> None:
        mat = build_material_quality_matrix()
        self.assertEqual(len(mat), 144)
        e0_q0 = lookup_material_quality(mat, 0, 0)
        self.assertTrue(e0_q0.passes_default_gate)
        rates = summarize_quality_pass_rates(mat)
        self.assertEqual(len(rates), 9)
        self.assertGreaterEqual(rates["QUAL_0_UltraClean"], rates["QUAL_8_SevereImpurity"])

    def test_cross_ecosystem_synergy_links(self) -> None:
        cov = audit_cross_ecosystem_coverage()
        self.assertTrue(cov["all_16_connected"])
        lkp = build_synergy_lookup()
        self.assertIn((0, 7), lkp)
        self.assertIn((5, 13), lkp)

    def test_temporal_schedule_336_steps(self) -> None:
        aud = analyze_temporal_schedule(self.tables)
        self.assertEqual(aud.num_steps, 336)
        self.assertEqual(aud.total_pairs, 295_392)
        self.assertTrue(aud.all_steps_active)
        series = compute_step_series(self.tables)
        self.assertEqual(len(series["counts"]), 336)
        self.assertEqual(sum(series["counts"]), 295_392)

    def test_entity_state_tracker_543_degree(self) -> None:
        sums = compute_entity_activity_summaries(self.entities, self.tables)
        aud = audit_entity_symmetry(sums)
        self.assertTrue(aud["all_543_degree"])
        self.assertEqual(aud["degree_mismatches"], 0)

    def test_role_dispatch_and_policy_cashflows(self) -> None:
        r_aud = audit_all_22_family_protocols(self.roles)
        self.assertEqual(r_aud["families_verified"], 22)
        ledgers = evaluate_all_9_policy_cashflows()
        self.assertEqual(len(ledgers), 9)
        self.assertEqual(ledgers[0].effective_price_wedge_per_t, 0)


if __name__ == "__main__":
    unittest.main()
