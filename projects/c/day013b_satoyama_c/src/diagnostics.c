#include "diagnostics.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

SyDiagnosticsSummary sy_compute_diagnostics(const SyDeepAnalytics *deep) {
    SyDiagnosticsSummary d;
    memset(&d, 0, sizeof(d));
    d.min_policy_resilience = 1e300;
    d.max_policy_resilience = -1e300;

    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        double r = deep->policies[p].mean_resilience;
        if (r > d.max_policy_resilience) d.max_policy_resilience = r;
        if (r < d.min_policy_resilience) d.min_policy_resilience = r;
    }

    double q_min = 1e300, q_max = -1e300;
    for (uint32_t q = 0; q < SY_NUM_QUALITIES; ++q) {
        double r = deep->qualities[q].mean_resilience;
        if (r < q_min) q_min = r;
        if (r > q_max) q_max = r;
    }
    d.quality_spread = (q_max >= q_min) ? (q_max - q_min) : 0.0;

    double dis_min = 1e300, dis_max = -1e300;
    for (uint32_t k = 0; k < SY_NUM_DISRUPTIONS; ++k) {
        double r = deep->disruptions[k].mean_resilience;
        if (r < dis_min) dis_min = r;
        if (r > dis_max) dis_max = r;
    }
    d.disruption_spread = (dis_max >= dis_min) ? (dis_max - dis_min) : 0.0;

    d.all_ok = isfinite(d.quality_spread) && isfinite(d.disruption_spread) &&
               (d.max_policy_resilience > d.min_policy_resilience);
    return d;
}

bool sy_check_role_action_coverage(const SyRegistry *reg, uint32_t *action_counts_out) {
    uint32_t counts[7] = {0};
    for (uint32_t r = 0; r < SY_NUM_ROLES; ++r) {
        uint32_t m = reg->roles[r].action_mask;
        for (uint32_t bit = 0; bit < 7U; ++bit) {
            if ((m & (1U << bit)) != 0U) counts[bit]++;
        }
    }
    if (action_counts_out) {
        for (uint32_t bit = 0; bit < 7U; ++bit) action_counts_out[bit] = counts[bit];
    }
    for (uint32_t bit = 0; bit < 7U; ++bit) {
        if (counts[bit] == 0U) return false;
    }
    return true;
}

bool sy_check_policy_dominance_sanity(const SyDeepAnalytics *deep) {
    double ctrl_res = deep->policies[0].mean_resilience;
    double bal_res = deep->policies[8].mean_resilience;
    if (!isfinite(ctrl_res) || !isfinite(bal_res)) return false;
    return (bal_res > ctrl_res);
}

bool sy_check_crn_invariants(const SyCrnSummary *crn) {
    if (crn->n_sentinels == 0U) return false;
    for (uint32_t p = 0; p < SY_NUM_POLICIES; ++p) {
        if (!isfinite(crn->policies[p].mean_resilience) ||
            !isfinite(crn->policies[p].ci95) ||
            !isfinite(crn->policies[p].t_stat) ||
            !isfinite(crn->policies[p].mean_overcrowd)) {
            return false;
        }
    }
    return isfinite(crn->seasonal_t_stat) && isfinite(crn->cross_t_stat);
}

bool sy_check_factor_sweep_totals(const SyDeepAnalytics *deep, uint32_t n_rows) {
    uint32_t s_dis = 0, s_qual = 0, s_prc = 0, s_cap = 0, s_con = 0, s_pol = 0;
    for (uint32_t i = 0; i < SY_NUM_DISRUPTIONS; ++i) s_dis += deep->disruptions[i].count;
    for (uint32_t i = 0; i < SY_NUM_QUALITIES; ++i) s_qual += deep->qualities[i].count;
    for (uint32_t i = 0; i < SY_NUM_PRICES; ++i) s_prc += deep->prices[i].count;
    for (uint32_t i = 0; i < SY_NUM_CAPACITIES; ++i) s_cap += deep->capacities[i].count;
    for (uint32_t i = 0; i < SY_NUM_CONTRACTS; ++i) s_con += deep->contracts[i].count;
    for (uint32_t i = 0; i < SY_NUM_POLICIES; ++i) s_pol += deep->policies[i].count;
    return (s_dis == n_rows && s_qual == n_rows && s_prc == n_rows &&
            s_cap == n_rows && s_con == n_rows && s_pol == n_rows);
}

