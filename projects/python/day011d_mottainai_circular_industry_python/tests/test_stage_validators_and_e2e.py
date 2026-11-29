"""End-to-end tests for stage validators, small pipeline, and results.json schema."""

import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(__file__)), "src"))

from main import audit_output_dir, execute_full_pipeline
from stage_validators import validate_results_json_schema, validate_stage_manifest


class TestStageValidatorsAndE2E(unittest.TestCase):
    def test_small_pipeline_88_stages_and_audit(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            ctx = execute_full_pipeline(tmp, small=True, workers=4, check_parity=False)
            self.assertEqual(len(ctx.stages), 88)
            st_val = validate_stage_manifest(tmp)
            self.assertTrue(st_val["ok"])
            self.assertEqual(st_val["found"], 88)

            res_val = validate_results_json_schema(os.path.join(tmp, "results.json"))
            self.assertTrue(res_val["ok"])
            self.assertEqual(res_val["criteria_count"], 12)
            self.assertEqual(res_val["stages_completed"], 88)

            rep = audit_output_dir(tmp)
            self.assertEqual(rep["csv_count"], 144)
            self.assertEqual(rep["bad_csvs"], 0)
            self.assertEqual(rep["svg_count"], 4096)
            self.assertEqual(rep["bad_svgs"], 0)


if __name__ == "__main__":
    unittest.main()
