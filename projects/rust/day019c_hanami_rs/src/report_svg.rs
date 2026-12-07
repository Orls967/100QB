//! Generator 32.800 SVG valid XML (5x standar, <= 15.360 B, 6 jenis struktur berbeda,
//! ukuran kompak agar svgs_all.tar.gz <= 11 MB, seluruh hash unik).

use std::collections::HashSet;
use std::fs::{self, File};
use std::io::Write;
use std::path::Path;

use crate::ecosystems::ECOSYSTEMS;
use crate::model::ScenarioResult;
use crate::rng::fnv1a_64;

pub const TARGET_SVG_COUNT: usize = 32800;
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

fn render_svg(idx: usize, r: &ScenarioResult) -> String {
    let ct = idx % SVG_CHART_TYPES;
    let eco = &ECOSYSTEMS[idx % ECOSYSTEMS.len()];
    let w = 360 + (idx % 7) * 8;
    let h = 200 + (idx % 5) * 10;

    match ct {
        0 => {
            let b1 = ((r.admitted_visitor_unit % 110) + 18) as usize;
            let b2 = ((r.turned_away_visitor_unit % 95) + 14) as usize;
            let b3 = ((r.habitat_recovery_unit % 90) + 12) as usize;
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#f8fafc\"/>\
                 <text x=\"12\" y=\"20\" font-size=\"11\">H#{idx} {} {}</text>\
                 <rect x=\"24\" y=\"{}\" width=\"42\" height=\"{b1}\" fill=\"#2563eb\"/>\
                 <rect x=\"84\" y=\"{}\" width=\"42\" height=\"{b2}\" fill=\"#dc2626\"/>\
                 <rect x=\"144\" y=\"{}\" width=\"42\" height=\"{b3}\" fill=\"#16a34a\"/>\
                 </svg>\n",
                r.code,
                eco.name,
                h - 20 - b1,
                h - 20 - b2,
                h - 20 - b3
            )
        }
        1 => {
            let p1 = 150 - ((r.peak_crowd_unit as usize) % 100);
            let p2 = 150 - ((r.hotspot_impact_unit as usize) % 100);
            let p3 = 150 - ((r.secondary_impact_unit as usize) % 100);
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#ffffff\"/>\
                 <polyline fill=\"none\" stroke=\"#0284c7\" stroke-width=\"2\" points=\"30,{p1} 150,{p2} 280,{p3}\"/>\
                 <text x=\"12\" y=\"20\" font-size=\"11\">C#{idx} {} p={}</text>\
                 </svg>\n",
                r.code, r.policy
            )
        }
        2 => {
            let cx1 = 45 + ((r.hotspot_impact_unit as usize) % 200);
            let cy1 = 45 + ((r.secondary_impact_unit as usize) % 110);
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#f1f5f9\"/>\
                 <circle cx=\"{cx1}\" cy=\"{cy1}\" r=\"7\" fill=\"#7c3aed\"/>\
                 <text x=\"12\" y=\"20\" font-size=\"11\">S#{idx} {} {}</text>\
                 </svg>\n",
                r.code, r.disruption
            )
        }
        3 => {
            let s1 = 40 + ((idx * 17 + r.policy as usize * 13) % 180);
            let s2 = 60 + ((idx * 23 + r.cap_level as usize * 19) % 160);
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#fafafa\"/>\
                 <rect x=\"30\" y=\"40\" width=\"60\" height=\"45\" fill=\"rgb({s1},130,200)\"/>\
                 <rect x=\"100\" y=\"40\" width=\"60\" height=\"45\" fill=\"rgb({s2},140,190)\"/>\
                 <text x=\"12\" y=\"20\" font-size=\"11\">G#{idx} {}</text>\
                 </svg>\n",
                eco.name
            )
        }
        4 => {
            let dash = 60 + ((r.quota_utilization_ratio * 120.0) as usize % 120);
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#fffbeb\"/>\
                 <circle cx=\"150\" cy=\"105\" r=\"36\" fill=\"none\" stroke=\"#059669\" stroke-width=\"10\" stroke-dasharray=\"{dash} 250\"/>\
                 <text x=\"12\" y=\"20\" font-size=\"11\">Q#{idx} {}</text>\
                 </svg>\n",
                r.code
            )
        }
        _ => {
            let xm = 130 + (idx % 60);
            let yt = 50 + ((r.degraded_habitat_unit as usize) % 40);
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#f0fdf4\"/>\
                 <path d=\"M 30 100 Q {xm} {yt} 310 100\" fill=\"none\" stroke=\"#15803d\" stroke-width=\"2.5\"/>\
                 <text x=\"12\" y=\"20\" font-size=\"11\">F#{idx} {} {}</text>\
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
        let svg = render_svg(idx, r);
        let bytes = svg.as_bytes();
        let h = fnv1a_64(bytes);
        hashes.insert(h);
        agg_hash ^= h;
        agg_hash = agg_hash.wrapping_mul(0x0100_0000_01b3);
        sizes.push(bytes.len());

        let fpath = svg_dir.join(format!("hanami_{idx:05}.svg"));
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
