//! Generates 6,555+ valid XML SVG charts (`<= 15,360` bytes each) across
//! 6 structurally distinct agricultural chart types using `AgriSvgCanvas`.

use crate::model::{FarmScenarioMetrics, FarmTraceStep};
use crate::registry::{FarmRegistry, NUM_DISTRICTS, NUM_ECOSYSTEMS};
use crate::rng::Fnv1a64;
use crate::stats::FarmCrnAnalysis;
use std::collections::HashSet;
use std::fmt::Write as _;
use std::fs;
use std::path::Path;

pub const TARGET_SVG_COUNT: usize = 6555;
pub const MAX_SVG_BYTES: usize = 15360;
pub const SVG_CHART_TYPES: usize = 6;

#[derive(Clone, Debug)]
pub struct FarmSvgReport {
    pub svg_files: usize,
    pub svg_chart_types: usize,
    pub svg_unique_hashes: usize,
    pub min_svg_bytes: usize,
    pub med_svg_bytes: usize,
    pub max_svg_bytes: usize,
    pub det_svg_fnv1a: String,
    pub oversized_count: usize,
}

struct AgriSvgCanvas {
    xml: String,
}

impl AgriSvgCanvas {
    fn open(title: &str, bg: &str, heading: &str, fg: &str) -> Self {
        let mut xml = String::with_capacity(2400);
        let _ = writeln!(
            xml,
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"640\" height=\"360\" viewBox=\"0 0 640 360\">"
        );
        let _ = writeln!(xml, "<title>{title}</title>");
        let _ = writeln!(xml, "<rect x=\"0\" y=\"0\" width=\"640\" height=\"360\" fill=\"{bg}\"/>");
        let _ = writeln!(
            xml,
            "<text x=\"22\" y=\"26\" font-family=\"monospace\" font-size=\"13\" fill=\"{fg}\">{heading}</text>"
        );
        Self { xml }
    }

    fn circle(&mut self, cx: i32, cy: i32, r: i32, fill: &str, extra: &str) {
        let _ = writeln!(
            self.xml,
            "<circle cx=\"{cx}\" cy=\"{cy}\" r=\"{r}\" fill=\"{fill}\"{extra}/>"
        );
    }

    fn rect_box(&mut self, x: i32, y: i32, w: i32, h: i32, fill: &str, extra: &str) {
        let _ = writeln!(
            self.xml,
            "<rect x=\"{x}\" y=\"{y}\" width=\"{w}\" height=\"{h}\" fill=\"{fill}\"{extra}/>"
        );
    }

    fn line_seg(&mut self, x1: i32, y1: i32, x2: i32, y2: i32, stroke: &str, sw: &str) {
        let _ = writeln!(
            self.xml,
            "<line x1=\"{x1}\" y1=\"{y1}\" x2=\"{x2}\" y2=\"{y2}\" stroke=\"{stroke}\" stroke-width=\"{sw}\"/>"
        );
    }

    fn polyline(&mut self, pts: &str, stroke: &str, extra: &str) {
        let _ = writeln!(
            self.xml,
            "<polyline fill=\"none\" stroke=\"{stroke}\" points=\"{pts}\"{extra}/>"
        );
    }

    fn close(mut self) -> String {
        self.xml.push_str("</svg>\n");
        self.xml
    }
}

