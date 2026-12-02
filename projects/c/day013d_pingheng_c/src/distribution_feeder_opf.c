#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    double r_pu;
    double x_pu;
    double pv_kw;
    double load_kw;
    double v_pu;
    double q_volt_var;
} FeederNode;

static void init_radial_feeder(const PhRegistry *reg, const PhMixRegime *mr,
                               const PhGridCapRegime *kr, FeederNode nodes[36]) {
    double vre_f = (double)mr->vre_share_pct / 100.0;
    for (int i = 0; i < PH_ENTITIES_PER_ECO; ++i) {
        const PhEntity *ent = &reg->entities[30 * PH_ENTITIES_PER_ECO + i];
        nodes[i].r_pu = 0.0020 / kr->cap_mult;
        nodes[i].x_pu = 0.0032 / kr->cap_mult;
        nodes[i].pv_kw = (double)ent->capacity_mw * (0.35 + 0.85 * vre_f);
        nodes[i].load_kw = (double)ent->capacity_mw * ((double)ent->demand_bias_bps / 512.0) * 0.45;
        nodes[i].v_pu = 1.0;
        nodes[i].q_volt_var = 0.0;
    }
}

static double sweep_volt_var_hosting(FeederNode nodes[36], double pv_scale) {
    double v_sq = 1.0;
    double max_v = 1.0;
    double min_v = 1.0;
    for (int i = 0; i < PH_ENTITIES_PER_ECO; ++i) {
        double p_net = (nodes[i].load_kw - nodes[i].pv_kw * pv_scale) / 5000.0;
        double q_vv = 0.0;
        if (v_sq > 1.04) q_vv = (v_sq - 1.04) * 0.35;
        double q_net = p_net * 0.25 + q_vv;
        v_sq -= 2.0 * (nodes[i].r_pu * p_net + nodes[i].x_pu * q_net);
        double v = sqrt(v_sq > 0.75 ? v_sq : 0.75);
        nodes[i].v_pu = v;
        nodes[i].q_volt_var = q_vv;
        if (v > max_v) max_v = v;
        if (v < min_v) min_v = v;
    }
    (void)min_v;
    return max_v;
}

double ph_dist_feeder_hosting_cap(const PhRegistry *reg, const PhModelTables *mt, int m, int k) {
    const PhMixRegime *mr = &mt->mixes[m];
    const PhGridCapRegime *kr = &mt->caps[k];

    FeederNode nodes[PH_ENTITIES_PER_ECO];
    init_radial_feeder(reg, mr, kr, nodes);

    double best_scale = 0.20;
    for (int s = 1; s <= 20; ++s) {
        double sc = 0.15 * (double)s;
        double vmax = sweep_volt_var_hosting(nodes, sc);
        if (vmax <= 1.055) {
            best_scale = sc;
        } else {
            break;
        }
    }
    return ph_clamp_f64(best_scale * 100.0, 15.0, 220.0);
}
