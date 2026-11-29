//! Multi-layer dependency propagation (Road -> Power -> Water -> Critical Facilities).

use crate::city::CityLifeline;
use crate::config::{DepConfigSpec, N_FACILITIES, N_POWER_NODES, N_ROAD_NODES, N_WATER_NODES};

pub struct ServiceStatus {
    pub road_reach: [bool; N_ROAD_NODES],
    pub power_ok: [bool; N_POWER_NODES],
    pub water_ok: [bool; N_WATER_NODES],
    pub fac_active: [bool; N_FACILITIES],
    pub road_access_pct: f64,
    pub power_avail_pct: f64,
    pub water_avail_pct: f64,
    pub active_fac_count: usize,
    pub active_weight_frac: f64,
}

/// Evaluates cross-layer reachability and facility activation given intact/failed components.
pub fn eval_services(city: &CityLifeline, node_failed: &[bool], edge_failed: &[bool], dep: &DepConfigSpec) -> ServiceStatus {
    // 1. Road BFS from intact district depots (local 0, 2, 8, 10) using stack array queue
    let mut road_reach = [false; N_ROAD_NODES];
    let mut q = [0usize; N_ROAD_NODES];
    let (mut head, mut tail) = (0usize, 0usize);
    for &depot in &[0usize, 2, 8, 10] {
        if !node_failed[depot] {
            road_reach[depot] = true;
            q[tail] = depot;
            tail += 1;
        }
    }
    while head < tail {
        let u = q[head];
        head += 1;
        for &(v, eid) in &city.road_adj[u] {
            if !edge_failed[eid] && !node_failed[v] && !road_reach[v] {
                road_reach[v] = true;
                q[tail] = v;
                tail += 1;
            }
        }
    }

    // 2. Power BFS from intact power plants (local 0 and 10; global 16 and 26)
    let mut power_ok = [false; N_POWER_NODES];
    head = 0;
    tail = 0;
    for &plant_loc in &[0usize, 10] {
        let g_id = N_ROAD_NODES + plant_loc;
        if !node_failed[g_id] {
            power_ok[plant_loc] = true;
            q[tail] = plant_loc;
            tail += 1;
        }
    }
    while head < tail {
        let u = q[head];
        head += 1;
        for &(v, eid) in &city.power_adj[u] {
            if !edge_failed[eid] && !node_failed[N_ROAD_NODES + v] && !power_ok[v] {
                power_ok[v] = true;
                q[tail] = v;
                tail += 1;
            }
        }
    }

    // 3. Water BFS from intact water plants (local 5 and 15), gated by power if required
    let mut water_ok = [false; N_WATER_NODES];
    let w_off = N_ROAD_NODES + N_POWER_NODES;
    head = 0;
    tail = 0;
    for (idx, &plant_loc) in [5usize, 15].iter().enumerate() {
        let g_id = w_off + plant_loc;
        let p_loc = city.water_plant_power[idx];
        let powered = !dep.water_needs_power || power_ok[p_loc];
        if !node_failed[g_id] && powered {
            water_ok[plant_loc] = true;
            q[tail] = plant_loc;
            tail += 1;
        }
    }
    while head < tail {
        let u = q[head];
        head += 1;
        for &(v, eid) in &city.water_adj[u] {
            if !edge_failed[eid] && !node_failed[w_off + v] && !water_ok[v] {
                water_ok[v] = true;
                q[tail] = v;
                tail += 1;
            }
        }
    }

    // 4. Critical facilities (global 48..59) + cross-layer feeder edge (edges 72..83)
    let f_off = N_ROAD_NODES + N_POWER_NODES + N_WATER_NODES;
    let xe_off = 72usize;
    let mut fac_active = [false; N_FACILITIES];
    let mut active_cnt = 0usize;
    let mut active_w = 0.0;
    let mut total_w = 0.0;

    for fi in 0..N_FACILITIES {
        let g_id = f_off + fi;
        let w = city.nodes[g_id].weight;
        total_w += w;
        if node_failed[g_id] {
            continue;
        }
        let r_ok = !dep.fac_needs_road || road_reach[city.fac_road_node[fi]];
        let p_ok = !dep.fac_needs_power || (power_ok[city.fac_power_node[fi]] && !edge_failed[xe_off + fi]);
        let w_ok = !dep.fac_needs_water || water_ok[city.fac_water_node[fi]];
        if r_ok && p_ok && w_ok {
            fac_active[fi] = true;
            active_cnt += 1;
            active_w += w;
        }
    }

    let r_cnt = road_reach.iter().filter(|&&x| x).count();
    let p_cnt = power_ok.iter().filter(|&&x| x).count();
    let w_cnt = water_ok.iter().filter(|&&x| x).count();

    ServiceStatus {
        road_reach,
        power_ok,
        water_ok,
        fac_active,
        road_access_pct: 100.0 * (r_cnt as f64) / (N_ROAD_NODES as f64),
        power_avail_pct: 100.0 * (p_cnt as f64) / (N_POWER_NODES as f64),
        water_avail_pct: 100.0 * (w_cnt as f64) / (N_WATER_NODES as f64),
        active_fac_count: active_cnt,
        active_weight_frac: if total_w > 0.0 { active_w / total_w } else { 1.0 },
    }
}
