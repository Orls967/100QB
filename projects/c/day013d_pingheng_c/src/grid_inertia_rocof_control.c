#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    double t_sec;
    double freq_hz;
    double rocof_hz_s;
    double ffr_mw;
    double sync_mw;
    double ufls_mw;
} RocofStep;

typedef struct {
    int relay_id;
    double freq_thresh_hz;
    double rocof_thresh_hz_s;
    double shed_mw;
    int armed;
    int tripped;
} RocofRelay;

static void init_rocof_relays(RocofRelay relays[4], double base_mw) {
    const double f_thr[4] = {49.4, 49.1, 48.8, 48.5};
    const double r_thr[4] = {1.2, 1.0, 0.8, 0.6};
    const double s_frac[4] = {0.03, 0.04, 0.05, 0.06};
    for (int i = 0; i < 4; ++i) {
        relays[i].relay_id = i;
        relays[i].freq_thresh_hz = f_thr[i];
        relays[i].rocof_thresh_hz_s = r_thr[i];
        relays[i].shed_mw = base_mw * s_frac[i];
        relays[i].armed = 1;
        relays[i].tripped = 0;
    }
}

static double integrate_rocof_response(double h_sys, double base_mw, double step_mw,
                                       double ffr_cap, double sync_cap, double dt) {
    double df = 0.0;
    double ffr = 0.0;
    double sync = 0.0;
    double ufls = 0.0;
    double max_rocof = 0.0;
    double nadir = 50.0;

    RocofRelay relays[4];
    init_rocof_relays(relays, base_mw);

    for (int k = 0; k < 400; ++k) {
        double t = (double)k * dt;
        double ffr_target = (df < -0.02) ? ph_clamp_f64(-df * 6.0 * ffr_cap, 0.0, ffr_cap) : 0.0;
        double sync_target = (t > 0.4) ? ph_clamp_f64(-df * 3.5 * sync_cap, 0.0, sync_cap) : 0.0;
        ffr += (ffr_target - ffr) * (dt / 0.15);
        sync += (sync_target - sync) * (dt / 1.20);

        double p_net = ffr + sync + ufls - step_mw - 200.0 * df;
        double rocof = (p_net / base_mw) * (50.0 / (2.0 * h_sys));
        if (fabs(rocof) > max_rocof) max_rocof = fabs(rocof);

        double freq_cur = 50.0 + df;
        for (int r = 0; r < 4; ++r) {
            if (relays[r].armed && !relays[r].tripped &&
                (freq_cur <= relays[r].freq_thresh_hz || fabs(rocof) >= relays[r].rocof_thresh_hz_s)) {
                relays[r].tripped = 1;
                ufls += relays[r].shed_mw;
            }
        }

        df += rocof * dt;
        if (50.0 + df < nadir) nadir = 50.0 + df;
    }
    return nadir - max_rocof * 0.15;
}

static double eval_coi_inertia_and_ffr(const PhRegistry *reg, const PhMixRegime *mr,
                                       const PhPolicySpec *ps, double *out_ffr,
                                       double *out_sync) {
    double vre_f = (double)mr->vre_share_pct / 100.0;
    double h_sys = 5.2 * (1.0 - 0.50 * vre_f) + 1.6 * ps->storage_boost + 1.1 * ps->reserve_margin;
    if (h_sys < 1.4) h_sys = 1.4;

    *out_ffr = (double)(reg->ecosystems[20].base_capacity_mw +
                        reg->ecosystems[23].base_capacity_mw) * 4.5 * (1.0 + 0.4 * ps->storage_boost);
    *out_sync = (double)(reg->ecosystems[5].base_capacity_mw +
                         reg->ecosystems[1].base_capacity_mw) * 4.0;
    return h_sys;
}

double ph_grid_inertia_rocof_control(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p) {
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhPolicySpec *ps = &mt->policies[p];

    double ffr_cap = 0.0, sync_cap = 0.0;
    double h_sys = eval_coi_inertia_and_ffr(reg, mr, ps, &ffr_cap, &sync_cap);
    double step_mw = 950.0 * dp->outage_mult;
    return integrate_rocof_response(h_sys, 26000.0, step_mw, ffr_cap, sync_cap, 0.025);
}
