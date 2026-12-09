#include "patrol.hpp"
#include "forage.hpp"
#include <algorithm>

namespace allmend {

PatrolStepOutput EnforceBordersAndPatrol(const PatrolStepInput& in, const PastureState& st) {
    auto cp = capacity_profile(in.capacity, in.policy, in.placebo_zero);
    int64_t opened = cp.base_patrol_slot;

    if (!in.placebo_zero) {
        if (in.policy == 4) opened = (opened * 134) / 100; // POL_4 expands BoundaryRangers
        else if (in.policy == 5) opened = (opened * 126) / 100; // POL_5 pre-booked permit slots
    }

    int64_t avail = in.free_slots_before + opened;
    int64_t patrol_used = std::min(avail, avail / 4 + in.trespass_herds);
    if (!in.is_summer) {
        patrol_used = std::min(avail, avail / 6 + in.trespass_herds);
    }

    int64_t no_show = (!in.placebo_zero && in.policy == 5) ? (opened * 13) / 100 : (opened * 3) / 100;
    no_show = std::min(no_show, avail - patrol_used);

    int64_t winter_idle = 0;
    if (!in.is_summer) {
        int64_t rem = avail - patrol_used - no_show;
        int64_t rate = 34;
        if (!in.placebo_zero && in.policy == 4) rate = 54;
        else if (!in.placebo_zero && in.policy == 3) rate = 42;
        winter_idle = (rem * rate) / 100;
    }

    int64_t tres_wait = in.trespass_herds * 2;
    if (!in.placebo_zero && in.policy == 4) {
        tres_wait = (tres_wait * 62) / 100; // POL_4 cuts trespass response wait
    }

    int64_t rec = 0;
    for (int c = 0; c < NUM_CLUSTERS; ++c) {
        rec += st.recovery_streak[c];
    }

    return {opened, patrol_used, no_show, winter_idle, tres_wait, rec};
}

} // namespace allmend
