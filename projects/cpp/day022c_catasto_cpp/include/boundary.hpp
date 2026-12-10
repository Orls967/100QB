#pragma once

#include "parcel.hpp"
#include "registry.hpp"
#include "rng.hpp"

#include <cstdint>

namespace catasto {

struct BoundaryContext {
    int policy_id;
    int data_quality_id;
    int disturbance_id;
    int tick;
    bool active_subsidence;
    bool active_flood;
    bool active_concession;
};

double compute_boundary_error(
    const ParcelRecord& p,
    const EcosystemSpec& eco,
    const BoundaryContext& ctx,
    Xoshiro256PP& rng);

bool detect_overlap(
    ParcelRecord& p,
    const EcosystemSpec& eco,
    const BoundaryContext& ctx,
    Xoshiro256PP& rng,
    AreaLedger& area_ledger);

}  // namespace catasto
