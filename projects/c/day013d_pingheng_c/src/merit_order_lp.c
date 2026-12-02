#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int eco_id;
    double cap_mw;
    double mc_usd;
    double em_tco2_mwh;
    double dispatch_mw;
} LpGenBlock;

static void build_lp_gen_blocks(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                const PhMixRegime *mr, const PhFuelRegime *fr,
                                const PhPolicySpec *ps, LpGenBlock blocks[PH_NUM_ECOSYSTEMS],
                                int *out_nb) {
    int nb = 0;
    double fuel_f = ((double)fr->fuel_cost_bps / 4200.0) * dp->fuel_mult;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        if (er->profile_type == PROFILE_MARKET_OP || er->profile_type == PROFILE_FLEX_LOAD) continue;
        LpGenBlock *b = &blocks[nb++];
        b->eco_id = e;
        b->cap_mw = (double)er->base_capacity_mw * er->supply_scale;
        if (er->category == ECO_CAT_VRE) b->cap_mw *= dp->vre_mult;
        if (er->category == ECO_CAT_HYDRO_GEO) b->cap_mw *= dp->hydro_mult;
        b->mc_usd = (double)er->base_unit_cost / 100.0;
        if (er->category == ECO_CAT_THERMAL) b->mc_usd *= fuel_f;
        b->em_tco2_mwh = (double)er->emission_gco2_kwh / 1000.0;
        b->dispatch_mw = 0.0;
    }
    (void)mr;
    (void)ps;
    *out_nb = nb;
}

static void solve_dual_lambda_lp(LpGenBlock blocks[PH_NUM_ECOSYSTEMS], int nb,
                                 double demand_mw, double em_cap_tco2,
                                 double *out_lambda, double *out_mu_em) {
    double lambda = 45.0;
    double mu_em = 0.0;

    for (int it = 0; it < 40; ++it) {
        double tot_gen = 0.0;
        double tot_em = 0.0;
        for (int i = 0; i < nb; ++i) {
            double eff_mc = blocks[i].mc_usd + mu_em * blocks[i].em_tco2_mwh;
            if (lambda >= eff_mc) {
                double frac = ph_clamp_f64((lambda - eff_mc) / 12.0 + 0.5, 0.0, 1.0);
                blocks[i].dispatch_mw = blocks[i].cap_mw * frac;
            } else {
                blocks[i].dispatch_mw = 0.0;
            }
            tot_gen += blocks[i].dispatch_mw;
            tot_em += blocks[i].dispatch_mw * blocks[i].em_tco2_mwh;
        }
        double d_bal = demand_mw - tot_gen;
        double d_em = tot_em - em_cap_tco2;
        lambda = ph_clamp_f64(lambda + 0.004 * d_bal, 5.0, 350.0);
        mu_em = ph_clamp_f64(mu_em + 0.008 * d_em, 0.0, 180.0);
        if (fabs(d_bal) < 25.0 && d_em <= 10.0) break;
    }
    *out_lambda = lambda;
    *out_mu_em = mu_em;
}

void ph_merit_order_lp_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int f, int p,
                            PhMeritLpResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhFuelRegime *fr = &mt->fuels[f];
    const PhPolicySpec *ps = &mt->policies[p];

    LpGenBlock blocks[PH_NUM_ECOSYSTEMS];
    int nb = 0;
    build_lp_gen_blocks(reg, dp, mr, fr, ps, blocks, &nb);

    double dem_mw = 12500.0 * dp->demand_mult * (1.0 - 0.14 * ps->dr_peak_shave);
    double em_cap = dem_mw * ((double)mr->emission_cap_gco2 / 1000.0) * (1.0 - 0.25 * ps->emission_enforce);
    double lambda = 0.0, mu_em = 0.0;
    solve_dual_lambda_lp(blocks, nb, dem_mw, em_cap, &lambda, &mu_em);

    double tot_cost = 0.0;
    int bind = 0;
    for (int i = 0; i < nb; ++i) {
        tot_cost += blocks[i].dispatch_mw * blocks[i].mc_usd;
        if (blocks[i].dispatch_mw >= blocks[i].cap_mw * 0.98) bind++;
    }

    out->lp_total_cost_musd = tot_cost * 24.0 / 1e6;
    out->shadow_emission_usd_t = mu_em;
    out->marginal_unit_cost = lambda;
    out->binding_corridors = bind;
}
