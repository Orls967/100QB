//! Generator 6.600 SVG valid XML (<= 15.360 B, 6 jenis struktur berbeda, hash unik)
//! dari data simulasi S30.

use std::collections::HashSet;
use std::fs::{self, File};
use std::io::Write;
use std::path::Path;

use crate::ecosystems::ECOSYSTEMS;
use crate::model::ScenarioResult;
use crate::rng::fnv1a_64;

pub const TARGET_SVG_COUNT: usize = 6600;
pub const SVG_CHART_TYPES: usize = 6;

#[derive(Clone, Debug)]
pub struct SvgStats {
    pub svg_count: usize,
    pub chart_types: usize,
    pub min_bytes: usize,
    pub median_bytes: usize,
    pub max_bytes: usize,
    pub unique_hashes: usize,
    pub det_svg_fnv1a: String,
}

fn render_svg_chart(idx: usize, r: &ScenarioResult) -> String {
    let chart_type = idx % SVG_CHART_TYPES;
    let eco = &ECOSYSTEMS[idx % ECOSYSTEMS.len()];
    let w = 420 + (idx % 7) * 10;
    let h = 240 + (idx % 5) * 12;

    match chart_type {
        0 => {
            // Jenis 0: bar chart penempatan vs pekerjaan vs kedaluwarsa
            let b1 = ((r.placed_household_unit % 140) + 20) as usize;
            let b2 = ((r.employed_household_unit % 130) + 18) as usize;
            let b3 = ((r.expired_job_place_unit % 100) + 14) as usize;
            let b4 = ((r.withdrawn_household_unit % 90) + 12) as usize;
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#f8fafc\"/>\
                 <text x=\"16\" y=\"24\" font-size=\"13\" fill=\"#0f172a\">Xenia Bar #{idx} {} ({})</text>\
                 <rect x=\"30\" y=\"{}\" width=\"55\" height=\"{b1}\" fill=\"#2563eb\"/>\
                 <rect x=\"110\" y=\"{}\" width=\"55\" height=\"{b2}\" fill=\"#16a34a\"/>\
                 <rect x=\"190\" y=\"{}\" width=\"55\" height=\"{b3}\" fill=\"#d97706\"/>\
                 <rect x=\"270\" y=\"{}\" width=\"55\" height=\"{b4}\" fill=\"#dc2626\"/>\
                 </svg>\n",
                r.code,
                eco.name,
                h - 30 - b1,
                h - 30 - b2,
                h - 30 - b3,
                h - 30 - b4
            )
        }
        1 => {
            // Jenis 1: polyline lintasan tunggu
            let p1 = 180 - ((r.high_need_wait_tick * 4.0) as usize).min(130);
            let p2 = 180 - ((r.low_need_wait_tick * 4.0) as usize).min(130);
            let p3 = 180 - ((r.housing_wait_tick * 4.0) as usize).min(130);
            let p4 = 180 - ((r.median_recovery_tick * 0.5) as usize).min(130);
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#ffffff\"/>\
                 <line x1=\"30\" y1=\"190\" x2=\"380\" y2=\"190\" stroke=\"#94a3b8\" stroke-width=\"1.5\"/>\
                 <polyline fill=\"none\" stroke=\"#0284c7\" stroke-width=\"2.5\" points=\"40,{p1} 140,{p2} 240,{p3} 340,{p4}\"/>\
                 <text x=\"16\" y=\"24\" font-size=\"12\" fill=\"#1e293b\">Wait Polyline #{idx} {} pol={}</text>\
                 </svg>\n",
                r.code, r.policy
            )
        }
        2 => {
            // Jenis 2: scatter trade-off bahasa vs pekerjaan
            let cx1 = 60 + ((r.language_progress_unit as usize) % 240);
            let cy1 = 50 + ((r.employed_household_unit as usize) % 130);
            let cx2 = 75 + ((r.service_access_gap_ratio * 220.0) as usize % 220);
            let cy2 = 60 + ((r.sponsor_burnout_unit as usize) % 120);
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#f1f5f9\"/>\
                 <circle cx=\"{cx1}\" cy=\"{cy1}\" r=\"7\" fill=\"#7c3aed\"/>\
                 <circle cx=\"{cx2}\" cy=\"{cy2}\" r=\"9\" fill=\"#0d9488\" fill-opacity=\"0.75\"/>\
                 <text x=\"16\" y=\"24\" font-size=\"12\" fill=\"#0f172a\">Tradeoff Scatter #{idx} {} {}</text>\
                 </svg>\n",
                r.code, r.disruption
            )
        }
        3 => {
            // Jenis 3: grid heatmap 3x3 kapasitas x bahasa
            let mut cells = String::new();
            for row in 0..3 {
                for col in 0..3 {
                    let shade = 40 + (((idx + row * 17 + col * 31 + r.policy as usize * 13) * 19) % 180);
                    let x = 40 + col * 62;
                    let y = 45 + row * 48;
                    cells.push_str(&format!(
                        "<rect x=\"{x}\" y=\"{y}\" width=\"54\" height=\"40\" fill=\"rgb({shade},120,210)\"/>"
                    ));
                }
            }
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#fafafa\"/>\
                 <text x=\"16\" y=\"24\" font-size=\"12\" fill=\"#111827\">Cluster Grid #{idx} {}</text>{cells}</svg>\n",
                eco.name
            )
        }
        4 => {
            // Jenis 4: ring/gauge okupansi & sekolah
            let radius = 34 + (idx % 18);
            let dash = 80 + ((r.school_enrollment_ratio * 110.0) as usize % 120);
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#fffbeb\"/>\
                 <circle cx=\"180\" cy=\"125\" r=\"{radius}\" fill=\"none\" stroke=\"#e5e7eb\" stroke-width=\"12\"/>\
                 <circle cx=\"180\" cy=\"125\" r=\"{radius}\" fill=\"none\" stroke=\"#059669\" stroke-width=\"12\" stroke-dasharray=\"{dash} 300\"/>\
                 <text x=\"16\" y=\"24\" font-size=\"12\" fill=\"#1f2937\">Enrollment Gauge #{idx} {}</text>\
                 </svg>\n",
                r.code
            )
        }
        _ => {
            // Jenis 5: path alur neraca konservasi
            let x_mid = 160 + (idx % 70);
            let y_top = 60 + ((r.occupied_housing_place_unit as usize) % 45);
            let y_bot = 140 + ((r.filled_job_place_unit as usize) % 45);
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#f0fdf4\"/>\
                 <path d=\"M 40 110 C {x_mid} {y_top}, {x_mid} {y_bot}, 360 110\" fill=\"none\" stroke=\"#15803d\" stroke-width=\"3\"/>\
                 <text x=\"16\" y=\"24\" font-size=\"12\" fill=\"#14532d\">Ledger Flow #{idx} {} rule={}</text>\
                 </svg>\n",
                r.code, r.rule
            )
        }
    }
}

