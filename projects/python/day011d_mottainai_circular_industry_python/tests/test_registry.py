"""Unit tests for 176 canonical roles, 544 entities, and 16 ecosystems."""

import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(__file__)), "src"))

from config import (
    ECOSYSTEMS,
    ENTITIES_PER_ECOSYSTEM,
    MIN_ENTITIES_PER_ROLE,
    NUM_ECOSYSTEMS,
    NUM_ENTITIES,
    NUM_ROLES,
    NUM_ROLE_FAMILIES,
    ROLES_PER_FAMILY,
)
from entities_registry import audit_registry, build_entities_registry, build_entity_vectors
from role_profiles import audit_role_authorization_coverage, build_role_workload_profiles
from roles_catalog import build_role_compat_matrix, build_roles_catalog, role_family_summary


class TestRegistry(unittest.TestCase):
    def setUp(self) -> None:
        self.roles = build_roles_catalog()
        self.entities = build_entities_registry(self.roles)

    def test_exact_176_roles_22_families(self) -> None:
        self.assertEqual(len(self.roles), NUM_ROLES)
        self.assertEqual(NUM_ROLES, 176)
        fam_sum = role_family_summary(self.roles)
        self.assertEqual(len(fam_sum), NUM_ROLE_FAMILIES)
        self.assertEqual(NUM_ROLE_FAMILIES, 22)
        for fam_id, count in fam_sum.items():
            self.assertEqual(count, ROLES_PER_FAMILY, f"Family {fam_id} count mismatch")

    def test_unique_role_ids_names_and_jobdesks(self) -> None:
        ids = {r.role_id for r in self.roles}
        names = {r.role_name for r in self.roles}
        jobdesks = {r.jobdesk for r in self.roles}
        self.assertEqual(len(ids), 176)
        self.assertEqual(len(names), 176)
        self.assertEqual(len(jobdesks), 176)

    def test_exact_544_entities_34_per_ecosystem(self) -> None:
        self.assertEqual(len(self.entities), NUM_ENTITIES)
        self.assertEqual(NUM_ENTITIES, 544)
        self.assertEqual(len(ECOSYSTEMS), NUM_ECOSYSTEMS)
        self.assertEqual(NUM_ECOSYSTEMS, 16)
        audit = audit_registry(self.entities, self.roles)
        self.assertEqual(audit["unique_entity_ids"], 544)
        self.assertEqual(audit["unused_roles"], 0)
        self.assertGreaterEqual(audit["min_entities_per_role"], MIN_ENTITIES_PER_ROLE)
        self.assertTrue(audit["exact_34_per_eco"])
        self.assertEqual(audit["eco_counts_min"], ENTITIES_PER_ECOSYSTEM)
        self.assertEqual(audit["eco_counts_max"], ENTITIES_PER_ECOSYSTEM)

    def test_role_compat_matrix_bounds(self) -> None:
        mat = build_role_compat_matrix(self.roles)
        self.assertEqual(mat.shape, (176, 176))
        self.assertGreaterEqual(int(mat.min()), 1000)
        self.assertLessEqual(int(mat.max()), 9950)

    def test_entity_vectors_and_workload_profiles(self) -> None:
        vecs = build_entity_vectors(self.entities)
        for k in ("eco_id", "role_idx", "capacity_kg", "unit_cost", "qual_tol_ppm", "init_stock_kg"):
            self.assertEqual(len(vecs[k]), 544)
        profiles = build_role_workload_profiles(self.roles)
        cov = audit_role_authorization_coverage(profiles)
        self.assertEqual(cov["total_roles"], 176)
        self.assertGreater(cov["originate_capable"], 0)
        self.assertGreater(cov["assay_capable"], 0)
        self.assertGreater(cov["recovery_capable"], 0)
        self.assertGreater(cov["contract_capable"], 0)
        self.assertGreater(cov["audit_capable"], 0)


if __name__ == "__main__":
    unittest.main()
