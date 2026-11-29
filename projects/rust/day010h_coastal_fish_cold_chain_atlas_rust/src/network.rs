//! Teluk Nirmala coastal cold-chain network: 4 landings, 3 cold hubs, 16 markets, 4 districts.

use std::cmp::Ordering;
use std::collections::BinaryHeap;

use crate::config::{N_HUBS, N_LANDINGS, N_MARKETS, N_NODES};

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum NodeKind {
    Landing,
    ColdHub,
    Market,
}

#[allow(dead_code)]
#[derive(Clone)]
pub struct NetNode {
    pub id: usize,
    pub code: String,
    pub kind: NodeKind,
    pub district: usize,
    pub x: f64,
    pub y: f64,
    pub demand_weight: f64,
}

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum LinkKind {
    SeaCorridor,
    RoadArterial,
    RoadLocal,
}

#[derive(Clone)]
pub struct NetEdge {
    pub id: usize,
    pub code: String,
    pub kind: LinkKind,
    pub u: usize,
    pub v: usize,
    pub travel_hr: f64,
    pub cap_kg_hr: f64,
}

#[derive(Clone, Copy, PartialEq)]
struct State {
    cost: f64,
    node: usize,
}

impl Eq for State {}
impl Ord for State {
    fn cmp(&self, other: &Self) -> Ordering {
        other.cost.partial_cmp(&self.cost).unwrap_or(Ordering::Equal)
    }
}
impl PartialOrd for State {
    fn partial_cmp(&self, other: &Self) -> Option<Ordering> {
        Some(self.cmp(other))
    }
}

pub struct TelukNetwork {
    pub nodes: Vec<NetNode>,
    pub edges: Vec<NetEdge>,
    pub adj: Vec<Vec<(usize, usize)>>, // node -> Vec<(neighbor, edge_id)>
}

