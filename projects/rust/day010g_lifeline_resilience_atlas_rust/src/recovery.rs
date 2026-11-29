//! Discrete-time repair crew dispatch and network recovery simulation.

use std::collections::VecDeque;

use crate::cascade::eval_services;
use crate::city::{CityLifeline, Layer};
use crate::config::{
    DepConfigSpec, ResponseCapSpec, N_DISTRICTS, N_FACILITIES, N_POWER_NODES, N_ROAD_NODES, N_STEPS, N_WATER_NODES, STEP_HOURS,
};
use crate::hazard::DamageState;
use crate::stats::{gini_coeff, jain_equity};

#[derive(Clone, Copy, PartialEq, Eq)]
enum TargetKind {
    Node(usize),
    Edge(usize),
}

struct CrewState {
    road_loc: usize,
    busy_left: usize,
    target: Option<TargetKind>,
}

pub struct TraceSeries {
    pub fac_active_pct: Vec<f64>,
    pub road_access_pct: Vec<f64>,
    pub power_avail_pct: Vec<f64>,
    pub water_avail_pct: Vec<f64>,
    pub repaired_cum: Vec<usize>,
}

pub struct RecoveryResult {
    pub init_fac_active: usize,
    pub init_road_access_pct: f64,
    pub init_power_avail_pct: f64,
    pub init_water_avail_pct: f64,
    pub t50_hr: f64,
    pub t90_hr: f64,
    pub t100_hr: f64,
    pub weighted_loss_hr: f64,
    pub district_loss_hr: [f64; N_DISTRICTS],
    pub disparity_hr: f64,
    pub jain_district: f64,
    pub gini_district: f64,
    pub monotonicity_viol: usize,
    pub trace: Option<TraceSeries>,
}

/// Computes shortest road-hop distances from `start_loc` on the currently intact road graph.
fn road_hop_distances(city: &CityLifeline, node_failed: &[bool], edge_failed: &[bool], start_loc: usize) -> [usize; N_ROAD_NODES] {
    let mut dist = [999usize; N_ROAD_NODES];
    dist[start_loc] = 0;
    let mut q = VecDeque::with_capacity(N_ROAD_NODES);
    q.push_back(start_loc);
    while let Some(u) = q.pop_front() {
        let d = dist[u] + 1;
        for &(v, eid) in &city.road_adj[u] {
            if !edge_failed[eid] && !node_failed[v] && d < dist[v] {
                dist[v] = d;
                q.push_back(v);
            }
        }
    }
    dist
}

fn nearest_road_node(city: &CityLifeline, x: f64, y: f64) -> usize {
    let mut best = 0usize;
    let mut best_d2 = 1e18;
    for r in 0..N_ROAD_NODES {
        let dx = city.nodes[r].x - x;
        let dy = city.nodes[r].y - y;
        let d2 = dx * dx + dy * dy;
        if d2 < best_d2 {
            best_d2 = d2;
            best = r;
        }
    }
    best
}

