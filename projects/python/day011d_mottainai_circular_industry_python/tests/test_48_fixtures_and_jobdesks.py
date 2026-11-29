"""Unit tests for 48 ecosystem fixtures, 176 bespoke jobdesks, circularity metrics, and gallery audit."""

import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(__file__)), "src"))

from circularity_metrics import compute_circularity_scorecard, summarize_policy_scorecards
from ecosystem_fixtures_16 import build_48_ecosystem_fixtures, verify_48_ecosystem_fixtures
from role_jobdesks_176 import ROLE_JOBDESKS_176, verify_176_jobdesks
from scenario import build_factorial_jobs, run_factorial
from svg_gallery_index import verify_gallery_links
from svg_gen import generate_svg_suite


class TestFixturesJobdesksAndMetrics(unittest.TestCase):
    def test_176_bespoke_jobdesks_unique(self) -> None:
        res = verify_176_jobdesks()
        self.assertTrue(res["all_unique"])
        self.assertEqual(len(ROLE_JOBDESKS_176), 176)

    def test_48_ecosystem_fixtures_all_pass(self) -> None:
        fxs = build_48_ecosystem_fixtures()
        self.assertEqual(len(fxs), 48)
        rep = verify_48_ecosystem_fixtures()
        self.assertTrue(rep["all_passed"])
        self.assertEqual(rep["mismatches"], 0)

    def test_circularity_scorecard(self) -> None:
        jobs = build_factorial_jobs(small=True)[:18]
        results, _ = run_factorial(jobs, workers=1)
        card = compute_circularity_scorecard(results[0])
        self.assertGreaterEqual(card.material_circularity_index, 0.0)
        self.assertLessEqual(card.material_circularity_index, 1.0)
        pol_cards = summarize_policy_scorecards(results)
        self.assertEqual(len(pol_cards), 9)

    def test_gallery_links_auditor(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            generate_svg_suite(tmp, [0.75] * 16, [0.65] * 9, workers=2)
            aud = verify_gallery_links(tmp)
            self.assertTrue(aud["ok"])
            self.assertEqual(aud["links_checked"], 200)
            self.assertEqual(aud["broken"], 0)


if __name__ == "__main__":
    unittest.main()
