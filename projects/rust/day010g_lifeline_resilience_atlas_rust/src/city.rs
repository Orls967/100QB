//! Synthetic Kota Wanasagara multi-layer lifeline network (60 nodes, 84 edges, 4 districts).

use crate::config::{CITY_SIZE_M, N_FACILITIES, N_POWER_NODES, N_ROAD_NODES, N_WATER_NODES};

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum Layer {
    Road,
    Power,
    Water,
    Facility,
}

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum CompKind {
    RoadNode,
    RoadBridge,
    PowerPlant,
    PowerSub,
    PowerLine,
    WaterPlant,
    WaterNode,
    WaterPipe,
    FacilityCritical,
}

#[allow(dead_code)]
#[derive(Clone)]
pub struct Node {
    pub id: usize,
    pub code: String,
    pub layer: Layer,
    pub kind: CompKind,
    pub district: usize,
    pub x: f64,
    pub y: f64,
    pub weight: f64,
    pub base_repair_steps: usize,
    pub is_source: bool, // true for road depot, power plant, water plant
}

#[allow(dead_code)]
#[derive(Clone)]
pub struct Edge {
    pub id: usize,
    pub code: String,
    pub layer: Layer,
    pub kind: CompKind,
    pub u: usize, // global node index
    pub v: usize, // global node index
    pub mid_x: f64,
    pub mid_y: f64,
    pub length_m: f64,
    pub weight: f64,
    pub base_repair_steps: usize,
}

pub struct CityLifeline {
    pub nodes: Vec<Node>,
    pub edges: Vec<Edge>,
    pub road_adj: Vec<Vec<(usize, usize)>>, // road_local (0..15) -> Vec<(neighbor_local, edge_id)>
    pub power_adj: Vec<Vec<(usize, usize)>>,
    pub water_adj: Vec<Vec<(usize, usize)>>,
    pub fac_road_node: [usize; N_FACILITIES],
    pub fac_power_node: [usize; N_FACILITIES],
    pub fac_water_node: [usize; N_FACILITIES],
    pub water_plant_power: [usize; 2], // power node index for W00 and W08
    pub node_road_loc: Vec<usize>,
    pub edge_road_loc: Vec<usize>,
}

fn nearest_road_for_xy(nodes: &[Node], x: f64, y: f64) -> usize {
    let mut best = 0usize;
    let mut best_d2 = 1e18;
    for r in 0..N_ROAD_NODES {
        let dx = nodes[r].x - x;
        let dy = nodes[r].y - y;
        let d2 = dx * dx + dy * dy;
        if d2 < best_d2 {
            best_d2 = d2;
            best = r;
        }
    }
    best
}

