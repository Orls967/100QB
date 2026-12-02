#include "grid_extensions.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int from_bus;
    int to_bus;
    double x_pu;
    double r_pu;
    double thermal_limit_mw;
    double flow_mw;
    double loading_pct;
    double shadow_price;
    double post_cont_flow_mw;
    double tap_ratio;
} DcBranch;

static void build_network_topology(const PhRegistry *reg, const PhGridCapRegime *kr,
                                   const PhDisruptionProfile *dp, const PhPolicySpec *ps,
                                   DcBranch branches[PH_NUM_ECOSYSTEMS * 2], int *out_nb) {
    int nb = 0;
    const int n = PH_NUM_ECOSYSTEMS;
    for (int i = 0; i < n; ++i) {
        int next = (i + 1) % n;
        int chord = (i + 11) % n;
        double cap_i = (double)reg->ecosystems[i].base_capacity_mw;
        double cap_n = (double)reg->ecosystems[next].base_capacity_mw;
        double cap_c = (double)reg->ecosystems[chord].base_capacity_mw;

        branches[nb].from_bus = i;
        branches[nb].to_bus = next;
        branches[nb].x_pu = 0.06 + 18.0 / (cap_i + cap_n + 80.0);
        branches[nb].r_pu = branches[nb].x_pu * ((double)reg->ecosystems[i].line_loss_bps / 2000.0);
        branches[nb].thermal_limit_mw =
            (cap_i + cap_n) * 0.48 * kr->cap_mult * dp->line_cap_mult *
            (1.0 + 0.16 * ps->interconnector_coord);
        if (branches[nb].thermal_limit_mw < 60.0) branches[nb].thermal_limit_mw = 60.0;
        branches[nb].flow_mw = 0.0;
        branches[nb].loading_pct = 0.0;
        branches[nb].shadow_price = 0.0;
        branches[nb].post_cont_flow_mw = 0.0;
        branches[nb].tap_ratio = 1.0;
        nb++;

        branches[nb].from_bus = i;
        branches[nb].to_bus = chord;
        branches[nb].x_pu = 0.12 + 32.0 / (cap_i + cap_c + 80.0);
        branches[nb].r_pu = branches[nb].x_pu * 0.12;
        branches[nb].thermal_limit_mw =
            (cap_i + cap_c) * 0.36 * kr->cap_mult * dp->line_cap_mult *
            (1.0 + 0.22 * ps->interconnector_coord);
        if (branches[nb].thermal_limit_mw < 45.0) branches[nb].thermal_limit_mw = 45.0;
        branches[nb].flow_mw = 0.0;
        branches[nb].loading_pct = 0.0;
        branches[nb].shadow_price = 0.0;
        branches[nb].post_cont_flow_mw = 0.0;
        branches[nb].tap_ratio = 1.0;
        nb++;
    }
    *out_nb = nb;
}

static void assemble_b_matrix(int n, int nb, const DcBranch *branches, double *B) {
    memset(B, 0, (size_t)(n * n) * sizeof(double));
    for (int k = 0; k < nb; ++k) {
        int u = branches[k].from_bus;
        int v = branches[k].to_bus;
        double b = 1.0 / (branches[k].x_pu * branches[k].tap_ratio);
        B[u * n + u] += b;
        B[v * n + v] += b;
        B[u * n + v] -= b;
        B[v * n + u] -= b;
    }
    B[0] += 1e4;
}

static int solve_cg_btheta(int n, const double *B, const double *inj_pu, double *theta) {
    double r[PH_NUM_ECOSYSTEMS];
    double p[PH_NUM_ECOSYSTEMS];
    double Ap[PH_NUM_ECOSYSTEMS];

    memset(theta, 0, (size_t)n * sizeof(double));
    double r_dot = 0.0;
    for (int i = 0; i < n; ++i) {
        r[i] = inj_pu[i];
        p[i] = r[i];
        r_dot += r[i] * r[i];
    }

    int iters = 0;
    for (int k = 0; k < 120; ++k) {
        if (r_dot < 1e-12) break;
        double pAp = 0.0;
        for (int i = 0; i < n; ++i) {
            double s = 0.0;
            const double *row = &B[i * n];
            for (int j = 0; j < n; ++j) s += row[j] * p[j];
            Ap[i] = s;
            pAp += p[i] * s;
        }
        if (fabs(pAp) < 1e-18) break;
        double alpha = r_dot / pAp;
        double r_next = 0.0;
        for (int i = 0; i < n; ++i) {
            theta[i] += alpha * p[i];
            r[i] -= alpha * Ap[i];
            r_next += r[i] * r[i];
        }
        double beta = r_next / (r_dot > 1e-18 ? r_dot : 1e-18);
        for (int i = 0; i < n; ++i) p[i] = r[i] + beta * p[i];
        r_dot = r_next;
        iters++;
    }
    return iters;
}

