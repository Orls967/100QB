#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "materials.hpp"
#include "registry.hpp"

namespace zunft {

constexpr std::size_t SITE_TEMPLATES_PER_ECO = 20;

struct HeritageSiteTemplate {
    std::size_t eco_id;
    std::size_t template_idx;
    const char* site_code;
    double base_backlog_work;
    double decay_sensitivity;
    double shoring_requirement;
    double visitor_priority;
    double permit_complexity;
    double authenticity_exposure;
};

const std::array<HeritageSiteTemplate, NUM_ECOSYSTEMS * SITE_TEMPLATES_PER_ECO>& heritage_site_catalog();
bool verify_heritage_templates(const Registry& reg);
std::vector<double> compute_site_urgency_scores(DisruptionProfile disruption);

} // namespace zunft