pub fn generate_svgs(out_dir: &Path, results: &[ScenarioResult], count: usize) -> std::io::Result<SvgStats> {
    let svg_dir = out_dir.join("svgs");
    fs::create_dir_all(&svg_dir)?;

    let mut sizes = Vec::with_capacity(count);
    let mut hashes = HashSet::with_capacity(count);
    let mut agg_hash: u64 = 0xcbf2_9ce4_8422_2325;

    let step = (results.len() / count.max(1)).max(1);
    for idx in 0..count {
        let r = &results[(idx * step) % results.len()];
        let svg = render_svg_chart(idx, r);
        let bytes = svg.as_bytes();
        let h = fnv1a_64(bytes);
        hashes.insert(h);
        agg_hash ^= h;
        agg_hash = agg_hash.wrapping_mul(0x0100_0000_01b3);
        sizes.push(bytes.len());

        let fpath = svg_dir.join(format!("xenia_{idx:04}.svg"));
        let mut f = File::create(fpath)?;
        f.write_all(bytes)?;
    }

    sizes.sort_unstable();
    let min_bytes = sizes.first().copied().unwrap_or(0);
    let median_bytes = sizes.get(sizes.len() / 2).copied().unwrap_or(0);
    let max_bytes = sizes.last().copied().unwrap_or(0);

    Ok(SvgStats {
        svg_count: count,
        chart_types: SVG_CHART_TYPES,
        min_bytes,
        median_bytes,
        max_bytes,
        unique_hashes: hashes.len(),
        det_svg_fnv1a: format!("{agg_hash:016x}"),
    })
}