pub fn generate_farm_svgs(
    out_dir: &Path,
    metrics: &[FarmScenarioMetrics],
    trace: &[FarmTraceStep],
    crn: &FarmCrnAnalysis,
    reg: &FarmRegistry,
    small_mode: bool,
) -> Result<FarmSvgReport, String> {
    let dir = out_dir.join("svgs");
    fs::create_dir_all(&dir).map_err(|err| format!("svgs dir: {err}"))?;

    let total = if small_mode { 36 } else { TARGET_SVG_COUNT };
    let mut byte_lens = Vec::with_capacity(total);
    let mut seen_hashes = HashSet::with_capacity(total);
    let mut stream_hasher = Fnv1a64::new();
    let mut too_big = 0usize;

    for fig_i in 0..total {
        let m = &metrics[fig_i % metrics.len().max(1)];
        let doc = match fig_i % SVG_CHART_TYPES {
            0 => draw_soil_trajectory(fig_i, m, trace),
            1 => draw_policy_bars(fig_i, m, crn),
            2 => draw_district_network(fig_i, m, reg),
            3 => draw_rain_matrix(fig_i, m, metrics),
            4 => draw_transfer_scatter(fig_i, m, metrics),
            _ => draw_eco_whiskers(fig_i, m, reg),
        };
        let raw = doc.as_bytes();
        if raw.len() > MAX_SVG_BYTES {
            too_big += 1;
        }
        byte_lens.push(raw.len());
        let mut single = Fnv1a64::new();
        single.update(raw);
        seen_hashes.insert(single.finish());
        stream_hasher.update(raw);
        fs::write(dir.join(format!("fig_{fig_i:04}.svg")), raw)
            .map_err(|err| format!("svg {fig_i}: {err}"))?;
    }

    byte_lens.sort_unstable();
    Ok(FarmSvgReport {
        svg_files: total,
        svg_chart_types: SVG_CHART_TYPES,
        svg_unique_hashes: seen_hashes.len(),
        min_svg_bytes: *byte_lens.first().unwrap_or(&0),
        med_svg_bytes: if byte_lens.is_empty() { 0 } else { byte_lens[byte_lens.len() / 2] },
        max_svg_bytes: *byte_lens.last().unwrap_or(&0),
        det_svg_fnv1a: stream_hasher.hex(),
        oversized_count: too_big,
    })
}

fn draw_soil_trajectory(fig_i: usize, m: &FarmScenarioMetrics, trace: &[FarmTraceStep]) -> String {
    let title = format!("Mezzadria Soil N Trajectory #{fig_i:04} (sc_{:05})", m.scenario_id);
    let hdr = format!("Soil N Trajectory #{fig_i:04} sc_{:05} pol={}", m.scenario_id, m.policy_id);
    let mut c = AgriSvgCanvas::open(&title, "#fafaf9", &hdr, "#1c1917");
    let n_pts = trace.len().clamp(4, 24);
    let mut pts = String::new();
    for k in 0..n_pts {
        let v = trace.get(k).map_or(m.final_soil_nutrient_unit as f64, |t| t.total_soil_n as f64);
        let x = (48 + k * (540 / n_pts.max(1))) as i32;
        let y = 290 - ((v / 900_000.0).clamp(0.1, 1.0) * 200.0) as i32 + ((fig_i % 7) as i32 - 3);
        let _ = write!(pts, "{x},{y} ");
        c.circle(x, y, 3, "#65a30d", "");
    }
    c.polyline(pts.trim(), "#3f6212", " stroke-width=\"2\"");
    c.close()
}

fn draw_policy_bars(fig_i: usize, m: &FarmScenarioMetrics, crn: &FarmCrnAnalysis) -> String {
    let title = format!("Mezzadria Policy Leaching #{fig_i:04}");
    let hdr = format!("Policy Leaching #{fig_i:04} leach={}", m.leached_nutrient_unit);
    let mut c = AgriSvgCanvas::open(&title, "#ffffff", &hdr, "#292524");
    c.line_seg(48, 300, 608, 300, "#44403c", "2");
    let max_l = crn.policy_summary.iter().map(|p| p.mean_leached_unit).fold(1.0_f64, f64::max);
    for (pidx, p) in crn.policy_summary.iter().enumerate() {
        let x = (64 + pidx * 60) as i32;
        let h = (((p.mean_leached_unit / max_l).clamp(0.1, 1.0) * 215.0) as usize + (fig_i % 6)) as i32;
        let y = 300 - h;
        let fill = if pidx == 0 { "#78716c" } else { "#b45309" };
        c.rect_box(x, y, 36, h, fill, "");
    }
    c.close()
}

