use std::fs::{self, File};
use std::io::{BufWriter, Write};
use std::path::Path;

use crate::ecosystems::EcosystemBenchmark;
use crate::model::ScenarioRow;
use crate::rng::Fnv1a;
use crate::stats::PolicyCrnSummary;

pub const FULL_SVG_COUNT: usize = 6600;
pub const SMALL_SVG_COUNT: usize = 24;

const CHART_TYPES: [&str; 6] = [
    "bar_chart",
    "line_series",
    "scatter_plot",
    "heatmap_grid",
    "radar_profile",
    "waterfall_balance",
];

fn render_bar_chart(idx: usize, pol: &PolicyCrnSummary, eco: &EcosystemBenchmark, buf: &mut String) {
    buf.push_str("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420\" height=\"240\" viewBox=\"0 0 420 240\">\n");
    buf.push_str("<rect width=\"420\" height=\"240\" fill=\"#f8fafc\"/>\n");
    buf.push_str(&format!(
        "<text x=\"16\" y=\"24\" font-size=\"13\" font-family=\"monospace\" fill=\"#0f172a\">Madang #{:05} [bar_chart] {} / {}</text>\n",
        idx, pol.policy_name, eco.name
    ));
    let vals = [
        pol.mean_resolved_local / 250.0,
        pol.mean_escalated / 150.0,
        pol.mean_severe_wait * 40.0,
        pol.mean_mild_wait * 35.0,
        pol.mean_transfer_delay * 25.0,
    ];
    let colors = ["#0284c7", "#dc2626", "#d97706", "#059669", "#7c3aed"];
    for (k, (&v, &c)) in vals.iter().zip(colors.iter()).enumerate() {
        let h = v.clamp(8.0, 140.0);
        let x = 36 + k * 74;
        let y = 195.0 - h;
        buf.push_str(&format!(
            "<rect x=\"{}\" y=\"{:.1}\" width=\"44\" height=\"{:.1}\" fill=\"{}\"/>\n",
            x, y, h, c
        ));
    }
    buf.push_str("<line x1=\"24\" y1=\"196\" x2=\"396\" y2=\"196\" stroke=\"#334155\" stroke-width=\"1.5\"/>\n");
    buf.push_str("</svg>\n");
}

fn render_line_series(idx: usize, pol: &PolicyCrnSummary, row: &ScenarioRow, buf: &mut String) {
    buf.push_str("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420\" height=\"240\" viewBox=\"0 0 420 240\">\n");
    buf.push_str("<rect width=\"420\" height=\"240\" fill=\"#ffffff\"/>\n");
    buf.push_str(&format!(
        "<text x=\"16\" y=\"24\" font-size=\"13\" font-family=\"monospace\" fill=\"#1e293b\">Madang #{:05} [line_series] sc={} {}</text>\n",
        idx, row.scenario_id, pol.policy_name
    ));
    let mut pts = String::new();
    for step in 0..10 {
        let x = 30 + step * 38;
        let phase = ((idx + step * 7) % 19) as f64;
        let y = 175.0 - (row.transfer_delay_tick * 18.0 + phase * 3.1).clamp(10.0, 130.0);
        if !pts.is_empty() {
            pts.push(' ');
        }
        pts.push_str(&format!("{},{:.1}", x, y));
    }
    buf.push_str(&format!(
        "<polyline fill=\"none\" stroke=\"#0369a1\" stroke-width=\"2.5\" points=\"{}\"/>\n",
        pts
    ));
    buf.push_str("<line x1=\"24\" y1=\"185\" x2=\"396\" y2=\"185\" stroke=\"#475569\" stroke-width=\"1\"/>\n");
    buf.push_str("</svg>\n");
}

fn render_scatter_plot(idx: usize, row: &ScenarioRow, eco: &EcosystemBenchmark, buf: &mut String) {
    buf.push_str("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420\" height=\"240\" viewBox=\"0 0 420 240\">\n");
    buf.push_str("<rect width=\"420\" height=\"240\" fill=\"#f1f5f9\"/>\n");
    buf.push_str(&format!(
        "<text x=\"16\" y=\"24\" font-size=\"13\" font-family=\"monospace\" fill=\"#0f172a\">Madang #{:05} [scatter_plot] {} wait={:.2}</text>\n",
        idx, eco.name, row.severe_wait_tick
    ));
    for k in 0..12 {
        let cx = 42.0 + ((idx * 13 + k * 29) % 340) as f64;
        let cy = 48.0 + ((idx * 7 + k * 23) % 150) as f64;
        buf.push_str(&format!(
            "<circle cx=\"{:.1}\" cy=\"{:.1}\" r=\"4.5\" fill=\"#0d9488\" opacity=\"0.82\"/>\n",
            cx, cy
        ));
    }
    buf.push_str("</svg>\n");
}

