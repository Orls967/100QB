//! Generator 6.600 SVG valid XML (<= 15.360 B, 6 jenis struktur berbeda, seluruh hash unik) S33 Kairos.

use std::collections::HashSet;
use std::fs::{self, File};
use std::io::Write;
use std::path::Path;

use crate::capacity::KAIROS_ECOSYSTEMS;
use crate::model::KairosOutcome;
use crate::rng::fnv1a_bytes;

pub const SVG_TARGET_COUNT: usize = 6600;
pub const SVG_TYPES_COUNT: usize = 6;

#[derive(Clone, Debug)]
pub struct KairosSvgSummary {
    pub svg_count: usize,
    pub chart_types: usize,
    pub min_bytes: usize,
    pub median_bytes: usize,
    pub max_bytes: usize,
    pub unique_hashes: usize,
    pub det_svg_fnv1a: String,
}

fn build_ems_svg(idx: usize, r: &KairosOutcome) -> String {
    let kind = idx % SVG_TYPES_COUNT;
    let eco = &KAIROS_ECOSYSTEMS[idx % KAIROS_ECOSYSTEMS.len()];
    let w = 410 + (idx % 7) * 10;
    let h = 230 + (idx % 5) * 12;

    match kind {
        0 => {
            let b1 = ((r.treated_patient_unit % 125) + 20) as usize;
            let b2 = ((r.dispatched_call_unit % 120) + 18) as usize;
            let b3 = ((r.idle_lost_ambulance_hour_unit % 95) + 14) as usize;
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#f8fafc\"/>\
                 <text x=\"14\" y=\"22\" font-size=\"12\" fill=\"#0f172a\">Kairos EMS Bar #{idx} {} ({})</text>\
                 <rect x=\"28\" y=\"{}\" width=\"50\" height=\"{b1}\" fill=\"#2563eb\"/>\
                 <rect x=\"98\" y=\"{}\" width=\"50\" height=\"{b2}\" fill=\"#16a34a\"/>\
                 <rect x=\"168\" y=\"{}\" width=\"50\" height=\"{b3}\" fill=\"#dc2626\"/>\
                 </svg>\n",
                r.code, eco.label, h - 24 - b1, h - 24 - b2, h - 24 - b3
            )
        }
        1 => {
            let y1 = 175 - ((r.critical_response_tick * 12.0) as usize).min(120);
            let y2 = 175 - ((r.transport_time_tick * 10.0) as usize).min(120);
            let y3 = 175 - ((r.low_acuity_wait_tick * 14.0) as usize).min(120);
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#ffffff\"/>\
                 <polyline fill=\"none\" stroke=\"#0284c7\" stroke-width=\"2.5\" points=\"35,{y1} 175,{y2} 325,{y3}\"/>\
                 <text x=\"14\" y=\"22\" font-size=\"12\" fill=\"#1e293b\">Response Curve #{idx} {} pol={}</text>\
                 </svg>\n",
                r.code, r.policy
            )
        }
        2 => {
            let cx = 50 + ((r.er_crowding_unit * 8.0) as usize % 240);
            let cy = 48 + ((r.transport_time_tick * 10.0) as usize % 120);
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#f1f5f9\"/>\
                 <circle cx=\"{cx}\" cy=\"{cy}\" r=\"8\" fill=\"#7c3aed\"/>\
                 <text x=\"14\" y=\"22\" font-size=\"12\" fill=\"#0f172a\">ER vs Transport #{idx} {} {}</text>\
                 </svg>\n",
                r.code, r.disruption
            )
        }
        3 => {
            let s1 = 45 + ((idx * 17 + r.policy as usize * 13) % 175);
            let s2 = 55 + ((idx * 23 + r.cap_level as usize * 19) % 165);
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#fafafa\"/>\
                 <rect x=\"36\" y=\"45\" width=\"64\" height=\"48\" fill=\"rgb({s1},125,205)\"/>\
                 <rect x=\"116\" y=\"45\" width=\"64\" height=\"48\" fill=\"rgb({s2},140,195)\"/>\
                 <text x=\"14\" y=\"22\" font-size=\"12\" fill=\"#111827\">Dispatch Grid #{idx} {}</text>\
                 </svg>\n",
                eco.label
            )
        }
        4 => {
            let dash = 65 + ((r.unnecessary_dispatch_unit as usize) % 130);
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#fffbeb\"/>\
                 <circle cx=\"170\" cy=\"120\" r=\"40\" fill=\"none\" stroke=\"#059669\" stroke-width=\"11\" stroke-dasharray=\"{dash} 280\"/>\
                 <text x=\"14\" y=\"22\" font-size=\"12\" fill=\"#1f2937\">Triage Gauge #{idx} {}</text>\
                 </svg>\n",
                r.code
            )
        }
        _ => {
            let xm = 145 + (idx % 65);
            let yt = 52 + ((r.under_triage_unit as usize) % 45);
            format!(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">\
                 <rect width=\"100%\" height=\"100%\" fill=\"#f0fdf4\"/>\
                 <path d=\"M 35 110 Q {xm} {yt} 345 110\" fill=\"none\" stroke=\"#15803d\" stroke-width=\"2.5\"/>\
                 <text x=\"14\" y=\"22\" font-size=\"12\" fill=\"#14532d\">Handover Flow #{idx} {} {}</text>\
                 </svg>\n",
                r.code, r.rule
            )
        }
    }
}

pub fn emit_kairos_svgs(out_dir: &Path, outcomes: &[KairosOutcome], count: usize) -> std::io::Result<KairosSvgSummary> {
    let svg_dir = out_dir.join("svgs");
    fs::create_dir_all(&svg_dir)?;

    let mut sizes = Vec::with_capacity(count);
    let mut hashes = HashSet::with_capacity(count);
    let mut agg: u64 = 0xcbf2_9ce4_8422_2325;

    let step = (outcomes.len() / count.max(1)).max(1);
    for idx in 0..count {
        let r = &outcomes[(idx * step) % outcomes.len()];
        let svg = build_ems_svg(idx, r);
        let bytes = svg.as_bytes();
        let h = fnv1a_bytes(bytes);
        hashes.insert(h);
        agg ^= h;
        agg = agg.wrapping_mul(0x0100_0000_01b3);
        sizes.push(bytes.len());

        let mut f = File::create(svg_dir.join(format!("kairos_{idx:04}.svg")))?;
        f.write_all(bytes)?;
    }

    sizes.sort_unstable();
    Ok(KairosSvgSummary {
        svg_count: count,
        chart_types: SVG_TYPES_COUNT,
        min_bytes: sizes.first().copied().unwrap_or(0),
        median_bytes: sizes.get(sizes.len() / 2).copied().unwrap_or(0),
        max_bytes: sizes.last().copied().unwrap_or(0),
        unique_hashes: hashes.len(),
        det_svg_fnv1a: format!("{agg:016x}"),
    })
}
