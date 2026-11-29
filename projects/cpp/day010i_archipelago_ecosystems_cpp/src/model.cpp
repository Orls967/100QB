#include "model.hpp"

namespace nawasagara {

bool allowed_interaction(int src_role, int dst_role) {
    if (src_role < 0 || src_role >= N_ROLES || dst_role < 0 || dst_role >= N_ROLES) return false;
    return (roles()[static_cast<size_t>(src_role)].interact_mask & static_cast<uint16_t>(1U << dst_role)) != 0;
}

SimResult run_ecosystem_sim(const SimParams& p) {
    const auto& ecos = ecosystems();
    const auto& rls = roles();
    const auto& ents = entities();
    const auto& dist = disturbances()[static_cast<size_t>(p.dist_idx)];
    const auto& env = env_regimes()[static_cast<size_t>(p.env_idx)];
    const auto& strat = strategies()[static_cast<size_t>(p.strat_idx)];
    const auto& conn = connectivities()[static_cast<size_t>(p.conn_idx)];
    const auto& harv = harvests()[static_cast<size_t>(p.harv_idx)];
    const auto& init_r = init_regimes()[static_cast<size_t>(p.init_idx)];

    std::array<int64_t, N_ENTITIES> bio{};
    std::array<int, N_ENTITIES> cur_eco{};
    std::array<int64_t, N_ECOS> nutr{};
    std::array<int64_t, N_ECOS> det{};
    std::array<int64_t, N_ROLES> role_contrib{};

    int64_t total_init_mass = 0;
    for (int e = 0; e < N_ECOS; ++e) {
        nutr[static_cast<size_t>(e)] = fp_mul(ecos[static_cast<size_t>(e)].init_nutrient_fp, env.nutrient_mul);
        det[static_cast<size_t>(e)] = ecos[static_cast<size_t>(e)].init_detritus_fp;
        total_init_mass += nutr[static_cast<size_t>(e)] + det[static_cast<size_t>(e)];
    }

    for (int id = 0; id < N_ENTITIES; ++id) {
        const auto& ent = ents[static_cast<size_t>(id)];
        cur_eco[static_cast<size_t>(id)] = ent.home_eco;
        int r = ent.role_id;
        int64_t mul = init_r.cons_mul;
        if (r == ROLE_PRODUCER || r == ROLE_HABITAT_BUILDER) {
            mul = init_r.prod_mul;
        } else if (r == ROLE_MESOPREDATOR || r == ROLE_PREDATOR || r == ROLE_APEX_PREDATOR) {
            mul = init_r.pred_mul;
        }
        int64_t b = fp_mul(ent.init_biomass_fp, mul);
        if (b < 1000) b = 1000;
        bio[static_cast<size_t>(id)] = b;
        total_init_mass += b;
    }

    std::unique_ptr<Trace10i> trace;
    if (p.record_trace) {
        trace = std::make_unique<Trace10i>();
        trace->total_bio_fp.reserve(N_STEPS);
        for (int e = 0; e < N_ECOS; ++e) {
            trace->eco_biomass_fp[static_cast<size_t>(e)].reserve(N_STEPS);
            trace->eco_nutrient_fp[static_cast<size_t>(e)].reserve(N_STEPS);
            trace->eco_detritus_fp[static_cast<size_t>(e)].reserve(N_STEPS);
        }
    }

    int64_t total_inflow = 0, total_outflow = 0, total_harvested = 0;
    std::array<int64_t, N_ECOS> eco_min_bio{};
    std::array<int64_t, N_ECOS> eco_pre_dist_bio{};
    std::array<int64_t, N_ECOS> eco_recov_step{};
    std::array<bool, N_ECOS> eco_recovered{};
    std::array<int64_t, N_ECOS> eco_bio_sum{};
    std::array<int64_t, N_ECOS> eco_grazing_flux{};
    std::array<int64_t, N_ECOS> eco_prod_bio_sum{};
    std::array<int64_t, N_ECOS> eco_hab_bio_end{};
    std::array<int64_t, N_ECOS> eco_recruit_flux{};

    for (int e = 0; e < N_ECOS; ++e) {
        eco_min_bio[static_cast<size_t>(e)] = (1LL << 60);
        eco_recov_step[static_cast<size_t>(e)] = static_cast<int64_t>(N_STEPS);
    }

    int mig_period = conn.mig_rate_fp > 0 ? 1 : 0;
    int64_t eff_mig_rate = fp_mul(conn.mig_rate_fp, FP_SCALE + strat.corridor_boost_fp);

    for (int step = 0; step < N_STEPS; ++step) {
        std::array<int64_t, N_ECOS> eco_bio{};
        std::array<std::array<int64_t, N_ROLES>, N_ECOS> eco_role_bio{};
        std::array<std::array<int, N_ENTITIES>, N_ECOS> eco_ids{};
        std::array<int, N_ECOS> eco_cnt{};
        for (int id = 0; id < N_ENTITIES; ++id) {
            int e = cur_eco[static_cast<size_t>(id)];
            int r = ents[static_cast<size_t>(id)].role_id;
            eco_bio[static_cast<size_t>(e)] += bio[static_cast<size_t>(id)];
            eco_role_bio[static_cast<size_t>(e)][static_cast<size_t>(r)] += bio[static_cast<size_t>(id)];
            eco_ids[static_cast<size_t>(e)][static_cast<size_t>(eco_cnt[static_cast<size_t>(e)]++)] = id;
        }
        if (step == dist.start_step - 1 || (dist.duration == 0 && step == 20)) {
            for (int e = 0; e < N_ECOS; ++e) eco_pre_dist_bio[static_cast<size_t>(e)] = eco_bio[static_cast<size_t>(e)];
        }

        // 1. Nutrient inflow and outflow
        for (int e = 0; e < N_ECOS; ++e) {
            size_t ue = static_cast<size_t>(e);
            int64_t inflow = fp_mul(fp_mul(ecos[ue].inflow_rate_fp, env.nutrient_mul), p.inflow_mult_fp);
            if (inflow > 0) {
                nutr[ue] += inflow;
                total_inflow += inflow;
            }
            int64_t outflow = fp_mul(nutr[ue], ecos[ue].outflow_rate_fp);
            if (outflow > nutr[ue]) outflow = nutr[ue];
            nutr[ue] -= outflow;
            total_outflow += outflow;
        }

        // 2. Decomposer mineralization
        for (int e = 0; e < N_ECOS; ++e) {
            size_t ue = static_cast<size_t>(e);
            int64_t decomp_bio = eco_role_bio[ue][ROLE_DECOMPOSER];
            if (decomp_bio > 0 && det[ue] > 0) {
                int64_t min_rate = clamp64(250 + fp_div(decomp_bio, 1200000) * 200, 100, 1800);
                int64_t mineral = fp_mul(det[ue], min_rate);
                if (mineral > det[ue]) mineral = det[ue];
                det[ue] -= mineral;
                nutr[ue] += mineral;
                role_contrib[ROLE_DECOMPOSER] += mineral;
            }
        }

        // 3. Producer & HabitatBuilder growth
        for (int id = 0; id < N_ENTITIES; ++id) {
            size_t uid = static_cast<size_t>(id);
            int r = ents[uid].role_id;
            if (r != ROLE_PRODUCER && r != ROLE_HABITAT_BUILDER && r != ROLE_ECOSYSTEM_ENGINEER) continue;
            size_t ue = static_cast<size_t>(cur_eco[uid]);
            int64_t cap_boost = FP_SCALE + strat.habitat_boost_fp + fp_div(eco_role_bio[ue][ROLE_HABITAT_BUILDER], ecos[ue].base_cap_fp) * 1500;
            int64_t eff_cap = fp_mul(ecos[ue].base_cap_fp, cap_boost);
            int64_t headroom = max64(0, eff_cap - eco_bio[ue]);
            if (headroom <= 0 || nutr[ue] <= 0) continue;
            int64_t rate = rls[static_cast<size_t>(r)].growth_fp;
            if (r == ROLE_PRODUCER) {
                int64_t poll_boost = FP_SCALE + clamp64(fp_div(eco_role_bio[ue][ROLE_POLLINATOR] + eco_role_bio[ue][ROLE_SEED_DISPERSER], 150000) * 400, 0, 2500);
                rate = fp_mul(rate, poll_boost);
                if (eco_role_bio[ue][ROLE_POLLINATOR] + eco_role_bio[ue][ROLE_SEED_DISPERSER] > 0) {
                    eco_recruit_flux[ue] += fp_mul(bio[uid], 120);
                }
            } else if (r == ROLE_HABITAT_BUILDER) {
                int64_t eng_boost = FP_SCALE + clamp64(fp_div(eco_role_bio[ue][ROLE_ECOSYSTEM_ENGINEER], 100000) * 300, 0, 1500);
                rate = fp_mul(rate, fp_mul(eng_boost, FP_SCALE + strat.habitat_boost_fp / 2));
            }
            int64_t temp_stress = abs64(env.temp_shift_fp + p.env_shift_fp) / 2;
            rate = max64(100, rate - fp_mul(temp_stress, ecos[ue].temp_sens_fp / 100));

            int64_t want = fp_mul(bio[uid], rate);
            int64_t cap_share = headroom / 16;
            int64_t gain = min64(want, min64(nutr[ue] / 4, cap_share));
            if (gain > 0) {
                nutr[ue] -= gain;
                bio[uid] += gain;
                eco_bio[ue] += gain;
                eco_role_bio[ue][static_cast<size_t>(r)] += gain;
                role_contrib[static_cast<size_t>(r)] += gain;
                if (r == ROLE_PRODUCER) {
                    role_contrib[ROLE_POLLINATOR] += fp_mul(gain, 150);
                    role_contrib[ROLE_SEED_DISPERSER] += fp_mul(gain, 150);
                }
            }
        }

        // 4. Detritivore & FilterFeeder intake
        for (int id = 0; id < N_ENTITIES; ++id) {
            size_t uid = static_cast<size_t>(id);
            int r = ents[uid].role_id;
            if (r != ROLE_DETRITIVORE && r != ROLE_FILTER_FEEDER) continue;
            size_t ue = static_cast<size_t>(cur_eco[uid]);
            if (det[ue] <= 0) continue;
            int64_t want = fp_mul(bio[uid], rls[static_cast<size_t>(r)].growth_fp);
            int64_t intake = min64(want, det[ue] / 8);
            if (intake > 0) {
                int64_t gain = fp_mul(intake, rls[static_cast<size_t>(r)].feed_eff_fp);
                det[ue] -= gain;
                bio[uid] += gain;
                role_contrib[static_cast<size_t>(r)] += intake;
            }
        }

        // 5. Trophic interactions (including Wa-Tor PREY & PREDATOR baseline)
        for (int id = 0; id < N_ENTITIES; ++id) {
            size_t uid = static_cast<size_t>(id);
            int r = ents[uid].role_id;
            if (rls[static_cast<size_t>(r)].interact_mask == 0) continue;
            int e = cur_eco[uid];
            size_t ue = static_cast<size_t>(e);
            int64_t demand = fp_mul(bio[uid], rls[static_cast<size_t>(r)].growth_fp);
            if (demand <= 0) continue;
            int n_in_eco = eco_cnt[ue];
            int64_t total_avail = 0;
            for (int idx = 0; idx < n_in_eco; ++idx) {
                int tid = eco_ids[ue][static_cast<size_t>(idx)];
                size_t utid = static_cast<size_t>(tid);
                if (allowed_interaction(r, ents[utid].role_id) && bio[utid] > 2000) {
                    total_avail += bio[utid] - 2000;
                }
            }
            if (total_avail <= 0) {
                if (r == ROLE_PREDATOR && bio[uid] > 1000) {
                    int64_t starve = fp_mul(bio[uid], 350);
                    if (starve > bio[uid] - 500) starve = bio[uid] - 500;
                    if (starve > 0) {
                        bio[uid] -= starve;
                        det[ue] += starve;
                    }
                }
                continue;
            }
            int64_t take_total = min64(demand, total_avail / 6);
            if (take_total <= 0) continue;
            int64_t taken_sum = 0;
            for (int idx = 0; idx < n_in_eco; ++idx) {
                int tid = eco_ids[ue][static_cast<size_t>(idx)];
                size_t utid = static_cast<size_t>(tid);
                if (allowed_interaction(r, ents[utid].role_id) && bio[utid] > 2000) {
                    int64_t avail = bio[utid] - 2000;
                    int64_t share = fp_mul_div(take_total, avail, total_avail);
                    if (share > avail) share = avail;
                    if (share > 0) {
                        bio[utid] -= share;
                        taken_sum += share;
                    }
                }
            }
            if (taken_sum > 0) {
                int64_t gain = fp_mul(taken_sum, rls[static_cast<size_t>(r)].feed_eff_fp);
                int64_t rem = taken_sum - gain;
                bio[uid] += gain;
                det[ue] += rem;
                role_contrib[static_cast<size_t>(r)] += taken_sum;
                if (r == ROLE_GRAZER) eco_grazing_flux[ue] += taken_sum;
            }
        }

        // 6. Natural + disturbance mortality & harvest
        bool in_dist = dist.duration > 0 && step >= dist.start_step && step < dist.start_step + dist.duration;
        for (int id = 0; id < N_ENTITIES; ++id) {
            size_t uid = static_cast<size_t>(id);
            int e = cur_eco[uid];
            size_t ue = static_cast<size_t>(e);
            int r = ents[uid].role_id;
            int64_t mort_rate = rls[static_cast<size_t>(r)].mort_fp;
            if (in_dist && (dist.target_eco == -1 || dist.target_eco == e)) {
                int64_t sev = fp_mul(dist.severity_fp, p.dist_mult_fp);
                int64_t mitig = strat.keystone_prot_fp / 4 + strat.habitat_boost_fp / 5;
                int64_t eff_sev = max64(200, sev - mitig);
                mort_rate += eff_sev / 12;
            }
            if (r == ROLE_PREDATOR || r == ROLE_APEX_PREDATOR || r == ROLE_MESOPREDATOR) {
                mort_rate = max64(80, mort_rate - strat.keystone_prot_fp / 20);
            }
            int64_t mort = fp_mul(bio[uid], mort_rate);
            if (mort > bio[uid] - 500) mort = max64(0, bio[uid] - 500);
            if (mort > 0) {
                bio[uid] -= mort;
                det[ue] += mort;
            }
            if (harv.rate_fp > 0 && (r == ROLE_PREY || r == ROLE_GRAZER || r == ROLE_OMNIVORE || r == ROLE_MESOPREDATOR || r == ROLE_PREDATOR)) {
                int64_t h_amt = fp_mul(bio[uid], harv.rate_fp);
                if (h_amt > bio[uid] - 500) h_amt = max64(0, bio[uid] - 500);
                if (h_amt > 0) {
                    bio[uid] -= h_amt;
                    total_harvested += h_amt;
                }
            }
        }

        // 7. Migration & Nutrient Transport
        if (mig_period > 0 && step % 4 == 0) {
            for (int id = 0; id < N_ENTITIES; ++id) {
                size_t uid = static_cast<size_t>(id);
                int r = ents[uid].role_id;
                if (!rls[static_cast<size_t>(r)].can_migrate) continue;
                int from_eco = cur_eco[uid];
                int to_eco = (from_eco + 1 + (id % 2)) % N_ECOS;
                if ((step / 4) % 2 == 1) to_eco = ents[uid].home_eco;
                if (to_eco != from_eco) {
                    cur_eco[uid] = to_eco;
                    size_t uf = static_cast<size_t>(from_eco);
                    size_t ut = static_cast<size_t>(to_eco);
                    if (r == ROLE_NUTRIENT_TRANSPORT && nutr[uf] > 5000) {
                        int64_t t_nutr = min64(fp_mul(nutr[uf], eff_mig_rate / 4), nutr[uf] / 10);
                        if (t_nutr > 0) {
                            nutr[uf] -= t_nutr;
                            nutr[ut] += t_nutr;
                            role_contrib[ROLE_NUTRIENT_TRANSPORT] += t_nutr;
                        }
                    }
                }
            }
        }

        // 8. Step summaries
        std::array<int64_t, N_ECOS> step_eco_bio{};
        int64_t step_total_bio = 0;
        for (int id = 0; id < N_ENTITIES; ++id) {
            size_t uid = static_cast<size_t>(id);
            size_t ue = static_cast<size_t>(cur_eco[uid]);
            step_eco_bio[ue] += bio[uid];
            step_total_bio += bio[uid];
            if (ents[uid].role_id == ROLE_PRODUCER) eco_prod_bio_sum[ue] += bio[uid];
        }
        for (int e = 0; e < N_ECOS; ++e) {
            size_t ue = static_cast<size_t>(e);
            eco_bio_sum[ue] += step_eco_bio[ue];
            if (step_eco_bio[ue] < eco_min_bio[ue]) eco_min_bio[ue] = step_eco_bio[ue];
            if (dist.duration > 0 && step >= dist.start_step + dist.duration && !eco_recovered[ue]) {
                if (step_eco_bio[ue] >= fp_mul(eco_pre_dist_bio[ue], 9000)) {
                    eco_recov_step[ue] = static_cast<int64_t>(step - (dist.start_step + dist.duration) + 1);
                    eco_recovered[ue] = true;
                }
            }
        }
        if (trace) {
            trace->total_bio_fp.push_back(step_total_bio);
            for (int e = 0; e < N_ECOS; ++e) {
                size_t ue = static_cast<size_t>(e);
                trace->eco_biomass_fp[ue].push_back(step_eco_bio[ue]);
                trace->eco_nutrient_fp[ue].push_back(nutr[ue]);
                trace->eco_detritus_fp[ue].push_back(det[ue]);
            }
        }
    }

    SimResult res;
    res.total_init_mass_fp = total_init_mass;
    res.total_inflow_fp = total_inflow;
    res.total_outflow_fp = total_outflow;
    res.total_harvested_fp = total_harvested;
    res.role_contrib_fp = role_contrib;
    res.trace = std::move(trace);

    std::array<int64_t, N_ECOS> eco_final_bio{};
    std::array<int64_t, N_ECOS> eco_final_prod{};
    std::array<int64_t, N_ECOS> eco_final_grazer{};
    std::array<int64_t, N_ECOS> eco_final_prey{};
    uint16_t all_active_roles = 0;

    for (int id = 0; id < N_ENTITIES; ++id) {
        size_t uid = static_cast<size_t>(id);
        if (bio[uid] < 0) res.negative_states++;
        size_t ue = static_cast<size_t>(cur_eco[uid]);
        int r = ents[uid].role_id;
        eco_final_bio[ue] += bio[uid];
        res.total_biomass_fp += bio[uid];
        if (bio[uid] > 0) all_active_roles |= static_cast<uint16_t>(1U << r);
        if (r == ROLE_PRODUCER) eco_final_prod[ue] += bio[uid];
        else if (r == ROLE_HABITAT_BUILDER) eco_hab_bio_end[ue] += bio[uid];
        else if (r == ROLE_GRAZER) eco_final_grazer[ue] += bio[uid];
        else if (r == ROLE_PREY) eco_final_prey[ue] += bio[uid];
    }

    int64_t total_mass_final = 0;
    for (int e = 0; e < N_ECOS; ++e) {
        size_t ue = static_cast<size_t>(e);
        if (nutr[ue] < 0 || det[ue] < 0) res.negative_states++;
        total_mass_final += nutr[ue] + det[ue] + eco_final_bio[ue];
    }
    res.total_final_mass_fp = total_mass_final;
    res.mass_balance_err_fp = abs64((total_init_mass + total_inflow) - (total_mass_final + total_harvested + total_outflow));

    int active_role_count = 0;
    for (int r = 0; r < N_ROLES; ++r) {
        if ((all_active_roles & static_cast<uint16_t>(1U << r)) != 0) active_role_count++;
    }
    res.biodiv_index_fp = static_cast<int64_t>(active_role_count) * FP_SCALE / static_cast<int64_t>(N_ROLES);

    std::vector<int64_t> eco_norm(N_ECOS);
    int64_t recov_sum = 0;
    for (int e = 0; e < N_ECOS; ++e) {
        size_t ue = static_cast<size_t>(e);
        int64_t hab_cover = clamp64(fp_div(eco_hab_bio_end[ue], ecos[ue].base_cap_fp / 4), 0, FP_SCALE);
        eco_norm[ue] = fp_div(eco_final_bio[ue], ecos[ue].base_cap_fp);
        int64_t rec_step = (dist.duration == 0) ? 0 : eco_recov_step[ue];
        recov_sum += rec_step;
        res.eco[ue] = EcoMetrics{eco_final_bio[ue], eco_min_bio[ue], hab_cover, rec_step, 0, 0, 0};
        if (e == ECO_MANGROVE) {
            res.eco[ue].primary_metric_fp = fp_div(eco_recruit_flux[ue], max64(1, eco_bio_sum[ue] / N_STEPS));
            res.eco[ue].second_metric_fp = hab_cover;
            res.eco[ue].third_metric_fp = eco_final_prey[ue] + eco_final_prod[ue] / 2;
        } else if (e == ECO_SEAGRASS) {
            int64_t mean_b = max64(1, eco_bio_sum[ue] / N_STEPS);
            int64_t swing = fp_div(eco_final_bio[ue] - eco_min_bio[ue], mean_b);
            res.eco[ue].primary_metric_fp = max64(0, FP_SCALE - swing);
            res.eco[ue].second_metric_fp = fp_div(eco_grazing_flux[ue], max64(1, eco_prod_bio_sum[ue] / N_STEPS));
            res.eco[ue].third_metric_fp = eco_final_prod[ue] - eco_min_bio[ue] / 4;
        } else if (e == ECO_CORAL) {
            res.eco[ue].primary_metric_fp = hab_cover;
            int64_t denom = max64(1, eco_final_grazer[ue] + eco_final_prod[ue]);
            res.eco[ue].second_metric_fp = fp_div(eco_final_grazer[ue], denom);
            res.eco[ue].third_metric_fp = hab_cover - fp_div(eco_final_prod[ue], ecos[ue].base_cap_fp / 2);
        } else {
            res.eco[ue].primary_metric_fp = eco_hab_bio_end[ue] + eco_final_prod[ue];
            res.eco[ue].second_metric_fp = fp_div(eco_recruit_flux[ue], max64(1, eco_final_bio[ue]));
            res.eco[ue].third_metric_fp = fp_div(eco_min_bio[ue], max64(1, eco_pre_dist_bio[ue]));
        }
    }
    res.mean_recovery_step = recov_sum * FP_SCALE / N_ECOS;
    res.eco_equity_jain_fp = jain_equity_fp(eco_norm);
    res.eco_gini_fp = gini_coeff_fp(eco_norm);
    return res;
}

} // namespace nawasagara
