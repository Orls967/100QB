"""Unit tests for material mass balance, contamination gates, and 16 ecosystems."""

import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(__file__)), "src"))

from config import ECOSYSTEMS, NUM_ECOSYSTEMS
from ecosystem_rules import ECOSYSTEM_PROCESS_PROFILES, evaluate_ecosystem_lot, verify_all_16_ecosystem_fixtures
from ecosystems import run_ecosystem_control_benchmarks
from materials import evaluate_lot_conversion, material_category_table, verify_material_fixtures


class TestMaterialsAndEcosystems(unittest.TestCase):
    def test_material_hand_fixtures_and_conservation(self) -> None:
        res = verify_material_fixtures()
        self.assertTrue(res["all_balanced"])
        self.assertEqual(res["clean_reused"], 3560)
        self.assertEqual(res["clean_recovered"], 5340)
        self.assertEqual(res["clean_lost"], 1100)
        self.assertEqual(res["zerocap_stored"], 10000)
        self.assertEqual(res["reject_rejected"], 10000)

    def test_zero_offered_lot(self) -> None:
        lot = evaluate_lot_conversion(0, 100, 1000, 9000, 200, 5000, 3000)
        self.assertTrue(lot.is_balanced())
        self.assertEqual(lot.material_in_kg, 0)

    def test_material_category_table_16(self) -> None:
        tbl = material_category_table()
        self.assertEqual(len(tbl), NUM_ECOSYSTEMS)
        cats = {row["material_category"] for row in tbl}
        self.assertEqual(len(cats), 16)

    def test_16_ecosystem_benchmarks_distinct(self) -> None:
        bench = run_ecosystem_control_benchmarks()
        self.assertEqual(len(bench), 16)
        prim_names = {b.primary_metric_name for b in bench}
        self.assertEqual(len(prim_names), 16)
        prim_vals = {round(b.primary_metric_val, 4) for b in bench}
        self.assertGreaterEqual(len(prim_vals), 10)
        for b in bench:
            self.assertEqual(
                b.material_in_kg,
                b.reused_kg + b.recovered_kg + b.rejected_kg + b.rule_lost_kg + b.stored_kg,
            )

    def test_16_ecosystem_process_fixtures(self) -> None:
        self.assertEqual(len(ECOSYSTEM_PROCESS_PROFILES), 16)
        fix = verify_all_16_ecosystem_fixtures()
        self.assertEqual(len(fix), 16)
        for eco in ECOSYSTEMS:
            self.assertIn(eco.code, fix)
            lot = evaluate_ecosystem_lot(eco.eco_id, 15_000, 200, 50_000)
            self.assertTrue(lot.is_balanced())


if __name__ == "__main__":
    unittest.main()
