#include "ecosystems.h"

static double clamp01(double v) {
    if (v < 0.0) return 0.0;
    if (v > 1.0) return 1.0;
    return v;
}

EcosystemMetricResult compute_ecosystem_metrics(
    int eco_id,
    int64_t flow_in,
    int64_t reused,
    int64_t recovered,
    int64_t rejected,
    int64_t lost,
    int64_t stored,
    double avg_noise_ppm,
    double cap_util,
    double cross_eco_share
) {
    const EcosystemConfig *eco = &ECOSYSTEMS[eco_id];
    int64_t useful = reused + recovered;
    double denom = flow_in > 0 ? (double)flow_in : 1.0;
    double rec_ratio = (double)useful / denom;
    double reuse_share = useful > 0 ? (double)reused / (double)useful : 0.0;
    double rej_rate = (double)rejected / denom;
    double loss_rate = (double)lost / denom;
    double noise_norm = avg_noise_ppm / (double)(eco->base_reject_thresh_ppm > 0 ? eco->base_reject_thresh_ppm : 1);

    double primary = rec_ratio;
    double secondary = rej_rate;

    switch (eco_id) {
        case 0: /* GridDispatch */
            primary = clamp01(rec_ratio * (0.94 + 0.06 * cross_eco_share));
            secondary = clamp01(1.0 - 0.22 * noise_norm - 0.10 * loss_rate) * 1000.0;
            break;
        case 1: /* PortBerth */
            primary = clamp01(rec_ratio * (1.0 - 0.12 * rej_rate));
            secondary = 1.0 + 6.5 * rej_rate + 2.0 * loss_rate;
            break;
        case 2: /* RailCorridor */
            primary = clamp01(0.96 - 0.16 * noise_norm - 0.09 * rej_rate);
            secondary = rej_rate + 0.5 * loss_rate;
            break;
        case 3: /* WaterBasin */
            primary = clamp01((reused + 0.92 * recovered) / denom);
            secondary = clamp01(1.0 - rec_ratio);
            break;
        case 4: /* UrbanTransit */
            primary = clamp01(reuse_share * rec_ratio + 0.35 * rec_ratio);
            secondary = clamp01(rej_rate + 0.18 * (1.0 - cap_util));
            break;
        case 5: /* ColdFreight */
            primary = clamp01(rec_ratio * (0.91 - 0.11 * noise_norm));
            secondary = clamp01(rej_rate + 0.4 * loss_rate);
            break;
        case 6: /* HospitalSurge */
            primary = clamp01(rec_ratio * (0.89 + 0.11 * cap_util));
            secondary = clamp01(cap_util * (1.0 - 0.15 * rej_rate));
            break;
        case 7: /* TelecomBackbone */
            primary = clamp01(0.98 - 0.14 * noise_norm - 0.06 * rej_rate);
            secondary = (rej_rate * 100.0) + (loss_rate * 40.0);
            break;
        case 8: /* AgriCoop */
            primary = rec_ratio;
            secondary = clamp01(loss_rate + 0.25 * noise_norm);
            break;
        case 9: /* FactoryShift */
            primary = clamp01(reuse_share * 0.6 + rec_ratio * 0.4);
            secondary = clamp01(1.0 - rec_ratio);
            break;
        case 10: /* AviationGate */
            primary = clamp01(rec_ratio * (0.93 - 0.08 * loss_rate));
            secondary = 2.0 + 12.0 * rej_rate;
            break;
        case 11: /* FireRescue */
            primary = clamp01(0.95 - 0.15 * rej_rate + 0.05 * cross_eco_share);
            secondary = 1.5 + 8.0 * rej_rate;
            break;
        case 12: /* FinClearing */
            primary = clamp01((reused + 0.95 * recovered) / denom);
            secondary = clamp01(rej_rate * 0.8 + noise_norm * 0.12);
            break;
        case 13: /* MunicipalWaste */
            primary = clamp01(rec_ratio * (0.88 + 0.12 * (1.0 - rej_rate)));
            secondary = clamp01(rej_rate + (double)stored / denom);
            break;
        case 14: /* CampusMicrogrid */
            primary = clamp01(reuse_share * rec_ratio * 1.15);
            secondary = clamp01(loss_rate + (double)stored / denom);
            break;
        case 15: /* DistrictHeating */
            primary = clamp01(rec_ratio * (0.90 + 0.10 * cap_util));
            secondary = clamp01(0.12 * noise_norm + loss_rate);
            break;
        case 16: /* CloudCompute */
            primary = clamp01(0.97 - 0.13 * noise_norm - 0.07 * loss_rate);
            secondary = (rej_rate * 50.0) + (noise_norm * 10.0);
            break;
        case 17: /* DisasterLogistics */
            primary = clamp01(rec_ratio * (0.85 + 0.15 * cross_eco_share));
            secondary = clamp01(rej_rate + 0.3 * (double)stored / denom);
            break;
        case 18: /* ConstructionSite */
            primary = clamp01((double)reused / denom + 0.5 * ((double)recovered / denom));
            secondary = clamp01(1.0 - rec_ratio);
            break;
        default: /* 19: FestivalCrowd */
            primary = clamp01(rec_ratio * (0.92 + 0.08 * (1.0 - rej_rate)));
            secondary = clamp01(rej_rate + 0.2 * noise_norm);
            break;
    }

    double impact = ((double)useful / 1000.0) * eco->base_impact_per_k +
                    ((double)rejected / 1000.0) * (eco->uncoord_impact_per_k * 0.65);

    EcosystemMetricResult r;
    r.eco_id = eco_id;
    r.code = eco->code;
    r.name = eco->name;
    r.primary_metric_name = eco->primary_metric;
    r.primary_metric_val = primary;
    r.secondary_metric_name = eco->secondary_metric;
    r.secondary_metric_val = secondary;
    r.flow_in = flow_in;
    r.aligned_reused = reused;
    r.recovered = recovered;
    r.rejected = rejected;
    r.rule_lost = lost;
    r.stored = stored;
    r.align_ratio = rec_ratio;
    r.cap_util = cap_util;
    r.synth_impact = impact;
    r.benchmark_delta = rec_ratio - eco->benchmark_align_target;
    return r;
}

