#include "boundary.hpp"

#include <algorithm>
#include <cmath>

namespace catasto {

double compute_boundary_error(
    const ParcelRecord& p,
    const EcosystemSpec& eco,
    const BoundaryContext& ctx,
    Xoshiro256PP& rng) {
    double err = rng.beta(eco.base_error_alpha, eco.base_error_beta);

    double dat_mult = 0.65;
    double datum_bias = 0.0;
    if (ctx.data_quality_id == 1) dat_mult = 1.10;
    else if (ctx.data_quality_id == 2) dat_mult = 1.25;
    else if (ctx.data_quality_id == 3) {
        dat_mult = (p.cluster_id == 4 || p.cluster_id == 7) ? 1.45 : 1.05;
    } else if (ctx.data_quality_id == 4) {
        dat_mult = 1.35;
        datum_bias = 0.045;
    }

    err = err * dat_mult + datum_bias;

    double marker_age = rng.weibull(1.6, eco.marker_decay_scale);
    if (marker_age > 180.0) {
        err *= 1.12;
    }

    if (p.method == SurveyMethod::TotalStation) err *= 0.82;
    else if (p.method == SurveyMethod::CommunitySketch) err *= 1.16;
    else if (p.method == SurveyMethod::SatelliteDrone) {
        if (p.terrain == TerrainKind::OpenRural || p.terrain == TerrainKind::OpenUrban) {
            err *= 0.80;
        } else if (p.terrain == TerrainKind::CanopyForest || p.terrain == TerrainKind::TideCoastal) {
            err *= 1.18;
        }
    }

    if (ctx.policy_id == 1) {
        err *= 1.18;
    } else if (ctx.policy_id == 3 || ctx.policy_id == 8) {
        if (p.terrain == TerrainKind::OpenRural || p.terrain == TerrainKind::OpenUrban) {
            err *= 0.82;
        } else if (p.terrain == TerrainKind::CanopyForest || p.terrain == TerrainKind::TideCoastal) {
            err *= 1.16;
        }
    } else if (ctx.policy_id == 6) {
        if (p.terrain == TerrainKind::OpenRural) {
            err *= 0.96;
        } else {
            err *= 1.10;
        }
    } else if (ctx.policy_id == 7 && ctx.tick < 210) {
        err *= 1.06;
    }

    if (ctx.active_subsidence && (p.cluster_id == 0 || p.cluster_id == 1)) {
        err *= 1.45;
    }
    if (ctx.active_flood && p.terrain == TerrainKind::TideCoastal) {
        err *= 1.60;
    }
    if (ctx.active_concession && p.terrain == TerrainKind::CanopyForest) {
        err *= 1.38;
    }

    return std::max(0.001, std::min(0.95, err));
}

bool detect_overlap(
    ParcelRecord& p,
    const EcosystemSpec& eco,
    const BoundaryContext& ctx,
    Xoshiro256PP& rng,
    AreaLedger& area_ledger) {
    p.boundary_error = compute_boundary_error(p, eco, ctx, rng);

    double base_overlap = p.boundary_error * (0.45 + 0.35 * rng.uniform_u01());
    if (p.has_duplicate_title) base_overlap += 0.08;
    if (ctx.active_concession && p.terrain == TerrainKind::CanopyForest) base_overlap += 0.14;
    if (ctx.policy_id == 6 && p.terrain != TerrainKind::OpenRural) base_overlap += 0.04;
    if (ctx.policy_id == 1) base_overlap += 0.03;

    p.overlap_ratio = std::max(0.0, std::min(0.90, base_overlap));
    p.overlap_area_unit = static_cast<int64_t>(std::llround(static_cast<double>(p.area_unit) * p.overlap_ratio));

    double trigger_thresh = 0.075;
    if (ctx.policy_id == 4) trigger_thresh = 0.062;  // opportunistic complaints under title fund
    if (ctx.policy_id == 6 && p.terrain == TerrainKind::OpenRural) trigger_thresh = 0.095;

    if (p.overlap_ratio >= trigger_thresh && p.overlap_area_unit > 0) {
        p.is_disputed = true;
        area_ledger.clean_area_unit -= p.area_unit;
        area_ledger.disputed_open_area_unit += p.area_unit;
        return true;
    }
    return false;
}

}  // namespace catasto
