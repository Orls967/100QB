//! 72-hour coastal fish cold-chain simulation with FEFO, capacity limits, and mass balance.

use crate::config::{
    AMBIENT_PATTERNS, CAP_DISRUPTS, CATCH_PATTERNS, COLD_PACKAGES, DEMAND_PATTERNS, MAX_AGE_HR, N_DISTRICTS, N_HUBS, N_LANDINGS, N_MARKETS,
    N_NODES, N_STEPS, Q_SPOIL_MIN, T_COOL_C,
};
use crate::network::TelukNetwork;
use crate::stats::{gini_coeff, jain_equity};
use crate::thermal::{ambient_temp_c, eval_transit_arrival, fefo_order_into, quality_from_exposure, step_lot_thermal, Lot};

#[derive(Clone, Copy)]
pub struct SimParams10h {
    pub catch_idx: usize,
    pub amb_idx: usize,
    pub pkg_idx: usize,
    pub dem_idx: usize,
    pub disp_idx: usize,
    pub cap_idx: usize,
    pub catch_mult: f64,
    pub temp_shift_c: f64,
    pub demand_mult: f64,
    pub record_trace: bool,
}

impl SimParams10h {
    pub fn default_for(ci: usize, ai: usize, ki: usize, di: usize, pi: usize, wi: usize) -> Self {
        Self {
            catch_idx: ci,
            amb_idx: ai,
            pkg_idx: ki,
            dem_idx: di,
            disp_idx: pi,
            cap_idx: wi,
            catch_mult: 1.0,
            temp_shift_c: 0.0,
            demand_mult: 1.0,
            record_trace: false,
        }
    }
}

pub struct Trace10h {
    pub ambient_c: Vec<f64>,
    pub mean_lot_temp_c: Vec<f64>,
    pub mean_arrival_q: Vec<f64>,
    pub hub_stock_kg: Vec<f64>,
    pub spoiled_cum_kg: Vec<f64>,
    pub delivered_cum_kg: Vec<f64>,
}

pub struct SimResult10h {
    pub catch_in_kg: f64,
    pub delivered_kg: f64,
    pub ending_stock_kg: f64,
    pub spoiled_kg: f64,
    pub demand_total_kg: f64,
    pub unmet_demand_kg: f64,
    pub fill_rate_pct: f64,
    pub spoil_pct: f64,
    pub mean_exposure_ch: f64,
    pub mean_arrival_quality: f64,
    pub mean_travel_hr: f64,
    pub hub_util_pct: f64,
    pub fleet_util_pct: f64,
    pub cost_units: f64,
    pub mass_balance_err_kg: f64,
    pub district_fill_pct: [f64; N_DISTRICTS],
    pub disparity_pct: f64,
    pub jain_district: f64,
    pub gini_district: f64,
    pub trace: Option<Trace10h>,
}

pub struct RoutingCache {
    pub hub_dist: [[f64; N_NODES]; N_HUBS],
    pub hub_cap: [[f64; N_NODES]; N_HUBS],
    pub landing_best_hub: [Option<(usize, f64, f64)>; N_LANDINGS],
    pub hub_market_dist_order: [[usize; N_MARKETS]; N_HUBS],
    pub market_districts: [usize; N_MARKETS],
}

impl RoutingCache {
    pub fn build(net: &TelukNetwork, blocked_edge: Option<usize>) -> Self {
        let mut hub_dist = [[f64::INFINITY; N_NODES]; N_HUBS];
        let mut hub_cap = [[0.0f64; N_NODES]; N_HUBS];
        let m_off = N_LANDINGS + N_HUBS;
        let mut hub_market_dist_order = [[0usize; N_MARKETS]; N_HUBS];
        for h in 0..N_HUBS {
            let (d, c) = net.shortest_paths(N_LANDINGS + h, blocked_edge);
            hub_dist[h] = d;
            hub_cap[h] = c;
            let mut ord = [0usize; N_MARKETS];
            for (i, slot) in ord.iter_mut().enumerate() {
                *slot = i;
            }
            ord.sort_by(|&a, &b| d[m_off + a].partial_cmp(&d[m_off + b]).unwrap_or(std::cmp::Ordering::Equal));
            hub_market_dist_order[h] = ord;
        }
        let mut market_districts = [0usize; N_MARKETS];
        for mi in 0..N_MARKETS {
            market_districts[mi] = net.nodes[m_off + mi].district;
        }
        let mut landing_best_hub = [None; N_LANDINGS];
        for l in 0..N_LANDINGS {
            let (d, c) = net.shortest_paths(l, blocked_edge);
            let mut best: Option<(usize, f64, f64)> = None;
            for h in 0..N_HUBS {
                let hn = N_LANDINGS + h;
                if d[hn].is_finite() && c[hn] > 0.0 {
                    if best.map(|b| d[hn] < b.1).unwrap_or(true) {
                        best = Some((h, d[hn], c[hn]));
                    }
                }
            }
            landing_best_hub[l] = best;
        }
        Self {
            hub_dist,
            hub_cap,
            landing_best_hub,
            hub_market_dist_order,
            market_districts,
        }
    }
}

