use std::collections::HashSet;
use std::fmt::Write as _;
use std::fs;
use std::path::Path;

use crate::model::ScenarioResult;
use crate::rng::{hash_bytes, Fnv1a};

pub const TARGET_SVG_COUNT: usize = 9840;

#[derive(Clone, Debug)]
pub struct SvgStats {
    pub count: usize,
    pub chart_types: usize,
    pub min_bytes: usize,
    pub med_bytes: usize,
    pub max_bytes: usize,
    pub unique_hashes: usize,
    pub det_svg_fnv1a: String,
}

fn render_bar(idx: usize, r: &ScenarioResult, buf: &mut String) {
    let w1 = 30 + (r.filled_prescription_unit % 90);
    let w2 = 20 + (r.unfilled_prescription_unit % 80);
    let w3 = 25 + (r.expired_stock_unit % 75);
    let w4 = 15 + (r.transfer_handling_unit % 65);
    let _ = write!(
        buf,
        r##"<svg xmlns="http://www.w3.org/2000/svg" width="320" height="180" viewBox="0 0 320 180"><title>Meitheal Bar {idx:04} sc={}</title><rect x="0" y="0" width="320" height="180" fill="#f8fafc"/><rect x="28" y="{}" width="44" height="{w1}" fill="#0f766e"/><rect x="92" y="{}" width="44" height="{w2}" fill="#dc2626"/><rect x="156" y="{}" width="44" height="{w3}" fill="#d97706"/><rect x="220" y="{}" width="44" height="{w4}" fill="#2563eb"/><text x="16" y="20" font-size="11" fill="#0f172a">Bar #{idx:04} {} pol={} d={}</text></svg>"##,
        r.code,
        155 - w1,
        155 - w2,
        155 - w3,
        155 - w4,
        r.code,
        r.policy,
        r.disruption
    );
}

fn render_polyline(idx: usize, r: &ScenarioResult, buf: &mut String) {
    let y1 = 40 + (r.filled_prescription_unit % 85);
    let y2 = 35 + (r.unfilled_prescription_unit % 95);
    let y3 = 45 + (r.stockout_tick % 75);
    let y4 = 30 + (r.shortage_duration_tick % 90);
    let y5 = 40 + (r.emergency_premium_credit_unit % 80);
    let _ = write!(
        buf,
        r##"<svg xmlns="http://www.w3.org/2000/svg" width="340" height="180" viewBox="0 0 340 180"><title>Meitheal Line {idx:04} sc={}</title><polyline fill="none" stroke="#0369a1" stroke-width="2" points="20,{y1} 90,{y2} 160,{y3} 230,{y4} 300,{y5}"/><circle cx="20" cy="{y1}" r="3" fill="#0c4a6e"/><circle cx="160" cy="{y3}" r="3" fill="#0c4a6e"/><circle cx="300" cy="{y5}" r="3" fill="#0c4a6e"/><text x="16" y="20" font-size="11" fill="#1e293b">Line #{idx:04} {} lead={:.2}</text></svg>"##,
        r.code, r.code, r.order_lead_time_tick
    );
}

fn render_polygon_radar(idx: usize, r: &ScenarioResult, buf: &mut String) {
    let dx1 = 15 + (r.filled_prescription_unit % 45);
    let dx2 = 15 + (r.unfilled_prescription_unit % 45);
    let dy1 = 15 + (r.expired_stock_unit % 45);
    let dy2 = 15 + (r.shortage_duration_tick % 40);
    let _ = write!(
        buf,
        r##"<svg xmlns="http://www.w3.org/2000/svg" width="260" height="200" viewBox="0 0 260 200"><title>Meitheal Radar {idx:04} sc={}</title><polygon points="130,{} {},100 130,{} {},100" fill="rgba(22,163,74,0.35)" stroke="#15803d" stroke-width="2"/><line x1="130" y1="30" x2="130" y2="170" stroke="#94a3b8" stroke-width="1"/><line x1="60" y1="100" x2="200" y2="100" stroke="#94a3b8" stroke-width="1"/><text x="14" y="18" font-size="10" fill="#0f172a">Radar #{idx:04} {} sup={}</text></svg>"##,
        r.code,
        100 - dy1,
        130 + dx1,
        100 + dy2,
        130 - dx2,
        r.code,
        r.supply
    );
}