impl CityLifeline {
    pub fn build() -> Self {
        let mut nodes = Vec::with_capacity(60);
        let mut edges = Vec::with_capacity(84);

        // 4x4 grid coordinates across [200, 2200] m
        // Quadrant mapping: D0(x<1200,y<1200), D1(x<1200,y>=1200), D2(x>=1200,y>=1200), D3(x>=1200,y<1200)
        let district_of = |x: f64, y: f64| -> usize {
            match (x >= 1200.0, y >= 1200.0) {
                (false, false) => 0,
                (false, true) => 1,
                (true, true) => 2,
                (true, false) => 3,
            }
        };

        // 16 Road nodes (0..15): 4x4 grid, depots at 0, 2, 8, 10 (one per district)
        for gy in 0..4 {
            for gx in 0..4 {
                let idx = gy * 4 + gx;
                let x = 300.0 + (gx as f64) * 600.0;
                let y = 300.0 + (gy as f64) * 600.0;
                let is_depot = matches!(idx, 0 | 2 | 8 | 10);
                nodes.push(Node {
                    id: nodes.len(),
                    code: format!("RN{:02}", idx),
                    layer: Layer::Road,
                    kind: CompKind::RoadNode,
                    district: district_of(x, y),
                    x,
                    y,
                    weight: if is_depot { 2.5 } else { 1.4 },
                    base_repair_steps: 2,
                    is_source: is_depot,
                });
            }
        }

        // 16 Power nodes (16..31): plants at local 0 (D0) and local 10 (D2)
        for gy in 0..4 {
            for gx in 0..4 {
                let idx = gy * 4 + gx;
                let x = 340.0 + (gx as f64) * 580.0;
                let y = 340.0 + (gy as f64) * 580.0;
                let is_plant = idx == 0 || idx == 10;
                nodes.push(Node {
                    id: nodes.len(),
                    code: format!("PN{:02}", idx),
                    layer: Layer::Power,
                    kind: if is_plant { CompKind::PowerPlant } else { CompKind::PowerSub },
                    district: district_of(x, y),
                    x,
                    y,
                    weight: if is_plant { 3.5 } else { 1.8 },
                    base_repair_steps: if is_plant { 4 } else { 2 },
                    is_source: is_plant,
                });
            }
        }

        // 16 Water nodes (32..47): plants at local 5 (D0/D1 border) and local 15 (D2)
        for gy in 0..4 {
            for gx in 0..4 {
                let idx = gy * 4 + gx;
                let x = 260.0 + (gx as f64) * 620.0;
                let y = 260.0 + (gy as f64) * 620.0;
                let is_plant = idx == 5 || idx == 15;
                nodes.push(Node {
                    id: nodes.len(),
                    code: format!("WN{:02}", idx),
                    layer: Layer::Water,
                    kind: if is_plant { CompKind::WaterPlant } else { CompKind::WaterNode },
                    district: district_of(x, y),
                    x,
                    y,
                    weight: if is_plant { 3.2 } else { 1.6 },
                    base_repair_steps: if is_plant { 4 } else { 2 },
                    is_source: is_plant,
                });
            }
        }

        // 12 Critical Facilities (48..59): 3 per district
        let fac_specs: [(f64, f64, f64, usize, usize, usize); N_FACILITIES] = [
            // D0 (SW)
            (420.0, 420.0, 4.0, 0, 0, 0),
            (880.0, 460.0, 3.0, 1, 1, 1),
            (480.0, 880.0, 3.2, 4, 4, 4),
            // D1 (NW)
            (420.0, 1520.0, 4.0, 8, 8, 8),
            (880.0, 1540.0, 3.0, 9, 9, 9),
            (460.0, 2060.0, 2.8, 12, 12, 12),
            // D2 (NE)
            (1540.0, 1540.0, 4.0, 10, 10, 10),
            (2040.0, 1520.0, 3.2, 11, 11, 11),
            (1560.0, 2060.0, 3.0, 14, 14, 14),
            // D3 (SE)
            (1540.0, 440.0, 3.8, 2, 2, 2),
            (2060.0, 460.0, 3.0, 3, 3, 3),
            (1560.0, 920.0, 2.8, 6, 6, 6),
        ];
        let mut fac_road_node = [0usize; N_FACILITIES];
        let mut fac_power_node = [0usize; N_FACILITIES];
        let mut fac_water_node = [0usize; N_FACILITIES];
        for (fi, &(x, y, w, rn, pn, wn)) in fac_specs.iter().enumerate() {
            fac_road_node[fi] = rn;
            fac_power_node[fi] = pn;
            fac_water_node[fi] = wn;
            nodes.push(Node {
                id: nodes.len(),
                code: format!("FC{:02}", fi),
                layer: Layer::Facility,
                kind: CompKind::FacilityCritical,
                district: district_of(x, y),
                x,
                y,
                weight: w,
                base_repair_steps: 3,
                is_source: false,
            });
        }

        // Helper to add 24 grid edges per layer (4x4 grid has 12 horiz + 12 vert = 24 edges)
        let mut road_adj = vec![Vec::new(); N_ROAD_NODES];
        let mut power_adj = vec![Vec::new(); N_POWER_NODES];
        let mut water_adj = vec![Vec::new(); N_WATER_NODES];

        let mut add_grid_edges = |offset: usize, layer: Layer, prefix: &str, adj: &mut Vec<Vec<(usize, usize)>>| {
            for gy in 0..4 {
                for gx in 0..4 {
                    let u_loc = gy * 4 + gx;
                    let u = offset + u_loc;
                    if gx + 1 < 4 {
                        let v_loc = gy * 4 + (gx + 1);
                        let v = offset + v_loc;
                        let len = ((nodes[u].x - nodes[v].x).powi(2) + (nodes[u].y - nodes[v].y).powi(2)).sqrt();
                        let kind = match layer {
                            Layer::Road => CompKind::RoadBridge,
                            Layer::Power => CompKind::PowerLine,
                            _ => CompKind::WaterPipe,
                        };
                        let eid = edges.len();
                        edges.push(Edge {
                            id: eid,
                            code: format!("{}{:02}", prefix, eid),
                            layer,
                            kind,
                            u,
                            v,
                            mid_x: 0.5 * (nodes[u].x + nodes[v].x),
                            mid_y: 0.5 * (nodes[u].y + nodes[v].y),
                            length_m: len,
                            weight: if gx == 1 { 2.4 } else { 1.6 },
                            base_repair_steps: if layer == Layer::Road && gx == 1 { 3 } else { 2 },
                        });
                        adj[u_loc].push((v_loc, eid));
                        adj[v_loc].push((u_loc, eid));
                    }
                    if gy + 1 < 4 {
                        let v_loc = (gy + 1) * 4 + gx;
                        let v = offset + v_loc;
                        let len = ((nodes[u].x - nodes[v].x).powi(2) + (nodes[u].y - nodes[v].y).powi(2)).sqrt();
                        let kind = match layer {
                            Layer::Road => CompKind::RoadBridge,
                            Layer::Power => CompKind::PowerLine,
                            _ => CompKind::WaterPipe,
                        };
                        let eid = edges.len();
                        edges.push(Edge {
                            id: eid,
                            code: format!("{}{:02}", prefix, eid),
                            layer,
                            kind,
                            u,
                            v,
                            mid_x: 0.5 * (nodes[u].x + nodes[v].x),
                            mid_y: 0.5 * (nodes[u].y + nodes[v].y),
                            length_m: len,
                            weight: if gy == 1 { 2.4 } else { 1.6 },
                            base_repair_steps: if layer == Layer::Road && gy == 1 { 3 } else { 2 },
                        });
                        adj[u_loc].push((v_loc, eid));
                        adj[v_loc].push((u_loc, eid));
                    }
                }
            }
        };

        add_grid_edges(0, Layer::Road, "RE", &mut road_adj);
        add_grid_edges(N_ROAD_NODES, Layer::Power, "PE", &mut power_adj);
        add_grid_edges(N_ROAD_NODES + N_POWER_NODES, Layer::Water, "WE", &mut water_adj);

        // 12 cross-layer facility feeder links (total edges = 24 + 24 + 24 + 12 = 84 >= 80)
        for fi in 0..N_FACILITIES {
            let fn_id = N_ROAD_NODES + N_POWER_NODES + N_WATER_NODES + fi;
            let pn_id = N_ROAD_NODES + fac_power_node[fi];
            let len = ((nodes[fn_id].x - nodes[pn_id].x).powi(2) + (nodes[fn_id].y - nodes[pn_id].y).powi(2)).sqrt();
            let eid = edges.len();
            edges.push(Edge {
                id: eid,
                code: format!("XE{:02}", fi),
                layer: Layer::Facility,
                kind: CompKind::PowerLine,
                u: pn_id,
                v: fn_id,
                mid_x: 0.5 * (nodes[pn_id].x + nodes[fn_id].x),
                mid_y: 0.5 * (nodes[pn_id].y + nodes[fn_id].y),
                length_m: len.max(20.0),
                weight: 2.0,
                base_repair_steps: 2,
            });
        }

        let node_road_loc: Vec<usize> = nodes.iter().map(|n| nearest_road_for_xy(&nodes, n.x, n.y)).collect();
        let edge_road_loc: Vec<usize> = edges.iter().map(|e| nearest_road_for_xy(&nodes, e.mid_x, e.mid_y)).collect();

        let _ = CITY_SIZE_M;
        CityLifeline {
            nodes,
            edges,
            road_adj,
            power_adj,
            water_adj,
            fac_road_node,
            fac_power_node,
            fac_water_node,
            water_plant_power: [5, 15],
            node_road_loc,
            edge_road_loc,
        }
    }
}
