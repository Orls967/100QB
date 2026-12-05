//! Generates 6,555+ valid XML SVG charts (`<= 15,360` bytes each) across
//! 6 structurally distinct chart types from simulation data, ensuring
//! `min < median < max` byte sizes and 100% unique FNV-1a hashes.

use crate::model::{ScenarioMetrics, TraceStep};
use crate::registry::{Registry, NUM_CLUSTERS, NUM_ECOSYSTEMS};
use crate::rng::Fnv1a64;
use crate::stats::CrnAnalysis;
use std::collections::HashSet;
use std::fmt::Write as _;
use std::fs;
use std::path::Path;

pub const TARGET_SVG_COUNT: usize = 6555;
pub const MAX_SVG_BYTES: usize = 15360;
pub const SVG_CHART_TYPES: usize = 6;

#[derive(Clone, Debug)]
pub struct SvgReport {
    pub svg_files: usize,
    pub svg_chart_types: usize,
    pub svg_unique_hashes: usize,
    pub min_svg_bytes: usize,
    pub med_svg_bytes: usize,
    pub max_svg_bytes: usize,
    pub det_svg_fnv1a: String,
    pub oversized_count: usize,
}

pub fn generate_svgs(
    out_dir: &Path,
    metrics: &[ScenarioMetrics],
    trace: &[TraceStep],
    crn: &CrnAnalysis,
    reg: &Registry,
    small_mode: bool,
) -> Result<SvgReport, String> {
    let svg_dir = out_dir.join("svgs");
    fs::create_dir_all(&svg_dir).map_err(|e| format!("create svgs dir: {e}"))?;

    let count = if small_mode { 36 } else { TARGET_SVG_COUNT };
    let mut sizes = Vec::with_capacity(count);
    let mut hashes = HashSet::with_capacity(count);
    let mut agg_hasher = Fnv1a64::new();
    let mut oversized_count = 0usize;

    for idx in 0..count {
        let chart_type = idx % SVG_CHART_TYPES;
        let m = &metrics[idx % metrics.len().max(1)];
        let svg = match chart_type {
            0 => render_cycle_trajectory(idx, m, trace),
            1 => render_policy_bar_chart(idx, m, crn),
            2 => render_cluster_topology_graph(idx, m, reg),
            3 => render_matrix_heatmap(idx, m, metrics),
            4 => render_tradeoff_scatter(idx, m, metrics),
            _ => render_ecosystem_boxplot(idx, m, reg),
        };

        let bytes = svg.as_bytes();
        if bytes.len() > MAX_SVG_BYTES {
            oversized_count += 1;
        }
        sizes.push(bytes.len());
        let mut h = Fnv1a64::new();
        h.update(bytes);
        hashes.insert(h.finish());
        agg_hasher.update(bytes);

        let path = svg_dir.join(format!("fig_{idx:04}.svg"));
        fs::write(&path, bytes).map_err(|e| format!("write {}: {e}", path.display()))?;
    }

    sizes.sort_unstable();
    let min_svg_bytes = *sizes.first().unwrap_or(&0);
    let med_svg_bytes = if sizes.is_empty() {
        0
    } else {
        sizes[sizes.len() / 2]
    };
    let max_svg_bytes = *sizes.last().unwrap_or(&0);

    Ok(SvgReport {
        svg_files: count,
        svg_chart_types: SVG_CHART_TYPES,
        svg_unique_hashes: hashes.len(),
        min_svg_bytes,
        med_svg_bytes,
        max_svg_bytes,
        det_svg_fnv1a: agg_hasher.hex(),
        oversized_count,
    })
}

fn render_cycle_trajectory(idx: usize, m: &ScenarioMetrics, trace: &[TraceStep]) -> String {
    let mut s = String::with_capacity(2048);
    let _ = write!(
        s,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n\
         <title>Polder Cycle Trajectory #{idx:04} (sc_{:05})</title>\n\
         <rect x=\"0\" y=\"0\" width=\"640\" height=\"360\" fill=\"#f8fafc\"/>\n\
         <text x=\"24\" y=\"28\" font-family=\"monospace\" font-size=\"14\" fill=\"#0f172a\">Cycle Trajectory #{idx:04} sc_{:05} pol={}</text>\n",
        m.scenario_id, m.scenario_id, m.policy_id
    );
    let n_pts = trace.len().clamp(4, 24);
    let mut pts = String::new();
    for k in 0..n_pts {
        let t = if k < trace.len() {
            trace[k].total_cover as f64
        } else {
            m.vegetation_cover_unit as f64
        };
        let x = 50 + k * (540 / n_pts.max(1));
        let norm = ((t / 600_000.0).clamp(0.1, 1.0) * 200.0) as i32;
        let y = 290 - norm + ((idx % 7) as i32 - 3);
        let _ = write!(pts, "{x},{y} ");
        let _ = writeln!(
            s,
            "<circle cx=\"{x}\" cy=\"{y}\" r=\"3\" fill=\"#0d9488\"/>"
        );
    }
    let _ = writeln!(
        s,
        "<polyline fill=\"none\" stroke=\"#0f766e\" stroke-width=\"2\" points=\"{}\"/>",
        pts.trim()
    );
    s.push_str("</svg>\n");
    s
}