void run_ecosystem_control_benchmarks(EcosystemMetricResult out[NUM_ECOSYSTEMS]) {
    for (int e = 0; e < NUM_ECOSYSTEMS; e++) {
        const EcosystemConfig *eco = &ECOSYSTEMS[e];
        int32_t noise = (int32_t)(eco->base_reject_thresh_ppm * 0.40);
        int32_t da = 3000 + (e % 5) * 600;
        FlowLedger l = evaluate_flow_lot(100000, noise, eco->base_reject_thresh_ppm,
                                         eco->base_yield_bp, eco->base_degrade_bp, 120000, da);
        double cu = (double)(l.aligned_reused + l.recovered) / 120000.0;
        if (cu > 1.0) cu = 1.0;
        out[e] = compute_ecosystem_metrics(e, l.flow_in, l.aligned_reused, l.recovered,
                                           l.rejected, l.rule_lost, l.stored,
                                           (double)noise, cu, 0.25 + (e % 4) * 0.05);
    }
}

int verify_60_ecosystem_fixtures(void) {
    for (int e = 0; e < NUM_ECOSYSTEMS; e++) {
        const EcosystemConfig *eco = &ECOSYSTEMS[e];
        int32_t da = 3000 + (e % 5) * 500;
        /* Regime 1: clean, plenty cap */
        FlowLedger l1 = evaluate_flow_lot(20000, 0, eco->base_reject_thresh_ppm, eco->base_yield_bp, eco->base_degrade_bp, 30000, da);
        if (!flow_ledger_is_balanced(&l1) || (l1.aligned_reused + l1.recovered) <= 0 || l1.stored != 0) return 0;
        /* Regime 2: tight cap => stored == 8000 */
        FlowLedger l2 = evaluate_flow_lot(20000, eco->base_reject_thresh_ppm / 4, eco->base_reject_thresh_ppm, eco->base_yield_bp, eco->base_degrade_bp, 12000, da);
        if (!flow_ledger_is_balanced(&l2) || l2.stored != 8000) return 0;
        /* Regime 3: over noise => rejected == 20000 */
        FlowLedger l3 = evaluate_flow_lot(20000, eco->base_reject_thresh_ppm + 300, eco->base_reject_thresh_ppm, eco->base_yield_bp, eco->base_degrade_bp, 30000, da);
        if (!flow_ledger_is_balanced(&l3) || l3.rejected != 20000) return 0;
    }
    return 1;
}
