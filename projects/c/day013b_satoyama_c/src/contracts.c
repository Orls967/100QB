#include "contracts.h"

#include <math.h>
#include <string.h>

void sy_build_contract_report(const SyRegistry *reg,
                              const SyPairTable *pt,
                              SyContractReport *out) {
    memset(out, 0, sizeof(*out));

    for (uint32_t b = 0; b < SY_STEP_BINS; ++b) {
        out->step_bins[b].bin_id = b;
        out->step_bins[b].start_step = b * 86U;
        out->step_bins[b].end_step = (b + 1U) * 86U - 1U;
    }

    for (uint32_t k = 0; k < pt->count; ++k) {
        uint16_t st = pt->step[k];
        uint32_t b = (uint32_t)st / 86U;
        if (b < SY_STEP_BINS) {
            out->step_bins[b].pair_count++;
            out->total_step_pairs++;
        }
    }

    for (uint32_t b = 0; b < SY_STEP_BINS; ++b) {
        out->step_bins[b].share_pct =
            (out->total_step_pairs > 0U)
                ? (100.0 * (double)out->step_bins[b].pair_count / (double)out->total_step_pairs)
                : 0.0;
    }
    out->step_coverage_ok = (out->total_step_pairs == SY_NUM_PAIRS);

    for (uint16_t c = 0; c < SY_NUM_CONTRACTS; ++c) {
        const SyContractSpec *cs = &reg->contracts[c];
        SyContractAuditRow *row = &out->contracts[c];
        row->contract_id = c;
        row->active_pairs = pt->count;
        row->permit_strictness = (double)cs->permit_strict_bp / 3500.0;
        if (row->permit_strictness > 1.0) row->permit_strictness = 1.0;
        row->cross_friction = (double)cs->cross_friction_bp / 10000.0;
    }
}

bool sy_verify_contract_report(const SyContractReport *rep) {
    if (!rep->step_coverage_ok || rep->total_step_pairs != SY_NUM_PAIRS) return false;
    for (uint32_t b = 0; b < SY_STEP_BINS; ++b) {
        if (rep->step_bins[b].pair_count == 0U) return false;
        if (!isfinite(rep->step_bins[b].share_pct)) return false;
    }
    for (uint32_t c = 0; c < SY_NUM_CONTRACTS; ++c) {
        if (rep->contracts[c].active_pairs != SY_NUM_PAIRS) return false;
        if (!isfinite(rep->contracts[c].permit_strictness)) return false;
    }
    return true;
}
