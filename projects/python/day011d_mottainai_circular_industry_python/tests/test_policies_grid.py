"""Unit tests for 9 policies, 51,840-scenario factorial grid, and analytics."""

import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(__file__)), "src"))

from analytics import compute_all_sensitivity_sweeps, compute_policy_pareto_frontier
from config import NUM_POLICIES, SMALL_SCENARIOS, TOTAL_SCENARIOS
from policies import POLICY_SPECS, audit_policy_table
from scenario import build_factorial_jobs, run_factorial


class TestPoliciesAndGrid(unittest.TestCase):
    def test_9_policies_distinct(self) -> None:
        audit = audit_policy_table()
        self.assertEqual(audit["num_policies"], NUM_POLICIES)
        self.assertEqual(NUM_POLICIES, 9)
        self.assertTrue(audit["all_distinct"])
        self.assertEqual(POLICY_SPECS[0].code, "POL_0_NoIncentive")

    def test_full_grid_51840_and_small_144(self) -> None:
        jobs_full = build_factorial_jobs(small=False)
        self.assertEqual(len(jobs_full), TOTAL_SCENARIOS)
        self.assertEqual(TOTAL_SCENARIOS, 51_840)
        jobs_small = build_factorial_jobs(small=True)
        self.assertEqual(len(jobs_small), SMALL_SCENARIOS)
        self.assertEqual(SMALL_SCENARIOS, 144)

    def test_sensitivity_and_pareto_on_small(self) -> None:
        jobs = build_factorial_jobs(small=True)[:36]
        results, _ = run_factorial(jobs, workers=1)
        sweeps = compute_all_sensitivity_sweeps(results)
        self.assertEqual(len(sweeps), 6)
        frontier = compute_policy_pareto_frontier(results)
        self.assertEqual(len(frontier), 9)
        self.assertTrue(any(p["pareto_optimal"] for p in frontier))


if __name__ == "__main__":
    unittest.main()