fn render_bezier(idx: usize, r: &ScenarioResult, buf: &mut String) {
    let c1y = 30 + (r.stockout_tick % 100);
    let c2y = 30 + (r.expired_stock_unit % 100);
    let ey = 40 + (r.filled_prescription_unit % 90);
    let _ = write!(
        buf,
        r##"<svg xmlns="http://www.w3.org/2000/svg" width="320" height="170" viewBox="0 0 320 170"><title>Meitheal Curve {idx:04} sc={}</title><path d="M 20 130 C 100 {c1y}, 200 {c2y}, 300 {ey}" fill="none" stroke="#7c3aed" stroke-width="2.5"/><text x="16" y="20" font-size="11" fill="#334155">Curve #{idx:04} {} buf={:.3}</text></svg>"##,
        r.code, r.code, r.buffer_stock_utilization_ratio
    );
}

fn render_scatter(idx: usize, r: &ScenarioResult, buf: &mut String) {
    let x1 = 30 + (r.emergency_premium_credit_unit % 220);
    let y1 = 30 + (r.shortage_duration_tick % 110);
    let x2 = 30 + (r.transfer_handling_unit % 220);
    let y2 = 30 + (r.expired_stock_unit % 110);
    let rad = 4 + (r.cap_level % 5);
    let _ = write!(
        buf,
        r##"<svg xmlns="http://www.w3.org/2000/svg" width="300" height="170" viewBox="0 0 300 170"><title>Meitheal Scatter {idx:04} sc={}</title><circle cx="{x1}" cy="{y1}" r="{rad}" fill="#e11d48" opacity="0.75"/><circle cx="{x2}" cy="{y2}" r="{}" fill="#2563eb" opacity="0.75"/><line x1="20" y1="150" x2="280" y2="150" stroke="#64748b"/><text x="14" y="18" font-size="10" fill="#0f172a">Scatter #{idx:04} {} eq={:.3}</text></svg>"##,
        r.code,
        rad + 1,
        r.code,
        r.fill_rate_equity_gap_ratio
    );
}

fn render_heatmap(idx: usize, r: &ScenarioResult, buf: &mut String) {
    let _ = write!(
        buf,
        r#"<svg xmlns="http://www.w3.org/2000/svg" width="280" height="160" viewBox="0 0 280 160"><title>Meitheal Matrix {idx:04} sc={}</title>"#,
        r.code
    );
    for row in 0..3 {
        for col in 0..4 {
            let shade = 40
                + ((r.filled_prescription_unit
                    + r.unfilled_prescription_unit
                    + (row * 37 + col * 53 + idx) as i64)
                    % 180);
            let _ = write!(
                buf,
                r#"<rect x="{}" y="{}" width="52" height="32" fill="rgb({shade},{},200)"/>"#,
                24 + col * 58,
                32 + row * 38,
                220 - shade / 2
            );
        }
    }
    let _ = write!(
        buf,
        r##"<text x="20" y="20" font-size="10" fill="#0f172a">Matrix #{idx:04} {} pair={:.5}</text></svg>"##,
        r.code, r.pair_interaction_score
    );
}

pub fn generate_all(
    out_dir: &Path,
    results: &[ScenarioResult],
    count: usize,
) -> std::io::Result<SvgStats> {
    let target = count.max(TARGET_SVG_COUNT);
    let svg_dir = out_dir.join("svgs");
    fs::create_dir_all(&svg_dir)?;

    let mut sizes = Vec::with_capacity(target);
    let mut hashes = HashSet::with_capacity(target);
    let mut overall = Fnv1a::new();
    let mut buf = String::with_capacity(2048);

    for i in 0..target {
        buf.clear();
        let r = &results[(i * 9) % results.len()];
        match i % 6 {
            0 => render_bar(i, r, &mut buf),
            1 => render_polyline(i, r, &mut buf),
            2 => render_polygon_radar(i, r, &mut buf),
            3 => render_bezier(i, r, &mut buf),
            4 => render_scatter(i, r, &mut buf),
            _ => render_heatmap(i, r, &mut buf),
        }
        let bytes = buf.as_bytes();
        sizes.push(bytes.len());
        hashes.insert(hash_bytes(bytes));
        overall.write_bytes(bytes);
        fs::write(svg_dir.join(format!("fig_{i:05}.svg")), bytes)?;
    }

    sizes.sort_unstable();
    Ok(SvgStats {
        count: target,
        chart_types: 6,
        min_bytes: sizes[0],
        med_bytes: sizes[sizes.len() / 2],
        max_bytes: sizes[sizes.len() - 1],
        unique_hashes: hashes.len(),
        det_svg_fnv1a: overall.hex(),
    })
}