bool sy_check_ledger_conservation_totals(const SyScenarioRow *rows, uint32_t n_rows) {
    int64_t sum_off = 0, sum_out = 0;
    for (uint32_t i = 0; i < n_rows; ++i) {
        const SyScenarioRow *r = &rows[i];
        int64_t out_i = r->quota_served + r->quota_diverted +
                        r->quota_rejected + r->quota_noshow + r->quota_waitlisted;
        if (r->quota_offered != out_i) return false;
        sum_off += r->quota_offered;
        sum_out += out_i;
    }
    return (n_rows > 0U && sum_off > 0 && sum_off == sum_out);
}

bool sy_write_extended_audits_summary(const char *out_dir,
                                      const SyHubNetworkReport *hub,
                                      const SySeasonalityReport *seas,
                                      const SyEcoCapacityReport *ecap,
                                      const SyPolicyMatrix *pm,
                                      const SySafetyAuditReport *saf,
                                      const SyCommunityEquityReport *com,
                                      const SyParetoReport *par,
                                      const SyDiversionGraphReport *divg,
                                      const SyExperienceReport *exp,
                                      const SyQuotaForecastReport *qf,
                                      const SyCrossValidationReport *cv,
                                      const SyPermitClearingReport *pc,
                                      const SySanitationWasteReport *sw,
                                      const SyHeritageBufferReport *hb) {
    char path[512];
    snprintf(path, sizeof(path), "%s/audits_extended.json", out_dir);
    /* Only write inside stages/ or append to audits? Keep tracked files <= 150 by writing to stages/ */
    snprintf(path, sizeof(path), "%s/stages/extended_audits.json", out_dir);
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;

    fprintf(fp, "{\n");
    fprintf(fp, "  \"hub_network\": {\"throughput\": %.6f, \"med_san_load\": %.6f, \"nature_share\": %.6f, \"culture_share\": %.6f, \"saturated\": %u},\n",
            hub->total_hub_throughput, hub->med_sanitation_load,
            hub->nature_feeder_share, hub->culture_feeder_share,
            (unsigned)hub->saturated_hub_count);
    fprintf(fp, "  \"seasonality\": {\"strong_p2m\": %.4f, \"mod_p2m\": %.4f, \"steady_p2m\": %.4f, \"offseason_gain\": %.2f},\n",
            seas->strong_peak_to_mean, seas->moderate_peak_to_mean,
            seas->steady_peak_to_mean, seas->offseason_smoothing_gain);
    fprintf(fp, "  \"eco_capacity\": {\"mean_recovery\": %.6f, \"mean_conflict_headroom\": %.6f, \"fragile_alerts\": %u, \"bench_pass\": %u},\n",
            ecap->mean_recovery_margin, ecap->mean_conflict_headroom,
            (unsigned)ecap->fragile_alert_count, (unsigned)ecap->benchmark_pass_count);
    fprintf(fp, "  \"policy_matrix\": {\"price_slope\": %.6f, \"capacity_slope\": %.6f},\n",
            pm->price_elasticity_slope, pm->capacity_elasticity_slope);
    fprintf(fp, "  \"safety_audit\": {\"mean_compliance\": %.6f, \"med_cap\": %.6f, \"san_cap\": %.6f, \"alerts\": %u},\n",
            saf->mean_risk_compliance, saf->med_capacity_ratio,
            saf->san_capacity_ratio, (unsigned)saf->alert_count);
    fprintf(fp, "  \"community_equity\": {\"mean_consent\": %.6f, \"homestay_hotel_ratio\": %.6f, \"cultural_balance\": %.6f},\n",
            com->mean_consent_idx, com->homestay_to_hotel_ratio, com->cultural_load_balance);
    fprintf(fp, "  \"pareto_3d\": {\"count\": %u, \"minimax_policy\": %u},\n",
            (unsigned)par->pareto_3d_count, (unsigned)par->minimax_regret_policy);
    fprintf(fp, "  \"diversion_graph\": {\"div_eff\": %.6f, \"waitlist_overflow\": %.6f, \"top_sink\": %u, \"top_src\": %u},\n",
            divg->total_diversion_eff, divg->waitlist_overflow_ratio,
            (unsigned)divg->top_sink_eco, (unsigned)divg->top_source_eco);
    fprintf(fp, "  \"experience_index\": {\"mean_exp\": %.6f, \"exp_gini\": %.6f},\n",
            exp->mean_exp_quality, exp->exp_gini);
    fprintf(fp, "  \"quota_forecast\": {\"mean_clearance\": %.6f, \"mean_sat_risk\": %.6f, \"high_risk\": %u},\n",
            qf->mean_clearance_rate, qf->mean_saturation_risk, (unsigned)qf->high_risk_count);
    fprintf(fp, "  \"cross_validation\": {\"overall_res\": %.6f, \"max_pol_lev\": %.6f, \"max_dis_lev\": %.6f},\n",
            cv->overall_mean_resilience, cv->max_policy_leverage, cv->max_disruption_leverage);
    fprintf(fp, "  \"permit_clearing\": {\"basin_auth_ph\": %lld, \"mean_strict_bp\": %.2f},\n",
            (long long)pc->basin_total_auth_ph, pc->mean_strictness_bp);
    fprintf(fp, "  \"sanitation_waste\": {\"total_waste_ph\": %.2f, \"mean_san_cov\": %.6f, \"mean_med_buf\": %.6f},\n",
            sw->total_waste_load_ph, sw->mean_sanitation_coverage, sw->mean_medical_buffer);
    fprintf(fp, "  \"heritage_buffers\": {\"mean_reverence\": %.6f, \"mean_queue_absorb\": %.6f, \"strained\": %u}\n",
            hb->mean_reverence_score, hb->mean_queue_absorb, (unsigned)hb->strained_count);
    fprintf(fp, "}\n");
    fclose(fp);
    return true;
}

