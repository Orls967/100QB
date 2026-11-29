"""Unit tests for domain modules: ecosystem_simulators, graph, contracts, shocks, svg_templates."""

import os
import sys
import unittest
import xml.etree.ElementTree as ET

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(__file__)), "src"))

from benchmarks_report import compute_role_family_benchmarks, format_run_report_markdown, verify_scenario_replay
from contract_market import audit_contract_rules, evaluate_contract_negotiation
from disruption_shocks import audit_disruption_profiles, build_all_disruption_trajectories
from ecosystem_simulators import ECOSYSTEM_SIMULATORS, run_all_16_ecosystem_diagnostics
from entities_registry import build_entities_registry, build_entity_vectors
from interactions import build_all_pairs_tables, evaluate_scenario
from material_flow_graph import (
    build_ecosystem_flow_matrix,
    build_ecosystem_offer_matrix,
    build_role_family_interaction_counts,
    compute_symbiosis_graph_summary,
    verify_graph_conservation,
)
from roles_catalog import build_role_compat_matrix, build_roles_catalog
from svg_templates import (
    render_heatmap_16x16_svg,
    render_pareto_scatter_svg,
    render_stacked_balance_svg,
    render_timeline_curve_svg,
)


class TestDomainModules(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.roles = build_roles_catalog()
        cls.entities = build_entities_registry(cls.roles)
        cls.compat = build_role_compat_matrix(cls.roles)
        cls.tables = build_all_pairs_tables(cls.entities, cls.roles, cls.compat)
        cls.vecs = build_entity_vectors(cls.entities)

    def test_all_16_ecosystem_simulators(self) -> None:
        self.assertEqual(len(ECOSYSTEM_SIMULATORS), 16)
        diags = run_all_16_ecosystem_diagnostics()
        self.assertEqual(len(diags), 16)
        for d in diags:
            self.assertTrue(d.ledger.is_balanced())
            self.assertGreater(d.virgin_displaced_kg, 0)
            self.assertGreater(d.virgin_co2e_avoided_kg, d.synthetic_co2e_kg)

    def test_symbiosis_graph_and_conservation(self) -> None:
        offer_mat = build_ecosystem_offer_matrix(self.tables)
        self.assertEqual(offer_mat.shape, (16, 16))
        cons = verify_graph_conservation(offer_mat)
        self.assertTrue(cons["balanced"])
        summary = compute_symbiosis_graph_summary(self.tables)
        self.assertEqual(summary.total_directed_edges, 295_392)
        self.assertGreater(summary.active_cross_eco_links, 0)
        fam_mat = build_role_family_interaction_counts(self.vecs["role_idx"], self.tables.pair_from, self.tables.pair_to)
        self.assertEqual(fam_mat.shape, (22, 22))
        self.assertEqual(int(fam_mat.sum()), 295_392)

    def test_contract_market_and_disruptions(self) -> None:
        ca = audit_contract_rules()
        self.assertTrue(ca["frictions_monotonic"])
        ev = evaluate_contract_negotiation(2, 3, 140, 20, 25, 5000, 1000, 3000)
        self.assertTrue(ev.accepted)
        da = audit_disruption_profiles()
        self.assertEqual(da["num_profiles"], 8)
        trajs = build_all_disruption_trajectories()
        self.assertEqual(len(trajs[0].step_capacity_bp), 336)

    def test_role_family_benchmarks_and_replay(self) -> None:
        rfb = compute_role_family_benchmarks(self.roles, self.tables, self.vecs["role_idx"])
        self.assertEqual(len(rfb), 22)
        res = evaluate_scenario(self.tables, 0, 0, 2, 2, 1, 1, 0)
        rep = verify_scenario_replay(self.tables, [res])
        self.assertTrue(rep["replay_exact"])
        md = format_run_report_markdown(1, 0.5, "abc", "def", [0.7] * 16, [0.6] * 9)
        self.assertIn("Mottainai Run Report", md)

    def test_svg_templates_valid_xml(self) -> None:
        s1 = render_stacked_balance_svg("Balance", "Sub", ["E0", "E1"], [10, 20], [30, 25], [5, 5], [3, 4], [2, 1])
        s2 = render_pareto_scatter_svg("Pareto", "Sub", [("P0", 10.0, 0.5, True), ("P1", 15.0, 0.6, True)])
        s3 = render_heatmap_16x16_svg("Heat", "Sub", [[float(i + j) for j in range(16)] for i in range(16)])
        s4 = render_timeline_curve_svg("Time", "Sub", [0.5, 0.6, 0.7, 0.8])
        for s in (s1, s2, s3, s4):
            ET.fromstring(s.encode("utf-8"))


if __name__ == "__main__":
    unittest.main()
