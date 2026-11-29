"""Unit tests for 16 ecosystem benchmarks and entity operational state machine."""

import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(__file__)), "src"))

from ecosystem_benchmarks_16 import BENCHMARK_SPECS_16, verify_16_ecosystem_benchmarks
from entity_state_machine import audit_state_machine, transition_entity_state
from stage_catalog_88 import STAGE_CATALOG_88, verify_stage_catalog_88


class TestBenchmarksAndStates(unittest.TestCase):
    def test_16_ecosystem_benchmarks_pass(self) -> None:
        self.assertEqual(len(BENCHMARK_SPECS_16), 16)
        rep = verify_16_ecosystem_benchmarks()
        self.assertTrue(rep["all_passed"], f"Benchmark failures: {rep['failures']}")

    def test_entity_state_machine_all_reachable(self) -> None:
        aud = audit_state_machine()
        self.assertTrue(aud["all_reachable"])
        tr = transition_entity_state("READY", 9100, 100)
        self.assertEqual(tr.next_state, "HIGH_UTIL")

    def test_stage_catalog_88_complete(self) -> None:
        self.assertEqual(len(STAGE_CATALOG_88), 88)
        res = verify_stage_catalog_88()
        self.assertTrue(res["ok"])


if __name__ == "__main__":
    unittest.main()