static void compute_ptdf_row(int n, const double *B, const DcBranch *br, double ptdf[PH_NUM_ECOSYSTEMS]) {
    double rhs[PH_NUM_ECOSYSTEMS];
    double z[PH_NUM_ECOSYSTEMS];
    memset(rhs, 0, sizeof(rhs));
    rhs[br->from_bus] = 1.0;
    rhs[br->to_bus] = -1.0;
    solve_cg_btheta(n, B, rhs, z);
    double b = 1.0 / br->x_pu;
    for (int bus = 0; bus < n; ++bus) ptdf[bus] = b * z[bus];
}

static void run_scopf_remedial_redispatch(int n, int nb, const double *B, DcBranch *branches,
                                          double *inj_pu, double *theta, const PhPolicySpec *ps) {
    /* Iterative SCOPF remedial redispatch: shift generation from overloaded sending bus to receiving bus */
    for (int pass = 0; pass < 4; ++pass) {
        int overloaded = -1;
        double worst_pct = 100.0;
        for (int b = 0; b < nb; ++b) {
            int u = branches[b].from_bus;
            int v = branches[b].to_bus;
            double flow = (theta[u] - theta[v]) / branches[b].x_pu * 100.0;
            double pct = fabs(flow) / branches[b].thermal_limit_mw * 100.0;
            if (pct > worst_pct) {
                worst_pct = pct;
                overloaded = b;
            }
        }
        if (overloaded < 0) break;

        double ptdf[PH_NUM_ECOSYSTEMS];
        compute_ptdf_row(n, B, &branches[overloaded], ptdf);
        int u = branches[overloaded].from_bus;
        int v = branches[overloaded].to_bus;
        double sens = fabs(ptdf[u] - ptdf[v]);
        if (sens > 1e-4) {
            double shift_pu = (0.12 + 0.25 * ps->nodal_relief) *
                              (branches[overloaded].thermal_limit_mw / 100.0) * 0.15;
            double flow = (theta[u] - theta[v]) / branches[overloaded].x_pu * 100.0;
            if (flow > 0.0) {
                inj_pu[u] -= shift_pu;
                inj_pu[v] += shift_pu;
            } else {
                inj_pu[u] += shift_pu;
                inj_pu[v] -= shift_pu;
            }
            solve_cg_btheta(n, B, inj_pu, theta);
        }
        if (ps->nodal_relief > 0.2) {
            branches[overloaded].tap_ratio = ph_clamp_f64(branches[overloaded].tap_ratio + 0.02, 0.90, 1.12);
        }
    }
}

static void run_lodf_n1_matrix_screen(int n, int nb, const double *B, DcBranch *branches) {
    /* Screen top 20 heaviest branches via PTDF-based LODF */
    for (int k = 0; k < nb && k < 20; ++k) {
        double ptdf_k[PH_NUM_ECOSYSTEMS];
        compute_ptdf_row(n, B, &branches[k], ptdf_k);
        double denom = 1.0 - (ptdf_k[branches[k].from_bus] - ptdf_k[branches[k].to_bus]);
        if (fabs(denom) < 0.05) denom = (denom >= 0.0 ? 0.05 : -0.05);
        double lodf_max = 0.0;
        for (int l = 0; l < nb; ++l) {
            if (l == k) continue;
            double num = ptdf_k[branches[l].from_bus] - ptdf_k[branches[l].to_bus];
            double lodf = num / denom;
            double post_f = fabs(branches[l].flow_mw + lodf * branches[k].flow_mw);
            if (post_f > branches[l].post_cont_flow_mw) {
                branches[l].post_cont_flow_mw = post_f;
            }
            if (fabs(lodf) > lodf_max) lodf_max = fabs(lodf);
        }
    }
}

static double evaluate_qv_l_index(const PhRegistry *reg, const PhDcOpfResult *res,
                                  const PhPolicySpec *ps) {
    double max_stress = 0.0;
    for (int i = 0; i < PH_NUM_ECOSYSTEMS; ++i) {
        double ang = fabs(res->bus_angles_rad[i]);
        double inertia = (double)reg->ecosystems[i].freq_inertia_bps / 10000.0;
        double q_margin = inertia * 0.6 + 0.25 * ps->reserve_margin;
        double l_idx = ang / (q_margin > 0.15 ? q_margin : 0.15);
        if (l_idx > max_stress) max_stress = l_idx;
    }
    return ph_clamp_f64(1.0 - max_stress * 0.12, 0.72, 1.02);
}

