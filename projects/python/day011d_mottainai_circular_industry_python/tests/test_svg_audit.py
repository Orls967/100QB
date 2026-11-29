"""Unit tests for SVG XML validity, size limits, and anti-vacuous audit."""

import os
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(__file__)), "src"))

from audit_suite import check_finite_and_bounds, run_anti_vacuous_audit
from config import MAX_SVG_BYTES, MIN_SVGS
from scenario import build_factorial_jobs, run_factorial
from svg_gen import generate_svg_suite


class TestSvgAndAudit(unittest.TestCase):
    def test_svg_generation_3552_valid_xml_under_15kb(self) -> None:
        eco_rec = [0.65 + (i % 6) * 0.04 for i in range(16)]
        pol_rec = [0.58 + i * 0.03 for i in range(9)]
        with tempfile.TemporaryDirectory() as tmp:
            paths, hashes, max_b = generate_svg_suite(tmp, eco_rec, pol_rec, workers=4)
            self.assertGreaterEqual(len(paths), MIN_SVGS)
            self.assertEqual(len(paths), 4096)
            self.assertEqual(len(hashes), 4096)
            self.assertLessEqual(max_b, MAX_SVG_BYTES)
            self.assertTrue(os.path.isfile(os.path.join(tmp, "mottainai_gallery.html")))
            # Spot check XML parse on sample SVGs
            for rel in (paths[0], paths[1000], paths[-1]):
                ET.parse(os.path.join(tmp, rel))

    def test_anti_vacuous_and_bounds(self) -> None:
        jobs = build_factorial_jobs(small=True)[:18]
        results, _ = run_factorial(jobs, workers=1)
        b_rep = check_finite_and_bounds(results)
        self.assertTrue(b_rep["all_ok"])
        flags = run_anti_vacuous_audit(
            results,
            [0.65 + i * 0.015 for i in range(16)],
            [0.55 + i * 0.025 for i in range(9)],
        )
        self.assertEqual(flags, [])


if __name__ == "__main__":
    unittest.main()