pub fn run_cold_chain_sim(net: &TelukNetwork, rcache: &RoutingCache, p: SimParams10h) -> SimResult10h {
    let cs = &CATCH_PATTERNS[p.catch_idx];
    let amb = &AMBIENT_PATTERNS[p.amb_idx];
    let pkg = &COLD_PACKAGES[p.pkg_idx];
    let dem = &DEMAND_PATTERNS[p.dem_idx];
    let cap = &CAP_DISRUPTS[p.cap_idx];

    let mut lots: Vec<Lot> = Vec::with_capacity(256);
    let mut order: Vec<usize> = Vec::with_capacity(256);
    let mut catch_in_kg = 0.0;
    let mut delivered_kg = 0.0;
    let mut spoiled_kg = 0.0;
    let mut demand_total_kg = 0.0;
    let mut dist_dem_kg = [0.0f64; N_DISTRICTS];
    let mut dist_del_kg = [0.0f64; N_DISTRICTS];

    let mut exp_weighted = 0.0;
    let mut qual_weighted = 0.0;
    let mut travel_weighted = 0.0;
    let mut hub_occ_sum = 0.0;
    let mut fleet_used_sum = 0.0;

    let mut trace = if p.record_trace {
        Some(Trace10h {
            ambient_c: Vec::with_capacity(N_STEPS),
            mean_lot_temp_c: Vec::with_capacity(N_STEPS),
            mean_arrival_q: Vec::with_capacity(N_STEPS),
            hub_stock_kg: Vec::with_capacity(N_STEPS),
            spoiled_cum_kg: Vec::with_capacity(N_STEPS),
            delivered_cum_kg: Vec::with_capacity(N_STEPS),
        })
    } else {
        None
    };

    let m_off = N_LANDINGS + N_HUBS;

    for step in 0..N_STEPS {
        let hr_day = step % 24;
        let t_amb = ambient_temp_c(amb, step, p.temp_shift_c);
        let in_outage = cap.outage_dur > 0 && step >= cap.outage_start && step < (cap.outage_start + cap.outage_dur);

        // 1. Hourly landings -> move to nearest reachable hub (up to hub_cap_kg)
        let mut hub_stock = [0.0f64; N_HUBS];
        for lot in &lots {
            hub_stock[lot.hub_idx] += lot.qty_kg;
        }
        let pulse = if (4..=9).contains(&hr_day) {
            cs.morning_pulse
        } else if (16..=19).contains(&hr_day) && cs.idx == 5 {
            1.45
        } else {
            0.55
        };

        for l in 0..N_LANDINGS {
            let bias = if l < 2 { cs.west_bias } else { 2.0 - cs.west_bias };
            let land_kg = (cs.base_kg_hr / (N_LANDINGS as f64)) * pulse * bias.max(0.25) * p.catch_mult;
            if land_kg <= 1e-9 {
                continue;
            }
            catch_in_kg += land_kg;
            if let Some((h, trav, l_cap)) = rcache.landing_best_hub[l] {
                let avail_hub = (cap.hub_cap_kg - hub_stock[h]).max(0.0);
                let move_kg = land_kg.min(avail_hub).min(l_cap);
                let overflow = land_kg - move_kg;
                if overflow > 0.0 {
                    spoiled_kg += overflow; // unstored landing overflow spoils
                }
                if move_kg > 1e-9 {
                    let t_init = (t_amb - 4.0 - pkg.ice_offset_c).max(T_COOL_C);
                    let mut lot = Lot {
                        hub_idx: h,
                        qty_kg: move_kg,
                        age_hr: 0,
                        temp_c: t_init,
                        exposure_ch: 0.0,
                        quality: 100.0,
                    };
                    let (_, exp_a, q_a) = eval_transit_arrival(&lot, t_amb, pkg.transit_k, pkg.ice_offset_c, trav);
                    lot.exposure_ch = exp_a;
                    lot.quality = q_a;
                    hub_stock[h] += move_kg;
                    lots.push(lot);
                }
            } else {
                spoiled_kg += land_kg; // disconnected landing
            }
        }

        // 2. Hub storage thermal & aging step, then spoil check
        let t_hub_tgt = if in_outage {
            T_COOL_C + (1.0 - pkg.hub_backup_frac) * (t_amb - T_COOL_C)
        } else {
            T_COOL_C
        };
        let k_hub = if in_outage {
            0.28 * (1.0 - 0.5 * pkg.hub_backup_frac) + 0.08
        } else {
            0.45
        };

        let mut i = 0;
        while i < lots.len() {
            step_lot_thermal(&mut lots[i], t_hub_tgt, k_hub, 1.0);
            if lots[i].quality < Q_SPOIL_MIN || lots[i].age_hr >= MAX_AGE_HR {
                spoiled_kg += lots[i].qty_kg;
                lots.swap_remove(i);
            } else {
                i += 1;
            }
        }

        // 3. Hourly market demand & FEFO dispatch
        let dem_pulse = if (6..=11).contains(&hr_day) {
            dem.morning_skew
        } else if (17..=21).contains(&hr_day) {
            2.0 - dem.morning_skew
        } else {
            0.65
        };
        let mut m_rem = [0.0f64; N_MARKETS];
        for mi in 0..N_MARKETS {
            let n = &net.nodes[m_off + mi];
            let u_bias = if n.district == 0 || n.district == 2 {
                dem.urban_bias
            } else {
                2.0 - dem.urban_bias
            };
            let d_kg = (220.0 / (N_MARKETS as f64)) * dem.scale * n.demand_weight * dem_pulse.max(0.3) * u_bias.max(0.3) * p.demand_mult;
            m_rem[mi] = d_kg;
            demand_total_kg += d_kg;
            dist_dem_kg[n.district] += d_kg;
        }

        let mut fleet_rem = cap.fleet_cap_kg_hr;
        fefo_order_into(&lots, &mut order);

        // Market ordering depends on dispatch policy P0..P2
        let mut m_order = [0usize; N_MARKETS];
        for (i, slot) in m_order.iter_mut().enumerate() {
            *slot = i;
        }
        let mut m_rem_dirty = true;
        let mut last_h: Option<usize> = None;
        let mut dist_dirty = true;
        let mut step_q_sum = 0.0;
        let mut step_q_kg = 0.0;

        for &lot_idx in &order {
            if fleet_rem <= 1e-6 {
                break;
            }
            if lots[lot_idx].qty_kg <= 1e-9 {
                continue;
            }
            let h = lots[lot_idx].hub_idx;
            let active_order: &[usize; N_MARKETS] = match p.disp_idx {
                0 => &rcache.hub_market_dist_order[h],
                1 => {
                    if m_rem_dirty {
                        m_order.sort_by(|&a, &b| m_rem[b].partial_cmp(&m_rem[a]).unwrap_or(std::cmp::Ordering::Equal));
                        m_rem_dirty = false;
                    }
                    &m_order
                }
                _ => {
                    if dist_dirty || last_h != Some(h) {
                        let mut dist_fill = [1.0f64; N_DISTRICTS];
                        for d in 0..N_DISTRICTS {
                            if dist_dem_kg[d] > 0.0 {
                                dist_fill[d] = dist_del_kg[d] / dist_dem_kg[d];
                            }
                        }
                        m_order.sort_by(|&a, &b| {
                            let sc_a = rcache.hub_dist[h][m_off + a] + 3.0 * dist_fill[rcache.market_districts[a]];
                            let sc_b = rcache.hub_dist[h][m_off + b] + 3.0 * dist_fill[rcache.market_districts[b]];
                            sc_a.partial_cmp(&sc_b).unwrap_or(std::cmp::Ordering::Equal)
                        });
                        last_h = Some(h);
                        dist_dirty = false;
                    }
                    &m_order
                }
            };

            for &mi in active_order {
                if lots[lot_idx].qty_kg <= 1e-9 || fleet_rem <= 1e-6 {
                    break;
                }
                if m_rem[mi] <= 1e-6 {
                    continue;
                }
                let trav = rcache.hub_dist[h][m_off + mi];
                let r_cap = rcache.hub_cap[h][m_off + mi];
                if !trav.is_finite() || r_cap <= 0.0 {
                    continue;
                }
                let send = lots[lot_idx].qty_kg.min(m_rem[mi]).min(fleet_rem).min(r_cap);
                if send <= 1e-9 {
                    continue;
                }
                let (_, exp_arr, q_arr) = eval_transit_arrival(&lots[lot_idx], t_amb, pkg.transit_k, pkg.ice_offset_c, trav);
                lots[lot_idx].qty_kg -= send;
                m_rem[mi] -= send;
                fleet_rem -= send;
                m_rem_dirty = true;

                if q_arr < Q_SPOIL_MIN {
                    spoiled_kg += send;
                } else {
                    delivered_kg += send;
                    dist_del_kg[rcache.market_districts[mi]] += send;
                    dist_dirty = true;
                    exp_weighted += send * exp_arr;
                    qual_weighted += send * q_arr;
                    travel_weighted += send * trav;
                    step_q_sum += send * q_arr;
                    step_q_kg += send;
                }
            }
        }
        lots.retain(|l| l.qty_kg > 1e-9);

        let cur_stock: f64 = lots.iter().map(|l| l.qty_kg).sum();
        hub_occ_sum += cur_stock / (cap.hub_cap_kg * (N_HUBS as f64));
        fleet_used_sum += (cap.fleet_cap_kg_hr - fleet_rem) / cap.fleet_cap_kg_hr;

        if let Some(tr) = &mut trace {
            let mean_t = if !lots.is_empty() {
                lots.iter().map(|l| l.temp_c).sum::<f64>() / (lots.len() as f64)
            } else {
                t_hub_tgt
            };
            let mean_q = if step_q_kg > 0.0 {
                step_q_sum / step_q_kg
            } else {
                quality_from_exposure(0.0, 0.0)
            };
            tr.ambient_c.push(t_amb);
            tr.mean_lot_temp_c.push(mean_t);
            tr.mean_arrival_q.push(mean_q);
            tr.hub_stock_kg.push(cur_stock);
            tr.spoiled_cum_kg.push(spoiled_kg);
            tr.delivered_cum_kg.push(delivered_kg);
        }
    }

    let ending_stock_kg: f64 = lots.iter().map(|l| l.qty_kg).sum();
    let mass_balance_err_kg = (catch_in_kg - (delivered_kg + ending_stock_kg + spoiled_kg)).abs();
    let unmet_demand_kg = (demand_total_kg - delivered_kg).max(0.0);
    let fill_rate_pct = if demand_total_kg > 0.0 {
        100.0 * delivered_kg / demand_total_kg
    } else {
        100.0
    };
    let spoil_pct = if catch_in_kg > 0.0 { 100.0 * spoiled_kg / catch_in_kg } else { 0.0 };

    let mut district_fill_pct = [0.0f64; N_DISTRICTS];
    for d in 0..N_DISTRICTS {
        district_fill_pct[d] = if dist_dem_kg[d] > 0.0 {
            100.0 * dist_del_kg[d] / dist_dem_kg[d]
        } else {
            100.0
        };
    }
    let d_min = district_fill_pct.iter().cloned().fold(1e18, f64::min);
    let d_max = district_fill_pct.iter().cloned().fold(-1e18, f64::max);

    SimResult10h {
        catch_in_kg,
        delivered_kg,
        ending_stock_kg,
        spoiled_kg,
        demand_total_kg,
        unmet_demand_kg,
        fill_rate_pct,
        spoil_pct,
        mean_exposure_ch: if delivered_kg > 0.0 { exp_weighted / delivered_kg } else { 0.0 },
        mean_arrival_quality: if delivered_kg > 0.0 { qual_weighted / delivered_kg } else { 0.0 },
        mean_travel_hr: if delivered_kg > 0.0 { travel_weighted / delivered_kg } else { 0.0 },
        hub_util_pct: 100.0 * hub_occ_sum / (N_STEPS as f64),
        fleet_util_pct: 100.0 * fleet_used_sum / (N_STEPS as f64),
        cost_units: pkg.cost_units,
        mass_balance_err_kg,
        district_fill_pct,
        disparity_pct: d_max - d_min,
        jain_district: jain_equity(&district_fill_pct),
        gini_district: gini_coeff(&district_fill_pct),
        trace,
    }
}