void ph_dc_opf_solve(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int k, int p,
                     PhDcOpfResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhGridCapRegime *kr = &mt->caps[k];
    const PhPolicySpec *ps = &mt->policies[p];

    const int n = PH_NUM_ECOSYSTEMS;
    DcBranch branches[PH_NUM_ECOSYSTEMS * 2];
    int nb = 0;
    build_network_topology(reg, kr, dp, ps, branches, &nb);

    double *B = (double *)calloc((size_t)(n * n), sizeof(double));
    if (!B) return;
    assemble_b_matrix(n, nb, branches, B);

    double net_sum = 0.0;
    double inj_pu[PH_NUM_ECOSYSTEMS];
    for (int i = 0; i < n; ++i) {
        const PhEcoRule *er = &reg->ecosystems[i];
        double gen = (double)er->base_capacity_mw * er->supply_scale;
        if (er->category == ECO_CAT_VRE) {
            gen *= dp->vre_mult * (0.5 + (double)mr->vre_share_pct / 100.0);
        } else if (er->category == ECO_CAT_HYDRO_GEO) {
            gen *= dp->hydro_mult;
        }
        double load = (double)er->base_capacity_mw * er->demand_scale * dp->demand_mult *
                      (1.0 - 0.15 * ps->dr_peak_shave);
        out->bus_injections_mw[i] = gen - load;
        net_sum += out->bus_injections_mw[i];
    }
    out->bus_injections_mw[0] -= net_sum;
    for (int i = 0; i < n; ++i) inj_pu[i] = out->bus_injections_mw[i] / 100.0;

    int iters = solve_cg_btheta(n, B, inj_pu, out->bus_angles_rad);
    out->solver_iters = iters;
    out->converged = (iters < 120) ? 1 : 0;

    run_scopf_remedial_redispatch(n, nb, B, branches, inj_pu, out->bus_angles_rad, ps);

    double max_load = 0.0;
    double hvdc = 0.0;
    int most_loaded_br = 0;
    for (int b = 0; b < nb; ++b) {
        int u = branches[b].from_bus;
        int v = branches[b].to_bus;
        double flow = (out->bus_angles_rad[u] - out->bus_angles_rad[v]) / branches[b].x_pu * 100.0;
        if (ps->nodal_relief > 0.1 && fabs(flow) > branches[b].thermal_limit_mw * 0.85) {
            flow *= (1.0 - 0.22 * ps->nodal_relief);
        }
        branches[b].flow_mw = flow;
        branches[b].loading_pct = fabs(flow) / branches[b].thermal_limit_mw * 100.0;
        if (branches[b].loading_pct > 100.0) {
            branches[b].shadow_price = (branches[b].loading_pct - 100.0) * 1.45;
        }
        if (branches[b].loading_pct > max_load) {
            max_load = branches[b].loading_pct;
            most_loaded_br = b;
        }
        if (u == 31 || v == 31 || u == 15) hvdc += fabs(flow);
    }

    run_lodf_n1_matrix_screen(n, nb, B, branches);

    double ptdf_row[PH_NUM_ECOSYSTEMS];
    compute_ptdf_row(n, B, &branches[most_loaded_br], ptdf_row);
    double max_ptdf = 0.0;
    for (int i = 0; i < n; ++i) {
        if (fabs(ptdf_row[i]) > max_ptdf) max_ptdf = fabs(ptdf_row[i]);
    }

    out->max_line_loading_pct = ph_clamp_f64(max_load, 5.0, 220.0);
    out->n1_contingency_margin_pct = ph_clamp_f64(120.0 - out->max_line_loading_pct * 0.72 +
                                                  12.0 * ps->nodal_relief, 0.0, 100.0);
    out->ptdf_max_sensitivity = max_ptdf;
    out->hvdc_transfer_mw = hvdc;
    out->reactive_voltage_idx = evaluate_qv_l_index(reg, out, ps);

    free(B);
}

double ph_dc_opf_n1_screen(const PhRegistry *reg, const PhDcOpfResult *base, int outaged_eco) {
    int prev = (outaged_eco + PH_NUM_ECOSYSTEMS - 1) % PH_NUM_ECOSYSTEMS;
    int next = (outaged_eco + 1) % PH_NUM_ECOSYSTEMS;
    int chord = (outaged_eco + 11) % PH_NUM_ECOSYSTEMS;
    double angle_diff = fabs(base->bus_angles_rad[prev] - base->bus_angles_rad[next]);
    double chord_diff = fabs(base->bus_angles_rad[outaged_eco] - base->bus_angles_rad[chord]);
    double cap = (double)reg->ecosystems[outaged_eco].base_capacity_mw;
    double lodf_proxy = 0.52 * angle_diff + 0.31 * chord_diff;
    return ph_clamp_f64((lodf_proxy * 450.0 + cap * 0.02), 0.0, 250.0);
}
