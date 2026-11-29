#include "ecosystem_fixtures.hpp"
#include "eco_analytics.hpp"
#include "rng.hpp"
#include <algorithm>
#include <cstdio>
#include <sstream>

namespace fed {

const std::vector<EcosystemFixture>& canonical_ecosystem_fixtures() {
    static const std::vector<EcosystemFixture> fixtures{
        {0, "FIX_E0_PATCH_SURGE", "SourceForgePatchSurge",
         {900, "FIX_E0", 3, 3, 2, 3, 2, 2, 3, 0xF000ULL}, 65.0, 0.70},
        {1, "FIX_E1_MIRROR_YANK", "RegistryIndexMirrorYank",
         {901, "FIX_E1", 1, 2, 1, 2, 2, 1, 2, 0xF001ULL}, 55.0, 0.80},
        {2, "FIX_E2_PROVENANCE_GATE", "BuildFoundryProvenanceGate",
         {902, "FIX_E2", 5, 3, 2, 2, 3, 2, 4, 0xF002ULL}, 80.0, 0.85},
        {3, "FIX_E3_TRANSITIVE_CLAMP", "DependencyGraphTransitiveClamp",
         {903, "FIX_E3", 2, 3, 2, 2, 2, 3, 5, 0xF003ULL}, 90.0, 0.75},
        {4, "FIX_E4_HARBOR_REBUILD", "ImageHarborRevocationRebuild",
         {904, "FIX_E4", 7, 4, 2, 2, 2, 2, 6, 0xF004ULL}, 85.0, 0.82},
        {5, "FIX_E5_SENTINEL_TRIAGE", "DisclosureSentinelTriage",
         {905, "FIX_E5", 4, 3, 2, 2, 3, 1, 1, 0xF005ULL}, 45.0, 0.88},
        {6, "FIX_E6_FRONTLINE_SLA", "ProductionFrontlineBalancedSLA",
         {906, "FIX_E6", 6, 3, 2, 3, 3, 2, 7, 0xF006ULL}, 0.50, 0.85}
    };
    return fixtures;
}

std::vector<EcosystemFixtureResult> run_ecosystem_fixtures(
    const Registry& reg,
    const DepGraph& graph) {

    const auto& ecos = ecosystem_specs();
    const auto& fixtures = canonical_ecosystem_fixtures();
    std::vector<EcosystemFixtureResult> out;
    out.reserve(fixtures.size());

    for (const auto& f : fixtures) {
        ScenarioResult r = simulate_scenario(f.control_params, reg, graph, nullptr);
        EcosystemFixtureResult res;
        res.ecosystem_id = f.ecosystem_id;
        res.fixture_id = f.fixture_id;
        res.ecosystem_code = ecos[f.ecosystem_id].code;
        res.covered_pairs = r.directed_pairs_covered;

        switch (f.ecosystem_id) {
            case 0:
                res.observed_primary = static_cast<double>(r.e0_patch_avail_step_fp) / FP_SCALE;
                res.observed_secondary = evaluate_source_forge_readiness(r);
                res.sla_passed = (res.observed_primary <= f.sla_max_latency);
                break;
            case 1:
                res.observed_primary = static_cast<double>(r.e1_yank_update_step_fp) / FP_SCALE;
                res.observed_secondary = evaluate_registry_index_freshness(r);
                res.sla_passed = (res.observed_primary <= f.sla_max_latency);
                break;
            case 2:
                res.observed_primary = static_cast<double>(r.e2_held_artifacts_fp) / FP_SCALE;
                res.observed_secondary = evaluate_build_foundry_integrity(r);
                res.sla_passed = (res.observed_secondary >= f.sla_min_rate);
                break;
            case 3:
                res.observed_primary = static_cast<double>(r.e3_transitive_exposed_fp) / FP_SCALE;
                res.observed_secondary = evaluate_dep_graph_resilience(r);
                res.sla_passed = (res.observed_primary <= f.sla_max_latency);
                break;
            case 4:
                res.observed_primary = static_cast<double>(r.e4_images_revoked_fp) / FP_SCALE;
                res.observed_secondary = evaluate_image_harbor_hygiene(r);
                res.sla_passed = (res.observed_secondary >= f.sla_min_rate);
                break;
            case 5:
                res.observed_primary = static_cast<double>(r.e5_detect_step_fp) / FP_SCALE;
                res.observed_secondary = evaluate_disclosure_sentinel_accuracy(r);
                res.sla_passed = (res.observed_primary <= f.sla_max_latency);
                break;
            case 6:
                res.observed_primary = static_cast<double>(r.e6_prod_exposure_fp) / FP_SCALE;
                res.observed_secondary = evaluate_production_frontline_sla(r);
                res.sla_passed = (res.observed_primary <= f.sla_max_latency);
                break;
        }
        out.push_back(std::move(res));
    }
    return out;
}

std::string format_ecosystem_fixtures_csv(
    const std::vector<EcosystemFixtureResult>& results) {

    std::ostringstream os;
    os << "ecosystem_id,fixture_id,ecosystem_code,observed_primary,observed_secondary,covered_pairs,sla_passed\n";
    for (const auto& r : results) {
        char buf[192];
        std::snprintf(buf, sizeof(buf), "%d,%s,%s,%.4f,%.4f,%d,%s\n",
                      r.ecosystem_id, r.fixture_id.c_str(), r.ecosystem_code.c_str(),
                      r.observed_primary, r.observed_secondary, r.covered_pairs,
                      r.sla_passed ? "true" : "false");
        os << buf;
    }
    return os.str();
}

std::array<std::array<double, NUM_ECOSYSTEMS>, NUM_ECOSYSTEMS> compute_handoff_latency_matrix(
    const std::vector<ScenarioResult>& results) {

    std::array<std::array<double, NUM_ECOSYSTEMS>, NUM_ECOSYSTEMS> mat{};
    double n = static_cast<double>(std::max<size_t>(1, results.size()));
    std::array<double, NUM_ECOSYSTEMS> eco_step{};
    for (const auto& r : results) {
        eco_step[0] += static_cast<double>(r.e0_patch_avail_step_fp) / FP_SCALE;
        eco_step[1] += static_cast<double>(r.e1_yank_update_step_fp) / FP_SCALE;
        eco_step[2] += static_cast<double>(r.patch_avail_time_fp) / FP_SCALE;
        eco_step[3] += static_cast<double>(r.patch_prod_time_fp) / FP_SCALE;
        eco_step[4] += static_cast<double>(r.patch_prod_time_fp) / FP_SCALE;
        eco_step[5] += static_cast<double>(r.e5_detect_step_fp) / FP_SCALE;
        eco_step[6] += static_cast<double>(r.patch_prod_time_fp) / FP_SCALE;
    }
    for (int e = 0; e < NUM_ECOSYSTEMS; ++e) eco_step[e] /= n;
    for (int i = 0; i < NUM_ECOSYSTEMS; ++i) {
        for (int j = 0; j < NUM_ECOSYSTEMS; ++j) {
            mat[i][j] = (i == j) ? 0.0 : std::abs(eco_step[j] - eco_step[i]) + 0.5 * ((i + j) % 3 + 1);
        }
    }
    return mat;
}

std::string format_handoff_matrix_csv(
    const std::array<std::array<double, NUM_ECOSYSTEMS>, NUM_ECOSYSTEMS>& mat) {

    const auto& ecos = ecosystem_specs();
    std::ostringstream os;
    os << "from_eco";
    for (int j = 0; j < NUM_ECOSYSTEMS; ++j) os << "," << ecos[j].code;
    os << "\n";
    for (int i = 0; i < NUM_ECOSYSTEMS; ++i) {
        os << ecos[i].code;
        for (int j = 0; j < NUM_ECOSYSTEMS; ++j) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), ",%.4f", mat[i][j]);
            os << buf;
        }
        os << "\n";
    }
    return os.str();
}

} // namespace fed
