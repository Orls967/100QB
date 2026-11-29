"""Unit tests for day010j (Python)."""

import unittest

from rng import FNV_OFFSET, fnv1a_bytes, sample_crn_shock
from scenario import build_factorial_jobs, run_factorial
from selftest import run_selftest
from stats import fmt_fp4


class TestDay010j(unittest.TestCase):
    def test_selftest(self) -> None:
        st = run_selftest()
        self.assertTrue(st.all_ok)

    def test_worker_parity_small(self) -> None:
        jobs = build_factorial_jobs(True)

        def hash_for(w: int) -> int:
            recs = run_factorial(jobs, w)
            h = FNV_OFFSET
            for r in recs:
                line = f"{fmt_fp4(r.est_prob_fp)}:{fmt_fp4(r.mangrove_spread)}:{fmt_fp4(r.coral_est)}".encode("utf-8")
                h = fnv1a_bytes(line, h)
            return h

        h1 = hash_for(1)
        h2 = hash_for(2)
        h4 = hash_for(4)
        self.assertEqual(h1, h2)
        self.assertEqual(h2, h4)

    def test_crn_deterministic(self) -> None:
        self.assertEqual(sample_crn_shock(3, 19), sample_crn_shock(3, 19))


if __name__ == "__main__":
    unittest.main()
