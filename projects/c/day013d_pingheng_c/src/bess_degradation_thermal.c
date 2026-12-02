#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    double soc;
    double cell_temp_c;
    double soh_pct;
    double eq_full_cycles;
    double max_temp_c;
    double r_internal_mohm;
} BessPackState;

static void sim_bess_pack_steps(BessPackState *st, double vre_f, double var_f,
                                double demand_mult, double stor_boost, int is_heatwave,
                                int n_steps) {
    double t_amb = is_heatwave ? 38.0 : 24.0;
    for (int step = 0; step < n_steps; ++step) {
        double wave = sin((double)step / 24.0 * 6.283185307179586);
        double harmonic = 0.25 * cos((double)step / 8.0 * 6.283185307179586);
        double sig = wave + harmonic * var_f;
        double c_rate = ph_clamp_f64((0.25 + 0.55 * vre_f * var_f + 0.20 * stor_boost) * fabs(sig),
                                     0.04, 1.45);
        double prev_soc = st->soc;
        if (sig > 0.0) {
            st->soc = ph_clamp_f64(st->soc + c_rate * 0.25, 0.08, 0.94);
        } else {
            st->soc = ph_clamp_f64(st->soc - c_rate * 0.25 * demand_mult, 0.08, 0.94);
        }
        double d_soc = fabs(st->soc - prev_soc);
        st->eq_full_cycles += d_soc * 0.5;

        /* Internal resistance growth with SOH */
        double r_eff = st->r_internal_mohm * (1.0 + 0.015 * (100.0 - st->soh_pct));
        double i2r_heat = c_rate * c_rate * (r_eff * 2.4);
        double cooling = (0.35 + 0.08 * stor_boost) * (st->cell_temp_c - t_amb);
        st->cell_temp_c += (i2r_heat - cooling) * 0.25;
        if (st->cell_temp_c > st->max_temp_c) st->max_temp_c = st->cell_temp_c;

        /* Combined cycle + Arrhenius calendar aging */
        double temp_accel = exp(0.032 * (st->cell_temp_c - 25.0));
        double cal_loss = 0.00012 * temp_accel;
        double cyc_loss = d_soc * 0.0026 * temp_accel * (1.0 + 0.15 * c_rate);
        st->soh_pct -= (cal_loss + cyc_loss);
    }
}

static double eval_flywheel_kinetic_eff(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                        const PhPolicySpec *ps) {
    double fw_cap = (double)reg->ecosystems[23].base_capacity_mw * 36.0;
    double bearing_loss = 0.025 + 0.015 * dp->cyber_noise;
    double inv_loss = 0.045 - 0.010 * ps->storage_boost;
    double net = (1.0 - bearing_loss - inv_loss) * (fw_cap > 100.0 ? 1.0 : 0.98);
    return ph_clamp_f64(net * 100.0, 82.0, 96.0);
}

static double eval_caes_thermodynamic_bar(const PhRegistry *reg, const PhMixRegime *mr,
                                          const PhPolicySpec *ps) {
    double caes_cap = (double)reg->ecosystems[25].base_capacity_mw * 36.0;
    double vre_f = (double)mr->vre_share_pct / 100.0;
    double p_min = 42.0;
    double p_max = 78.0;
    double soc_f = ph_clamp_f64(0.35 + 0.45 * vre_f + 0.15 * ps->storage_boost, 0.10, 0.95);
    double p_bar = p_min + (p_max - p_min) * soc_f * (caes_cap > 100.0 ? 1.0 : 0.95);
    return ph_clamp_f64(p_bar, 35.0, 82.0);
}

void ph_bess_lifecycle_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p,
                            PhBessLifecycleResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhPolicySpec *ps = &mt->policies[p];

    BessPackState pack;
    pack.soc = 0.50;
    pack.cell_temp_c = (d == 3) ? 38.0 : 24.0;
    pack.soh_pct = 100.0;
    pack.eq_full_cycles = 0.0;
    pack.max_temp_c = pack.cell_temp_c;
    pack.r_internal_mohm = 1.95;

    double vre_f = (double)mr->vre_share_pct / 100.0;
    double var_f = (double)mr->variability_bps / 3500.0;
    sim_bess_pack_steps(&pack, vre_f, var_f, dp->demand_mult, ps->storage_boost, (d == 3), 360);

    out->bess_soh_pct = ph_clamp_f64(pack.soh_pct - pack.eq_full_cycles * 0.004, 75.0, 100.0);
    out->cycle_degrad_bps = (100.0 - out->bess_soh_pct) * 100.0;
    out->thermal_margin_c = 60.0 - pack.max_temp_c;
    out->flywheel_eff_pct = eval_flywheel_kinetic_eff(reg, dp, ps);
    out->caes_pressure_bar = eval_caes_thermodynamic_bar(reg, mr, ps);
}