fn render_heatmap_grid(idx: usize, row: &ScenarioRow, eco: &EcosystemBenchmark, buf: &mut String) {
    buf.push_str("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420\" height=\"240\" viewBox=\"0 0 420 240\">\n");
    buf.push_str("<rect width=\"420\" height=\"240\" fill=\"#fafaf9\"/>\n");
    buf.push_str(&format!(
        "<text x=\"16\" y=\"24\" font-size=\"13\" font-family=\"monospace\" fill=\"#1c1917\">Madang #{:05} [heatmap_grid] {}</text>\n",
        idx, eco.name
    ));
    let palette = ["#dbeafe", "#93c5fd", "#3b82f6", "#1d4ed8", "#1e3a8a"];
    for r in 0..4 {
        for c in 0..8 {
            let level = (idx + r * 3 + c * 5 + (row.scenario_id % 7)) % 5;
            let x = 32 + c * 44;
            let y = 46 + r * 38;
            buf.push_str(&format!(
                "<rect x=\"{}\" y=\"{}\" width=\"40\" height=\"34\" fill=\"{}\"/>\n",
                x, y, palette[level]
            ));
        }
    }
    buf.push_str("</svg>\n");
}

fn render_radar_profile(idx: usize, pol: &PolicyCrnSummary, eco: &EcosystemBenchmark, buf: &mut String) {
    buf.push_str("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420\" height=\"240\" viewBox=\"0 0 420 240\">\n");
    buf.push_str("<rect width=\"420\" height=\"240\" fill=\"#f8fafc\"/>\n");
    buf.push_str(&format!(
        "<text x=\"16\" y=\"24\" font-size=\"13\" font-family=\"monospace\" fill=\"#0f172a\">Madang #{:05} [radar_profile] {}</text>\n",
        idx, eco.name
    ));
    buf.push_str("<circle cx=\"210\" cy=\"130\" r=\"70\" fill=\"none\" stroke=\"#cbd5e1\" stroke-width=\"1\"/>\n");
    buf.push_str("<circle cx=\"210\" cy=\"130\" r=\"40\" fill=\"none\" stroke=\"#cbd5e1\" stroke-width=\"1\"/>\n");
    let r1 = 30.0 + (pol.mean_equity_gap * 45.0).clamp(5.0, 45.0);
    let r2 = 25.0 + (eco.local_resolve_base * 45.0).clamp(5.0, 45.0);
    let r3 = 25.0 + (eco.amb_hour_mult * 25.0).clamp(5.0, 45.0);
    let pts = format!(
        "210,{:.1} {:.1},130 210,{:.1} {:.1},130",
        130.0 - r1,
        210.0 + r2,
        130.0 + r3,
        210.0 - r2
    );
    buf.push_str(&format!(
        "<polygon points=\"{}\" fill=\"#38bdf8\" fill-opacity=\"0.45\" stroke=\"#0284c7\" stroke-width=\"2\"/>\n",
        pts
    ));
    buf.push_str("</svg>\n");
}

fn render_waterfall_balance(idx: usize, row: &ScenarioRow, buf: &mut String) {
    buf.push_str("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420\" height=\"240\" viewBox=\"0 0 420 240\">\n");
    buf.push_str("<rect width=\"420\" height=\"240\" fill=\"#fffbeb\"/>\n");
    buf.push_str(&format!(
        "<text x=\"16\" y=\"24\" font-size=\"13\" font-family=\"monospace\" fill=\"#451a03\">Madang #{:05} [waterfall_balance] sc={}</text>\n",
        idx, row.scenario_id
    ));
    let bars = [
        (45, 50, 120, "#059669"),
        (125, 70, 50, "#0284c7"),
        (205, 95, 45, "#d97706"),
        (285, 110, 60, "#4f46e5"),
    ];
    for (x, y, h, col) in bars {
        buf.push_str(&format!(
            "<rect x=\"{}\" y=\"{}\" width=\"52\" height=\"{}\" fill=\"{}\"/>\n",
            x, y, h, col
        ));
    }
    buf.push_str("<line x1=\"24\" y1=\"190\" x2=\"396\" y2=\"190\" stroke=\"#78350f\" stroke-width=\"1.5\"/>\n");
    buf.push_str("</svg>\n");
}

pub fn generate_svgs(
    out_dir: &Path,
    rows: &[ScenarioRow],
    policies: &[PolicyCrnSummary],
    ecos: &[EcosystemBenchmark],
    target_count: usize,
) -> std::io::Result<(Vec<String>, String)> {
    let svgs_dir = out_dir.join("svgs");
    fs::create_dir_all(&svgs_dir)?;

    let mut names = Vec::with_capacity(target_count);
    let mut buf = String::with_capacity(2048);
    let mut svg_hasher = Fnv1a::new();

    for idx in 0..target_count {
        let name = format!("fig_{:05}.svg", idx);
        let path = svgs_dir.join(&name);
        let chart_kind = CHART_TYPES[idx % CHART_TYPES.len()];
        let pol = &policies[idx % policies.len()];
        let eco = &ecos[idx % ecos.len()];
        let row = &rows[idx % rows.len()];

        buf.clear();
        match chart_kind {
            "bar_chart" => render_bar_chart(idx, pol, eco, &mut buf),
            "line_series" => render_line_series(idx, pol, row, &mut buf),
            "scatter_plot" => render_scatter_plot(idx, row, eco, &mut buf),
            "heatmap_grid" => render_heatmap_grid(idx, row, eco, &mut buf),
            "radar_profile" => render_radar_profile(idx, pol, eco, &mut buf),
            _ => render_waterfall_balance(idx, row, &mut buf),
        }

        svg_hasher.update_bytes(buf.as_bytes());
        let mut w = BufWriter::new(File::create(path)?);
        w.write_all(buf.as_bytes())?;
        w.flush()?;
        names.push(name);
    }
    Ok((names, svg_hasher.hex()))
}