pub fn simulate_recovery(
    city: &CityLifeline,
    dmg: &DamageState,
    dep: &DepConfigSpec,
    policy_idx: usize,
    resp: &ResponseCapSpec,
    record_trace: bool,
) -> RecoveryResult {
    let mut node_failed = dmg.node_failed.clone();
    let mut edge_failed = dmg.edge_failed.clone();

    let init_svc = eval_services(city, &node_failed, &edge_failed, dep);
    let mut t50 = if init_svc.active_weight_frac >= 0.50 {
        0.0
    } else {
        (N_STEPS as f64) * STEP_HOURS
    };
    let mut t90 = if init_svc.active_weight_frac >= 0.90 {
        0.0
    } else {
        (N_STEPS as f64) * STEP_HOURS
    };
    let mut t100 = if init_svc.active_fac_count == N_FACILITIES {
        0.0
    } else {
        (N_STEPS as f64) * STEP_HOURS
    };
    let mut hit50 = init_svc.active_weight_frac >= 0.50;
    let mut hit90 = init_svc.active_weight_frac >= 0.90;
    let mut hit100 = init_svc.active_fac_count == N_FACILITIES;

    let mut weighted_loss_hr = 0.0;
    let mut district_loss_hr = [0.0f64; N_DISTRICTS];
    let f_off = N_ROAD_NODES + N_POWER_NODES + N_WATER_NODES;

    let mut trace = if record_trace {
        Some(TraceSeries {
            fac_active_pct: Vec::with_capacity(N_STEPS),
            road_access_pct: Vec::with_capacity(N_STEPS),
            power_avail_pct: Vec::with_capacity(N_STEPS),
            water_avail_pct: Vec::with_capacity(N_STEPS),
            repaired_cum: Vec::with_capacity(N_STEPS),
        })
    } else {
        None
    };

    let depots = [0usize, 10, 2, 8, 0];
    let mut crews: Vec<CrewState> = (0..resp.n_crews)
        .map(|i| CrewState {
            road_loc: depots[i % depots.len()],
            busy_left: 0,
            target: None,
        })
        .collect();

    let mut node_claimed = vec![false; city.nodes.len()];
    let mut edge_claimed = vec![false; city.edges.len()];
    let mut repaired_cum = 0usize;
    let mut prev_failed_cnt = node_failed.iter().filter(|&&f| f).count() + edge_failed.iter().filter(|&&f| f).count();
    let mut mono_viol = 0usize;

    for step in 0..N_STEPS {
        let svc = eval_services(city, &node_failed, &edge_failed, dep);
        let hr = (step as f64) * STEP_HOURS;
        if !hit50 && svc.active_weight_frac >= 0.50 {
            t50 = hr;
            hit50 = true;
        }
        if !hit90 && svc.active_weight_frac >= 0.90 {
            t90 = hr;
            hit90 = true;
        }
        if !hit100 && svc.active_fac_count == N_FACILITIES {
            t100 = hr;
            hit100 = true;
        }

        for fi in 0..N_FACILITIES {
            if !svc.fac_active[fi] {
                let n = &city.nodes[f_off + fi];
                let loss = n.weight * STEP_HOURS;
                weighted_loss_hr += loss;
                district_loss_hr[n.district] += loss;
            }
        }

        if let Some(tr) = &mut trace {
            tr.fac_active_pct
                .push(100.0 * (svc.active_fac_count as f64) / (N_FACILITIES as f64));
            tr.road_access_pct.push(svc.road_access_pct);
            tr.power_avail_pct.push(svc.power_avail_pct);
            tr.water_avail_pct.push(svc.water_avail_pct);
            tr.repaired_cum.push(repaired_cum);
        }

        if step < resp.delay_steps {
            continue;
        }

        // Advance active crew repairs
        for c in &mut crews {
            if c.busy_left > 0 {
                c.busy_left -= 1;
                if c.busy_left == 0 {
                    if let Some(tgt) = c.target.take() {
                        match tgt {
                            TargetKind::Node(ni) => {
                                node_failed[ni] = false;
                                node_claimed[ni] = false;
                                c.road_loc = nearest_road_node(city, city.nodes[ni].x, city.nodes[ni].y);
                            }
                            TargetKind::Edge(ei) => {
                                edge_failed[ei] = false;
                                edge_claimed[ei] = false;
                                c.road_loc = nearest_road_node(city, city.edges[ei].mid_x, city.edges[ei].mid_y);
                            }
                        }
                        repaired_cum += 1;
                    }
                }
            }
        }

        let cur_failed_cnt = node_failed.iter().filter(|&&f| f).count() + edge_failed.iter().filter(|&&f| f).count();
        if cur_failed_cnt > prev_failed_cnt {
            mono_viol += 1;
        }
        prev_failed_cnt = cur_failed_cnt;

        // Assign idle crews
        for c in &mut crews {
            if c.busy_left > 0 || c.target.is_some() {
                continue;
            }
            let hops = road_hop_distances(city, &node_failed, &edge_failed, c.road_loc);
            let mut best_tgt: Option<TargetKind> = None;
            let mut best_score = -1e18;
            let mut best_dur = 1usize;

            for (ni, n) in city.nodes.iter().enumerate() {
                if !node_failed[ni] || node_claimed[ni] {
                    continue;
                }
                let r_node = nearest_road_node(city, n.x, n.y);
                let travel = if hops[r_node] < 900 {
                    hops[r_node] as f64
                } else {
                    6.0 // broken-road detour penalty
                };
                let layer_bonus = match n.layer {
                    Layer::Power if n.is_source => 1.8,
                    Layer::Water if n.is_source => 1.5,
                    Layer::Facility => 1.4,
                    Layer::Road => 1.2,
                    _ => 1.0,
                };
                let score = match policy_idx {
                    0 => -(travel + 0.1 * (n.base_repair_steps as f64)),  // NearestFirst
                    1 => n.weight * layer_bonus - 0.05 * travel,          // CriticalWeightFirst
                    _ => (n.weight * layer_bonus) / (1.0 + 0.6 * travel), // BalancedTravelService
                };
                if score > best_score {
                    best_score = score;
                    best_tgt = Some(TargetKind::Node(ni));
                    let raw_dur = ((n.base_repair_steps as f64) * resp.repair_speed).round().max(1.0) as usize;
                    let travel_step = if hops[r_node] >= 900 { 1 } else { 0 };
                    best_dur = raw_dur + travel_step;
                }
            }

            for (ei, e) in city.edges.iter().enumerate() {
                if !edge_failed[ei] || edge_claimed[ei] {
                    continue;
                }
                let r_node = nearest_road_node(city, e.mid_x, e.mid_y);
                let travel = if hops[r_node] < 900 { hops[r_node] as f64 } else { 6.0 };
                let layer_bonus = if e.layer == Layer::Road { 1.35 } else { 1.1 };
                let score = match policy_idx {
                    0 => -(travel + 0.1 * (e.base_repair_steps as f64)),
                    1 => e.weight * layer_bonus - 0.05 * travel,
                    _ => (e.weight * layer_bonus) / (1.0 + 0.6 * travel),
                };
                if score > best_score {
                    best_score = score;
                    best_tgt = Some(TargetKind::Edge(ei));
                    let raw_dur = ((e.base_repair_steps as f64) * resp.repair_speed).round().max(1.0) as usize;
                    let travel_step = if hops[r_node] >= 900 { 1 } else { 0 };
                    best_dur = raw_dur + travel_step;
                }
            }

            if let Some(tgt) = best_tgt {
                match tgt {
                    TargetKind::Node(ni) => node_claimed[ni] = true,
                    TargetKind::Edge(ei) => edge_claimed[ei] = true,
                }
                c.target = Some(tgt);
                c.busy_left = best_dur;
            }
        }
    }

    let d_min = district_loss_hr.iter().cloned().fold(1e18, f64::min);
    let d_max = district_loss_hr.iter().cloned().fold(-1e18, f64::max);

    RecoveryResult {
        init_fac_active: init_svc.active_fac_count,
        init_road_access_pct: init_svc.road_access_pct,
        init_power_avail_pct: init_svc.power_avail_pct,
        init_water_avail_pct: init_svc.water_avail_pct,
        t50_hr: t50,
        t90_hr: t90,
        t100_hr: t100,
        weighted_loss_hr,
        district_loss_hr,
        disparity_hr: d_max - d_min,
        jain_district: jain_equity(&district_loss_hr),
        gini_district: gini_coeff(&district_loss_hr),
        monotonicity_viol: mono_viol,
        trace,
    }
}
