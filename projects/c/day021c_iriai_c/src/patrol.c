#include "patrol.h"

IriaiPatrolOut iriai_patrol_and_replant_plots(const IriaiPatrolIn* in, const IriaiForestState* st) {
    IriaiCapProfile cp = iriai_cap_profile(in->capacity, in->policy, in->placebo_zero);
    int64_t opened = cp.base_ranger_slot;

    if (iriai_disruption_active(in->disruption, in->tick) && in->disruption == 8) {
        opened = (opened * 60) / 100; // D8_RangerShortage
    }
    if (!in->placebo_zero) {
        if (in->policy == 4) opened = (opened * 134) / 100;
        else if (in->policy == 5) opened = (opened * 126) / 100;
    }

    int64_t avail = in->free_slots_before + opened;
    int64_t used = avail / 4 + in->poached_wood / 25;
    if (!in->is_peak_season) used = avail / 6 + in->poached_wood / 25;
    if (used > avail) used = avail;

    int64_t no_show = (!in->placebo_zero && in->policy == 5) ? (opened * 13) / 100 : (opened * 3) / 100;
    if (no_show > avail - used) no_show = avail - used;

    int64_t offseason_idle = 0;
    if (!in->is_peak_season) {
        int64_t rem = avail - used - no_show;
        int64_t rate = 34;
        if (!in->placebo_zero && in->policy == 4) rate = 54;
        else if (!in->placebo_zero && in->policy == 3) rate = 42;
        offseason_idle = (rem * rate) / 100;
    }

    int64_t pat_wait = (in->poached_wood / 8) + (in->free_slots_before / 4);
    if (!in->placebo_zero && in->policy == 4) pat_wait = (pat_wait * 62) / 100;

    int64_t rec = 0;
    for (int c = 0; c < IRIAI_NUM_CLUSTERS; ++c) rec += st->recovery_streak[c];

    return (IriaiPatrolOut){opened, used, no_show, offseason_idle, pat_wait, rec};
}
