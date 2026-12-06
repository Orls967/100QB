use std::fs::{self, File};
use std::io::{BufWriter, Write};
use std::path::Path;

use crate::catalogs::{dredge_spec_for, reach_spec_for};
use crate::ecosystems::EcosystemBenchmark;
use crate::model::ScenarioRow;
use crate::rng::Fnv1a;

pub const TARGET_SVG_COUNT: usize = 1_918_800;
pub const SVG_PARTS: usize = 40;
pub const SVGS_PER_PART: usize = TARGET_SVG_COUNT / SVG_PARTS; // 47,970

pub struct SvgReportSummary {
    pub count: usize,
    pub chart_types: usize,
    pub min_bytes: usize,
    pub med_bytes: usize,
    pub max_bytes: usize,
    pub unique_hashes: usize,
    pub det_svg_fnv1a: String,
}

fn render_svg(
    idx: usize,
    rows: &[ScenarioRow],
    eco_profiles: &[EcosystemBenchmark],
    buf: &mut String,
) -> usize {
    use std::fmt::Write;
    buf.clear();
    let chart_type = idx % 6;
    let r = &rows[idx % rows.len().max(1)];
    let eco = &eco_profiles[idx % eco_profiles.len()];
    let rspec = reach_spec_for(idx % 1020, idx / 1020);
    let dspec = dredge_spec_for(idx % 1020, idx / 1020);

    let _ = write!(
        buf,
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"240\" height=\"120\" viewBox=\"0 0 240 120\"><title>WS_{}_{}</title>",
        idx, eco.name
    );

    match chart_type {
        0 => {
            let h1 = 15 + ((r.flood_stage_exceedance_tick as usize + idx) % 65);
            let h2 = 15 + ((r.deposited_load_unit as usize + idx * 3) % 65);
            let h3 = 15 + ((r.dredged_spoil_unit as usize + idx * 7) % 65);
            let _ = write!(
                buf,
                "<rect x=\"20\" y=\"{}\" width=\"40\" height=\"{}\" fill=\"#2b6cb0\"/><rect x=\"85\" y=\"{}\" width=\"40\" height=\"{}\" fill=\"#319795\"/><rect x=\"150\" y=\"{}\" width=\"40\" height=\"{}\" fill=\"#dd6b20\"/>",
                100 - h1, h1, 100 - h2, h2, 100 - h3, h3
            );
        }
        1 => {
            let y1 = 20 + ((idx * 11 + (rspec.erod_factor * 100.0) as usize) % 70);
            let y2 = 20 + ((idx * 17 + (r.exported_load_unit as usize)) % 70);
            let y3 = 20 + ((idx * 23 + (r.downstream_deposition_unit as usize)) % 70);
            let _ = write!(
                buf,
                "<polyline fill=\"none\" stroke=\"#1a365d\" stroke-width=\"2\" points=\"20,{} 110,{} 210,{}\"/><circle cx=\"20\" cy=\"{}\" r=\"3\" fill=\"#e53e3e\"/><circle cx=\"110\" cy=\"{}\" r=\"3\" fill=\"#e53e3e\"/><circle cx=\"210\" cy=\"{}\" r=\"3\" fill=\"#e53e3e\"/>",
                y1, y2, y3, y1, y2, y3
            );
        }
        2 => {
            let d1 = 25 + ((r.channel_depth_deficit_unit as usize + idx) % 60);
            let _ = write!(
                buf,
                "<path d=\"M15,95 L80,{} L160,{} L225,95 Z\" fill=\"#63b3ed\" stroke=\"#2c5282\"/><rect x=\"15\" y=\"96\" width=\"210\" height=\"6\" fill=\"#4a5568\"/>",
                d1, 110 - d1
            );
        }
        3 => {
            let p1 = 20 + ((r.disposed_spoil_unit as usize + idx * 5) % 65);
            let p2 = 20 + ((dspec.reuse_demand_frac * 100.0) as usize + idx) % 65;
            let _ = write!(
                buf,
                "<polygon points=\"25,100 95,{} 165,{} 215,100\" fill=\"#48bb78\" opacity=\"0.8\"/><line x1=\"20\" y1=\"100\" x2=\"220\" y2=\"100\" stroke=\"#2d3748\"/>",
                p1, p2
            );
        }
        4 => {
            let cx1 = 40 + ((idx * 13) % 150);
            let cy1 = 25 + ((r.habitat_disturbance_unit as usize + idx) % 65);
            let _ = write!(
                buf,
                "<line x1=\"20\" y1=\"100\" x2=\"220\" y2=\"100\" stroke=\"#718096\"/><circle cx=\"{}\" cy=\"{}\" r=\"7\" fill=\"#805ad5\"/><circle cx=\"{}\" cy=\"{}\" r=\"5\" fill=\"#38b2ac\"/>",
                cx1, cy1, 220 - (cx1 % 160), 105 - (cy1 % 60)
            );
        }
        _ => {
            let rx = 25 + (idx % 35);
            let _ = write!(
                buf,
                "<ellipse cx=\"120\" cy=\"58\" rx=\"{}\" ry=\"26\" fill=\"#edf2f7\" stroke=\"#3182ce\"/><text x=\"65\" y=\"62\" font-size=\"10\" fill=\"#1a202c\">{} #{}</text>",
                rx, rspec.code, idx
            );
        }
    }

    buf.push_str("</svg>\n");
    chart_type
}