bool sy_verify_all_extended_reports(const SyHubNetworkReport *hub,
                                    const SySeasonalityReport *seas,
                                    const SyEcoCapacityReport *ecap,
                                    const SyPolicyMatrix *pm,
                                    const SySafetyAuditReport *saf,
                                    const SyCommunityEquityReport *com,
                                    const SyParetoReport *par,
                                    const SyDiversionGraphReport *divg,
                                    const SyExperienceReport *exp,
                                    const SyQuotaForecastReport *qf,
                                    const SyCrossValidationReport *cv,
                                    const SyPermitClearingReport *pc,
                                    const SySanitationWasteReport *sw,
                                    const SyHeritageBufferReport *hb,
                                    uint32_t n_rows) {
    return sy_verify_hub_network_invariants(hub) &&
           sy_verify_seasonality_invariants(seas) &&
           sy_verify_eco_capacity_invariants(ecap) &&
           sy_verify_policy_matrix_invariants(pm, n_rows) &&
           sy_verify_safety_audit_invariants(saf) &&
           sy_verify_community_equity_invariants(com) &&
           sy_verify_pareto_report_invariants(par) &&
           sy_verify_diversion_graph_invariants(divg) &&
           sy_verify_experience_report_invariants(exp) &&
           sy_verify_quota_forecast_invariants(qf) &&
           sy_verify_cross_validation_invariants(cv) &&
           sy_verify_permit_clearing_invariants(pc) &&
           sy_verify_sanitation_waste_invariants(sw) &&
           sy_verify_heritage_buffer_invariants(hb);
}
