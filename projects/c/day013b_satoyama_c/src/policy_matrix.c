#include "policy_matrix.h"

#include <math.h>
#include <string.h>

void sy_build_policy_matrix(const SyScenarioRow *rows,
                            uint32_t n_rows,
                            SyPolicyMatrix *out) {
    memset(out, 0, sizeof(*out));

    for (uint32_t i = 0; i < n_rows; ++i) {
        const SyScenarioRow *r = &rows[i];
        uint16_t p = r->pol_id;
        if (p >= SY_NUM_POLICIES) continue;

        if (r->prc_id < SY_NUM_PRICES) {
            out->pol_x_prc[p][r->prc_id] += r->satoyama_resilience;
            out->cnt_prc[p][r->prc_id]++;
        }
        if (r->cap_id < SY_NUM_CAPACITIES) {
            out->pol_x_cap[p][r->cap_id] += r->satoyama_resilience;
            out->cnt_cap[p][r->cap_id]++;
        }
        if (r->con_id < SY_NUM_CONTRACTS) {
            out->pol_x_con[p][r->con_id] += r->satoyama_resilience;
            out->cnt_con[p][r->con_id]++;
        }
    }

    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        for (uint32_t k = 0; k < SY_NUM_PRICES; ++k) {
            if (out->cnt_prc[p][k] > 0U) out->pol_x_prc[p][k] /= (double)out->cnt_prc[p][k];
        }
        for (uint32_t k = 0; k < SY_NUM_CAPACITIES; ++k) {
            if (out->cnt_cap[p][k] > 0U) out->pol_x_cap[p][k] /= (double)out->cnt_cap[p][k];
        }
        for (uint32_t k = 0; k < SY_NUM_CONTRACTS; ++k) {
            if (out->cnt_con[p][k] > 0U) out->pol_x_con[p][k] /= (double)out->cnt_con[p][k];
        }
    }

    double p0 = 0.0, p4 = 0.0, c0 = 0.0, c4 = 0.0;
    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        p0 += out->pol_x_prc[p][0];
        p4 += out->pol_x_prc[p][SY_NUM_PRICES - 1U];
        c0 += out->pol_x_cap[p][0];
        c4 += out->pol_x_cap[p][SY_NUM_CAPACITIES - 1U];
    }
    out->price_elasticity_slope = (p4 - p0) / (double)SY_NUM_POLICIES;
    out->capacity_elasticity_slope = (c4 - c0) / (double)SY_NUM_POLICIES;
}

bool sy_verify_policy_matrix_invariants(const SyPolicyMatrix *pm, uint32_t n_rows) {
    uint32_t s_prc = 0, s_cap = 0, s_con = 0;
    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        for (uint32_t k = 0; k < SY_NUM_PRICES; ++k) {
            s_prc += pm->cnt_prc[p][k];
            if (!isfinite(pm->pol_x_prc[p][k])) return false;
        }
        for (uint32_t k = 0; k < SY_NUM_CAPACITIES; ++k) {
            s_cap += pm->cnt_cap[p][k];
            if (!isfinite(pm->pol_x_cap[p][k])) return false;
        }
        for (uint32_t k = 0; k < SY_NUM_CONTRACTS; ++k) {
            s_con += pm->cnt_con[p][k];
            if (!isfinite(pm->pol_x_con[p][k])) return false;
        }
    }
    return (s_prc == n_rows && s_cap == n_rows && s_con == n_rows &&
            isfinite(pm->price_elasticity_slope) &&
            isfinite(pm->capacity_elasticity_slope));
}