impl TelukNetwork {
    pub fn build() -> Self {
        let mut nodes = Vec::with_capacity(N_NODES);
        let mut edges = Vec::with_capacity(38);

        // 4 Landing sites (0..3), one per district along the coast
        let landings: [(&str, usize, f64, f64); N_LANDINGS] = [
            ("L0_TelukBarat", 0, 220.0, 420.0),
            ("L1_TanjungUtara", 1, 340.0, 1980.0),
            ("L2_PelabuhanTimur", 2, 2080.0, 1820.0),
            ("L3_PesisirSelatan", 3, 1960.0, 320.0),
        ];
        for (i, &(code, d, x, y)) in landings.iter().enumerate() {
            nodes.push(NetNode {
                id: i,
                code: code.to_string(),
                kind: NodeKind::Landing,
                district: d,
                x,
                y,
                demand_weight: 0.0,
            });
        }

        // 3 Cold Hubs (4..6)
        let hubs: [(&str, usize, f64, f64); N_HUBS] = [
            ("H0_HubBarat", 0, 720.0, 960.0),
            ("H1_HubUtara", 1, 1080.0, 1580.0),
            ("H2_HubTimur", 2, 1680.0, 980.0),
        ];
        for (i, &(code, d, x, y)) in hubs.iter().enumerate() {
            nodes.push(NetNode {
                id: N_LANDINGS + i,
                code: code.to_string(),
                kind: NodeKind::ColdHub,
                district: d,
                x,
                y,
                demand_weight: 0.0,
            });
        }

        // 16 Markets (7..22), 4 per district
        let m_coords: [(usize, f64, f64, f64); N_MARKETS] = [
            // D0
            (0, 460.0, 560.0, 1.0),
            (0, 860.0, 480.0, 1.1),
            (0, 540.0, 980.0, 1.2),
            (0, 980.0, 880.0, 1.3),
            // D1
            (1, 520.0, 1480.0, 1.0),
            (1, 920.0, 1440.0, 1.2),
            (1, 480.0, 1960.0, 0.9),
            (1, 980.0, 1980.0, 1.1),
            // D2
            (2, 1480.0, 1520.0, 1.3),
            (2, 1980.0, 1540.0, 1.2),
            (2, 1520.0, 2020.0, 1.0),
            (2, 2040.0, 2040.0, 0.9),
            // D3
            (3, 1460.0, 520.0, 1.1),
            (3, 1940.0, 560.0, 1.0),
            (3, 1480.0, 960.0, 1.2),
            (3, 2020.0, 940.0, 0.9),
        ];
        for (i, &(d, x, y, w)) in m_coords.iter().enumerate() {
            nodes.push(NetNode {
                id: N_LANDINGS + N_HUBS + i,
                code: format!("M{:02}", i),
                kind: NodeKind::Market,
                district: d,
                x,
                y,
                demand_weight: w,
            });
        }

        let mut adj = vec![Vec::new(); N_NODES];
        let mut add_edge = |u: usize, v: usize, kind: LinkKind, cap: f64, speed_m_hr: f64| {
            let eid = edges.len();
            let dist = ((nodes[u].x - nodes[v].x).powi(2) + (nodes[u].y - nodes[v].y).powi(2)).sqrt();
            let travel_hr = (dist / speed_m_hr).max(0.25);
            let pfx = match kind {
                LinkKind::SeaCorridor => "SE",
                LinkKind::RoadArterial => "RA",
                LinkKind::RoadLocal => "RL",
            };
            edges.push(NetEdge {
                id: eid,
                code: format!("{pfx}{eid:02}"),
                kind,
                u,
                v,
                travel_hr,
                cap_kg_hr: cap,
            });
            adj[u].push((v, eid));
            adj[v].push((u, eid));
        };

        // Landing -> Hub links (0..5)
        add_edge(0, 4, LinkKind::RoadArterial, 900.0, 950.0);
        add_edge(1, 5, LinkKind::RoadArterial, 900.0, 950.0);
        add_edge(2, 6, LinkKind::RoadArterial, 900.0, 950.0);
        add_edge(3, 6, LinkKind::SeaCorridor, 850.0, 800.0);
        add_edge(0, 5, LinkKind::SeaCorridor, 700.0, 750.0);
        add_edge(3, 4, LinkKind::RoadArterial, 750.0, 900.0);

        // Hub <-> Hub backbone (6..8)
        add_edge(4, 5, LinkKind::RoadArterial, 1100.0, 1000.0);
        add_edge(5, 6, LinkKind::RoadArterial, 1100.0, 1000.0);
        add_edge(4, 6, LinkKind::RoadArterial, 1050.0, 1000.0);

        // Hub -> Markets (9..24), edge 10 is a critical corridor that W5/W7 can block!
        let hub_for_m = [
            4, 4, 4, 4, // D0 -> H0
            5, 5, 5, 5, // D1 -> H1
            6, 6, 6, 6, // D2 -> H2
            6, 6, 6, 4, // D3 -> H2 / H0
        ];
        for (mi, &h) in hub_for_m.iter().enumerate() {
            add_edge(h, N_LANDINGS + N_HUBS + mi, LinkKind::RoadLocal, 420.0, 850.0);
        }

        // Cross-market local connectors (25..34) so blocked edge 10 can detour unless isolated
        add_edge(7, 8, LinkKind::RoadLocal, 320.0, 750.0);
        add_edge(9, 10, LinkKind::RoadLocal, 320.0, 750.0);
        add_edge(11, 12, LinkKind::RoadLocal, 320.0, 750.0);
        add_edge(13, 14, LinkKind::RoadLocal, 320.0, 750.0);
        add_edge(15, 16, LinkKind::RoadLocal, 320.0, 750.0);
        add_edge(17, 18, LinkKind::RoadLocal, 320.0, 750.0);
        add_edge(19, 20, LinkKind::RoadLocal, 320.0, 750.0);
        add_edge(21, 22, LinkKind::RoadLocal, 320.0, 750.0);
        add_edge(10, 12, LinkKind::RoadLocal, 300.0, 700.0);
        add_edge(16, 21, LinkKind::RoadLocal, 300.0, 700.0);

        TelukNetwork { nodes, edges, adj }
    }

    /// Computes shortest travel time (hours) and bottleneck capacity (kg/hr) from `src` to every node.
    pub fn shortest_paths(&self, src: usize, blocked_edge: Option<usize>) -> ([f64; N_NODES], [f64; N_NODES]) {
        let mut dist = [f64::INFINITY; N_NODES];
        let mut cap = [0.0f64; N_NODES];
        dist[src] = 0.0;
        cap[src] = 1e9;
        let mut heap = BinaryHeap::new();
        heap.push(State { cost: 0.0, node: src });

        while let Some(State { cost, node }) = heap.pop() {
            if cost > dist[node] {
                continue;
            }
            for &(nxt, eid) in &self.adj[node] {
                if blocked_edge == Some(eid) {
                    continue;
                }
                let e = &self.edges[eid];
                let nc = cost + e.travel_hr;
                if nc < dist[nxt] {
                    dist[nxt] = nc;
                    cap[nxt] = cap[node].min(e.cap_kg_hr);
                    heap.push(State { cost: nc, node: nxt });
                }
            }
        }
        (dist, cap)
    }
}