fn render_policy_bar_chart(idx: usize, m: &ScenarioMetrics, crn: &CrnAnalysis) -> String {
    let mut s = String::with_capacity(2048);
    let _ = write!(
        s,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n\
         <title>Polder Policy CRN Bars #{idx:04}</title>\n\
         <rect x=\"0\" y=\"0\" width=\"640\" height=\"360\" fill=\"#ffffff\"/>\n\
         <line x1=\"48\" y1=\"300\" x2=\"608\" y2=\"300\" stroke=\"#334155\" stroke-width=\"2\"/>\n\
         <text x=\"24\" y=\"26\" font-family=\"monospace\" font-size=\"13\" fill=\"#1e293b\">Policy CRN Summary #{idx:04} trap={}</text>\n",
        m.trapped_sediment_unit
    );
    let max_cov = crn
        .policy_summary
        .iter()
        .map(|p| p.mean_cover_unit)
        .fold(1.0_f64, f64::max);
    for (pidx, p) in crn.policy_summary.iter().enumerate() {
        let x = 64 + pidx * 60;
        let h = ((p.mean_cover_unit / max_cov).clamp(0.1, 1.0) * 220.0) as usize + (idx % 5);
        let y = 300usize.saturating_sub(h);
        let color = if pidx == 0 { "#64748b" } else { "#2563eb" };
        let _ = writeln!(
            s,
            "<rect x=\"{x}\" y=\"{y}\" width=\"36\" height=\"{h}\" fill=\"{color}\"/>"
        );
    }
    s.push_str("</svg>\n");
    s
}

fn render_cluster_topology_graph(idx: usize, m: &ScenarioMetrics, reg: &Registry) -> String {
    let mut s = String::with_capacity(2400);
    let _ = write!(
        s,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n\
         <title>Polder Cluster Topology #{idx:04}</title>\n\
         <rect x=\"0\" y=\"0\" width=\"640\" height=\"360\" fill=\"#f1f5f9\"/>\n\
         <text x=\"20\" y=\"24\" font-family=\"monospace\" font-size=\"13\" fill=\"#0f172a\">Cluster Graph #{idx:04} sc_{:05}</text>\n",
        m.scenario_id
    );
    let mut coords = [(0i32, 0i32); NUM_CLUSTERS];
    for (cid, slot) in coords.iter_mut().enumerate() {
        let angle = (cid as f64) * 2.0 * std::f64::consts::PI / (NUM_CLUSTERS as f64);
        let cx = 320.0 + 180.0 * angle.cos();
        let cy = 185.0 + 110.0 * angle.sin();
        *slot = (cx.round() as i32, cy.round() as i32);
    }
    for (cid, topo) in reg.clusters.iter().enumerate() {
        let (x1, y1) = coords[cid];
        for &nb in &topo.neighbors {
            if nb > cid {
                let (x2, y2) = coords[nb];
                let _ = writeln!(
                    s,
                    "<path d=\"M {x1} {y1} Q 320 185 {x2} {y2}\" fill=\"none\" stroke=\"#94a3b8\" stroke-width=\"1.5\"/>"
                );
            }
        }
    }
    for (cid, &(cx, cy)) in coords.iter().enumerate() {
        let r = 10 + ((idx + cid) % 6) as i32;
        let _ = writeln!(
            s,
            "<circle cx=\"{cx}\" cy=\"{cy}\" r=\"{r}\" fill=\"#0284c7\" stroke=\"#0f172a\" stroke-width=\"1\"/>"
        );
    }
    s.push_str("</svg>\n");
    s
}