pub fn generate_all(
    out_dir: &Path,
    target_count: usize,
    workers: usize,
    rows: &[ScenarioRow],
    eco_profiles: &[EcosystemBenchmark],
) -> SvgReportSummary {
    let svgs_dir = out_dir.join("svgs");
    fs::create_dir_all(&svgs_dir).expect("create svgs dir");

    let w = workers.max(1).min(target_count.max(1));
    let chunk = target_count.div_ceil(w);

    let mut worker_results: Vec<(Vec<u64>, Vec<usize>)> = Vec::with_capacity(w);
    std::thread::scope(|scope| {
        let mut handles = Vec::with_capacity(w);
        for wi in 0..w {
            let start = wi * chunk;
            let end = ((wi + 1) * chunk).min(target_count);
            let svgs_ref = &svgs_dir;
            handles.push(scope.spawn(move || {
                let mut hashes = Vec::with_capacity(end.saturating_sub(start));
                let mut sizes = Vec::with_capacity(end.saturating_sub(start));
                let mut buf = String::with_capacity(512);
                for idx in start..end {
                    let part = (idx / SVGS_PER_PART).min(SVG_PARTS - 1) + 1;
                    render_svg(idx, rows, eco_profiles, &mut buf);
                    let bytes = buf.as_bytes();
                    let mut h = Fnv1a::new();
                    h.update_bytes(bytes);
                    hashes.push(h.finish());
                    sizes.push(bytes.len());

                    let fname = svgs_ref.join(format!("p{:02}_{:07}.svg", part, idx));
                    let f = File::create(fname).expect("create svg");
                    let mut bw = BufWriter::new(f);
                    bw.write_all(bytes).expect("write svg");
                }
                (hashes, sizes)
            }));
        }
        for h in handles {
            worker_results.push(h.join().expect("svg worker panicked"));
        }
    });

    let mut all_hashes = Vec::with_capacity(target_count);
    let mut all_sizes = Vec::with_capacity(target_count);
    let mut det_h = Fnv1a::new();
    for (hashes, sizes) in worker_results {
        for &hv in &hashes {
            det_h.update_u64(hv);
        }
        all_hashes.extend(hashes);
        all_sizes.extend(sizes);
    }

    all_sizes.sort_unstable();
    let min_bytes = *all_sizes.first().unwrap_or(&0);
    let med_bytes = if all_sizes.is_empty() {
        0
    } else {
        all_sizes[all_sizes.len() / 2]
    };
    let max_bytes = *all_sizes.last().unwrap_or(&0);

    all_hashes.sort_unstable();
    all_hashes.dedup();
    let unique_hashes = all_hashes.len();

    SvgReportSummary {
        count: target_count,
        chart_types: 6,
        min_bytes,
        med_bytes,
        max_bytes,
        unique_hashes,
        det_svg_fnv1a: det_h.hex(),
    }
}