fn draw_district_network(fig_i: usize, m: &FarmScenarioMetrics, reg: &FarmRegistry) -> String {
    let title = format!("Mezzadria District Graph #{fig_i:04}");
    let hdr = format!("District Haul &amp; Leach #{fig_i:04} sc_{:05}", m.scenario_id);
    let mut c = AgriSvgCanvas::open(&title, "#f5f5f4", &hdr, "#1c1917");
    let mut pts = [(0i32, 0i32); NUM_DISTRICTS];
    for (did, slot) in pts.iter_mut().enumerate() {
        let ang = (did as f64) * 2.0 * std::f64::consts::PI / (NUM_DISTRICTS as f64);
        *slot = ((320.0 + 185.0 * ang.cos()).round() as i32, (185.0 + 112.0 * ang.sin()).round() as i32);
    }
    for (did, topo) in reg.districts.iter().enumerate() {
        let (x1, y1) = pts[did];
        for &nb in &topo.haul_neighbors {
            if nb > did {
                let (x2, y2) = pts[nb];
                let _ = writeln!(c.xml, "<path d=\"M {x1} {y1} Q 320 185 {x2} {y2}\" fill=\"none\" stroke=\"#a8a29e\" stroke-width=\"1.5\"/>");
            }
        }
    }
    for (did, &(cx, cy)) in pts.iter().enumerate() {
        c.circle(cx, cy, 10 + ((fig_i + did) % 6) as i32, "#65a30d", " stroke=\"#1c1917\" stroke-width=\"1\"");
    }
    c.close()
}

fn draw_rain_matrix(fig_i: usize, m: &FarmScenarioMetrics, metrics: &[FarmScenarioMetrics]) -> String {
    let title = format!("Mezzadria Rain-Amendment Heatmap #{fig_i:04}");
    let hdr = format!("Rain-Amendment Matrix #{fig_i:04} soc={}", m.soil_organic_carbon_unit);
    let mut c = AgriSvgCanvas::open(&title, "#1c1917", &hdr, "#e7e5e4");
    let rows = 5 + (fig_i % 3);
    for r in 0..rows {
        for col in 0..6 {
            let ref_m = &metrics[(fig_i + r * 6 + col) % metrics.len().max(1)];
            let g = ((ref_m.soil_organic_carbon_unit % 180) as usize + 50).min(240);
            let fill = format!("rgb(80,{g},40)");
            c.rect_box((60 + col * 85) as i32, (48 + r * 38) as i32, 78, 32, &fill, "");
        }
    }
    c.close()
}

fn draw_transfer_scatter(fig_i: usize, m: &FarmScenarioMetrics, metrics: &[FarmScenarioMetrics]) -> String {
    let title = format!("Mezzadria Transfer vs Soil N #{fig_i:04}");
    let hdr = format!("Transfer vs Source N #{fig_i:04} trans={}", m.amendment_transferred_unit);
    let mut c = AgriSvgCanvas::open(&title, "#fefce8", &hdr, "#713f12");
    for k in 0..(12 + (fig_i % 9)) {
        let pm = &metrics[(fig_i + k * 3) % metrics.len().max(1)];
        let x = (60 + ((pm.amendment_transferred_unit / 100_000) as usize) % 480) as i32;
        let y = (300usize.saturating_sub(((pm.final_soil_nutrient_unit / 10_000) as usize) % 220)) as i32;
        c.circle(x, y, 4, "#ca8a04", " fill-opacity=\"0.78\"");
    }
    c.polyline("70,110 290,180 520,260", "#854d0e", " stroke-dasharray=\"4 4\"");
    c.close()
}

fn draw_eco_whiskers(fig_i: usize, m: &FarmScenarioMetrics, reg: &FarmRegistry) -> String {
    let title = format!("Mezzadria Ecosystem Soil N #{fig_i:04}");
    let hdr = format!("Ecosystem Soil N #{fig_i:04} sc_{:05}", m.scenario_id);
    let mut c = AgriSvgCanvas::open(&title, "#ecfdf5", &hdr, "#064e3b");
    for b in 0..(8 + (fig_i % 5)) {
        let eco_i = (fig_i + b) % NUM_ECOSYSTEMS;
        let val = m.eco_final_soil_n[eco_i].max(1) as f64;
        let target = reg.ecosystems[eco_i].benchmark_target_soil_n.max(1.0) * 34.0;
        let ratio = (val / target).clamp(0.2, 1.5);
        let x = (60 + b * 44) as i32;
        let mid_y = (260.0 - ratio * 110.0).round() as i32;
        c.line_seg(x, mid_y - 32, x, mid_y + 32, "#047857", "1.5");
        c.rect_box(x - 10, mid_y - 18, 20, 36, "#6ee7b7", " stroke=\"#065f46\"");
        let _ = writeln!(c.xml, "<polygon points=\"{x},{} {},{mid_y} {x},{} {},{mid_y}\" fill=\"#064e3b\"/>", mid_y - 5, x + 5, mid_y + 5, x - 5);
    }
    c.close()
}