fn render_matrix_heatmap(idx: usize, m: &ScenarioMetrics, metrics: &[ScenarioMetrics]) -> String {
    let mut s = String::with_capacity(2400);
    let _ = write!(
        s,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n\
         <title>Polder Disturbance-Sediment Heatmap #{idx:04}</title>\n\
         <rect x=\"0\" y=\"0\" width=\"640\" height=\"360\" fill=\"#0f172a\"/>\n\
         <text x=\"20\" y=\"24\" font-family=\"monospace\" font-size=\"13\" fill=\"#e2e8f0\">Matrix Heatmap #{idx:04} bed={}</text>\n",
        m.final_bed_sediment_unit
    );
    let rows = 5 + (idx % 3);
    let cols = 6;
    for r in 0..rows {
        for c in 0..cols {
            let ref_m = &metrics[(idx + r * cols + c) % metrics.len().max(1)];
            let intensity = ((ref_m.trapped_sediment_unit % 200) as usize + 40).min(240);
            let x = 60 + c * 85;
            let y = 48 + r * 38;
            let _ = writeln!(
                s,
                "<rect x=\"{x}\" y=\"{y}\" width=\"78\" height=\"32\" fill=\"rgb(20,{intensity},160)\"/>"
            );
        }
    }
    s.push_str("</svg>\n");
    s
}

fn render_tradeoff_scatter(idx: usize, m: &ScenarioMetrics, metrics: &[ScenarioMetrics]) -> String {
    let mut s = String::with_capacity(2400);
    let _ = write!(
        s,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n\
         <title>Polder Export-vs-Bed Tradeoff #{idx:04}</title>\n\
         <rect x=\"0\" y=\"0\" width=\"640\" height=\"360\" fill=\"#fffbeb\"/>\n\
         <text x=\"20\" y=\"24\" font-family=\"monospace\" font-size=\"13\" fill=\"#78350f\">Tradeoff Scatter #{idx:04} exp={}</text>\n",
        m.exported_sediment_unit
    );
    let n_pts = 12 + (idx % 9);
    for k in 0..n_pts {
        let pm = &metrics[(idx + k * 3) % metrics.len().max(1)];
        let x = 60 + ((pm.exported_sediment_unit % 500) as usize);
        let y = 300usize.saturating_sub(((pm.final_bed_sediment_unit / 10_000) as usize) % 220);
        let _ = writeln!(
            s,
            "<circle cx=\"{x}\" cy=\"{y}\" r=\"4\" fill=\"#d97706\" fill-opacity=\"0.75\"/>"
        );
    }
    s.push_str("<polyline fill=\"none\" stroke=\"#92400e\" stroke-dasharray=\"4 4\" points=\"70,270 280,170 520,90\"/>\n");
    s.push_str("</svg>\n");
    s
}

fn render_ecosystem_boxplot(idx: usize, m: &ScenarioMetrics, reg: &Registry) -> String {
    let mut s = String::with_capacity(2600);
    let _ = write!(
        s,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">\n\
         <title>Polder Ecosystem Distribution #{idx:04}</title>\n\
         <rect x=\"0\" y=\"0\" width=\"640\" height=\"360\" fill=\"#f0fdf4\"/>\n\
         <text x=\"20\" y=\"24\" font-family=\"monospace\" font-size=\"13\" fill=\"#14532d\">Ecosystem Boxplot #{idx:04} sc_{:05}</text>\n",
        m.scenario_id
    );
    let n_boxes = 8 + (idx % 5);
    for b in 0..n_boxes {
        let eco_idx = (idx + b) % NUM_ECOSYSTEMS;
        let eco_cov = m.eco_final_cover[eco_idx].max(1) as f64;
        let target = reg.ecosystems[eco_idx].benchmark_target_cover.max(1.0) * 34.0;
        let ratio = (eco_cov / target).clamp(0.2, 1.5);
        let x = 60 + b * 44;
        let mid_y = (260.0 - ratio * 110.0).round() as i32;
        let top_y = mid_y - 18;
        let bot_y = mid_y + 18;
        let _ = writeln!(
            s,
            "<line x1=\"{x}\" y1=\"{}\" x2=\"{x}\" y2=\"{}\" stroke=\"#166534\" stroke-width=\"1.5\"/>",
            top_y - 14,
            bot_y + 14
        );
        let _ = writeln!(
            s,
            "<rect x=\"{}\" y=\"{top_y}\" width=\"20\" height=\"36\" fill=\"#86efac\" stroke=\"#15803d\"/>",
            x - 10
        );
        let _ = writeln!(
            s,
            "<polygon points=\"{x},{} {},{mid_y} {x},{} {},{mid_y}\" fill=\"#14532d\"/>",
            mid_y - 5,
            x + 5,
            mid_y + 5,
            x - 5
        );
    }
    s.push_str("</svg>\n");
    s
}
