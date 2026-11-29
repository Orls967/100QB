"""Unit tests for all-pairs directed interactions (295,392 pairs per scenario)."""

import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(__file__)), "src"))

from config import EXPECTED_DIRECTED_PAIRS, NUM_STEPS
from entities_registry import build_entities_registry
from interactions import audit_pair_bitmap, build_all_pairs_tables, evaluate_scenario
from roles_catalog import build_role_compat_matrix, build_roles_catalog


class TestAllPairsInteractions(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.roles = build_roles_catalog()
        cls.entities = build_entities_registry(cls.roles)
        cls.compat = build_role_compat_matrix(cls.roles)
        cls.tables = build_all_pairs_tables(cls.entities, cls.roles, cls.compat)

    def test_exact_295392_directed_pairs_bitmap(self) -> None:
        bmp = audit_pair_bitmap(self.tables)
        self.assertEqual(bmp["expected_pairs"], EXPECTED_DIRECTED_PAIRS)
        self.assertEqual(bmp["expected_pairs"], 295_392)
        self.assertEqual(bmp["observed_pairs"], 295_392)
        self.assertEqual(bmp["missing_pairs"], 0)
        self.assertEqual(bmp["self_pairs"], 0)

    def test_steps_cover_all_336_timesteps(self) -> None:
        steps = self.tables.pair_step
        self.assertGreaterEqual(int(steps.min()), 0)
        self.assertLess(int(steps.max()), NUM_STEPS)
        self.assertEqual(len(set(steps.tolist())), NUM_STEPS)

    def test_scenario_eval_conservation_and_cross_eco(self) -> None:
        res0 = evaluate_scenario(self.tables, 0, 0, 2, 2, 1, 1, 0)
        self.assertEqual(res0.expected_pairs, 295_392)
        self.assertEqual(res0.observed_pairs, 295_392)
        self.assertEqual(res0.missing_pairs, 0)
        self.assertEqual(res0.self_pairs, 0)
        self.assertEqual(res0.balance_residual_kg, 0)
        self.assertGreater(res0.accepted_pairs, 0)
        self.assertGreater(res0.rejected_pairs, 0)
        self.assertGreater(int(res0.eco_cross_count.sum()), 0)

    def test_policy_improves_over_control(self) -> None:
        res_ctrl = evaluate_scenario(self.tables, 10, 2, 3, 2, 1, 1, 0)
        res_bal = evaluate_scenario(self.tables, 10, 2, 3, 2, 1, 1, 8)
        self.assertEqual(res_ctrl.balance_residual_kg, 0)
        self.assertEqual(res_bal.balance_residual_kg, 0)
        self.assertGreater(res_bal.recovery_ratio, res_ctrl.recovery_ratio)


if __name__ == "__main__":
    unittest.main()
