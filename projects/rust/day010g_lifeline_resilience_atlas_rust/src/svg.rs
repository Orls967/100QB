//! Compact XML-validated SVG generators (<= 15 KB each) for Kota Wanasagara.

use std::fmt::Write;

use crate::city::{CityLifeline, Layer};
use crate::config::{QuakeSpec, SoilSpec, CITY_SIZE_M, N_FACILITIES, N_POWER_NODES, N_ROAD_NODES, N_WATER_NODES};
use crate::hazard::{shaking_intensity, DamageState};

const PALETTE: [&str; 5] = ["#0284c7", "#0f766e", "#d97706", "#dc2626", "#7c3aed"];

pub fn xml_escape(s: &str) -> String {
    let mut out = String::with_capacity(s.len() + 8);
    for ch in s.chars() {
        match ch {
            '&' => out.push_str("&amp;"),
            '<' => out.push_str("&lt;"),
            '>' => out.push_str("&gt;"),
            '"' => out.push_str("&quot;"),
            _ => out.push(ch),
        }
    }
    out
}

pub fn validate_svg_xml(svg: &str) -> bool {
    let t = svg.trim();
    if !t.starts_with("<svg ") || !t.ends_with("</svg>") {
        return false;
    }
    // Check basic tag/attribute well-formedness & no unescaped '<' or '&' inside text
    let mut in_tag = false;
    let mut in_quote = false;
    let bytes = t.as_bytes();
    let mut i = 0;
    while i < bytes.len() {
        match bytes[i] {
            b'<' if !in_tag && !in_quote => in_tag = true,
            b'<' => return false,
            b'>' if in_tag && !in_quote => in_tag = false,
            b'"' if in_tag => in_quote = !in_quote,
            b'&' if !in_tag => {
                let rest = &t[i..];
                if !(rest.starts_with("&amp;") || rest.starts_with("&lt;") || rest.starts_with("&gt;") || rest.starts_with("&quot;")) {
                    return false;
                }
            }
            _ => {}
        }
        i += 1;
    }
    !in_tag && !in_quote
}

fn svg_header(w: usize, h: usize, title: &str, subtitle: &str) -> String {
    format!(
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\"><rect width=\"{w}\" height=\"{h}\" fill=\"#f8fafc\"/><text x=\"16\" y=\"22\" font-family=\"monospace\" font-size=\"13\" font-weight=\"bold\" fill=\"#0f172a\">{}</text><text x=\"16\" y=\"38\" font-family=\"monospace\" font-size=\"10\" fill=\"#475569\">{}</text>",
        xml_escape(title),
        xml_escape(subtitle)
    )
}

pub fn render_city_hazard_svg(
    title: &str,
    subtitle: &str,
    city: &CityLifeline,
    q: &QuakeSpec,
    g: &SoilSpec,
    dmg: Option<&DamageState>,
) -> String {
    let mut b = String::with_capacity(4200);
    b.push_str(&svg_header(440, 350, title, subtitle));
    b.push_str("<rect x=\"20\" y=\"48\" width=\"280\" height=\"280\" fill=\"#ffffff\" stroke=\"#cbd5e1\"/>");
    b.push_str("<line x1=\"160\" y1=\"48\" x2=\"160\" y2=\"328\" stroke=\"#e2e8f0\" stroke-dasharray=\"3,3\"/><line x1=\"20\" y1=\"188\" x2=\"300\" y2=\"188\" stroke=\"#e2e8f0\" stroke-dasharray=\"3,3\"/>");
    let scale = 280.0 / CITY_SIZE_M;

    for (ei, e) in city.edges.iter().enumerate() {
        if e.layer == Layer::Facility {
            continue;
        }
        let failed = dmg.map(|d| d.edge_failed[ei]).unwrap_or(false);
        let col = if failed {
            "#dc2626"
        } else {
            match e.layer {
                Layer::Road => "#64748b",
                Layer::Power => "#eab308",
                Layer::Water => "#0284c7",
                Layer::Facility => "#7c3aed",
            }
        };
        let u = &city.nodes[e.u];
        let v = &city.nodes[e.v];
        let _ = write!(
            b,
            "<line x1=\"{:.1}\" y1=\"{:.1}\" x2=\"{:.1}\" y2=\"{:.1}\" stroke=\"{}\" stroke-width=\"{}\" stroke-dasharray=\"{}\"/>",
            20.0 + u.x * scale,
            328.0 - u.y * scale,
            20.0 + v.x * scale,
            328.0 - v.y * scale,
            col,
            if failed { "2.2" } else { "1.3" },
            if failed { "3,2" } else { "none" }
        );
    }

    let f_off = N_ROAD_NODES + N_POWER_NODES + N_WATER_NODES;
    for fi in 0..N_FACILITIES {
        let n = &city.nodes[f_off + fi];
        let inten = shaking_intensity(n.x, n.y, q, g);
        let failed = dmg.map(|d| d.node_failed[f_off + fi]).unwrap_or(false);
        let col = if failed {
            "#dc2626"
        } else if inten >= 0.60 {
            "#ea580c"
        } else {
            "#0f766e"
        };
        let _ = write!(
            b,
            "<circle cx=\"{:.1}\" cy=\"{:.1}\" r=\"4.5\" fill=\"{}\" stroke=\"#0f172a\" stroke-width=\"0.6\"/>",
            20.0 + n.x * scale,
            328.0 - n.y * scale,
            col
        );
    }

    // Epicenter marker if inside or clamped to box
    let ex = (20.0 + q.epi_x * scale).clamp(24.0, 296.0);
    let ey = (328.0 - q.epi_y * scale).clamp(52.0, 324.0);
    let _ = write!(
        b,
        "<circle cx=\"{ex:.1}\" cy=\"{ey:.1}\" r=\"6\" fill=\"none\" stroke=\"#7c3aed\" stroke-width=\"2\"/>"
    );
    b.push_str("<text x=\"312\" y=\"72\" font-family=\"monospace\" font-size=\"10\" fill=\"#0f172a\">Legend</text>");
    for (i, (lbl, col)) in [
        ("Road intact", "#64748b"),
        ("Power intact", "#eab308"),
        ("Water intact", "#0284c7"),
        ("Failed comp", "#dc2626"),
        ("Epicenter", "#7c3aed"),
    ]
    .iter()
    .enumerate()
    {
        let y = 92 + i * 18;
        let _ = write!(b, "<rect x=\"312\" y=\"{}\" width=\"8\" height=\"8\" fill=\"{col}\"/><text x=\"326\" y=\"{}\" font-family=\"monospace\" font-size=\"9\" fill=\"#334155\">{}</text>", y - 7, y, xml_escape(lbl));
    }
    b.push_str("</svg>");
    b
}

pub fn render_timeline_svg(title: &str, subtitle: &str, series: &[&[f64]], names: &[&str]) -> String {
    let mut b = String::with_capacity(2400);
    b.push_str(&svg_header(460, 265, title, subtitle));
    b.push_str("<rect x=\"42\" y=\"52\" width=\"396\" height=\"170\" fill=\"#ffffff\" stroke=\"#cbd5e1\"/>");
    let n_pts = series.first().map(|s| s.len()).unwrap_or(1).max(2);
    for (si, ys) in series.iter().enumerate() {
        let mut pts = String::with_capacity(ys.len() * 11);
        for (k, &v) in ys.iter().enumerate() {
            let x = 50.0 + (k as f64) * (380.0 / ((n_pts - 1) as f64));
            let y = 52.0 + 170.0 * (1.0 - (v.clamp(0.0, 100.0) / 100.0));
            if k > 0 {
                pts.push(' ');
            }
            let _ = write!(pts, "{x:.1},{y:.1}");
        }
        let col = PALETTE[si % PALETTE.len()];
        let _ = write!(b, "<polyline fill=\"none\" stroke=\"{col}\" stroke-width=\"2\" points=\"{pts}\"/>");
        let _ = write!(
            b,
            "<text x=\"{}\" y=\"245\" font-family=\"monospace\" font-size=\"10\" fill=\"{col}\">{}</text>",
            46 + si * 95,
            xml_escape(names[si])
        );
    }
    b.push_str("</svg>");
    b
}

pub fn render_bar_svg(title: &str, subtitle: &str, labels: &[&str], vals: &[f64], unit: &str) -> String {
    let mut b = String::with_capacity(1800);
    b.push_str(&svg_header(440, 255, title, subtitle));
    b.push_str("<rect x=\"40\" y=\"52\" width=\"380\" height=\"154\" fill=\"#ffffff\" stroke=\"#cbd5e1\"/>");
    let max_v = vals.iter().map(|v| v.abs()).fold(1e-6, f64::max);
    let slot = 360.0 / (vals.len().max(1) as f64);
    let bw = slot * 0.62;
    for (i, &v) in vals.iter().enumerate() {
        let x = 50.0 + (i as f64) * slot;
        let h = (v.abs() / max_v) * 130.0;
        let y = 200.0 - h;
        let col = PALETTE[i % PALETTE.len()];
        let _ = write!(
            b,
            "<rect x=\"{x:.1}\" y=\"{y:.1}\" width=\"{bw:.1}\" height=\"{h:.1}\" fill=\"{col}\"/>"
        );
        let _ = write!(
            b,
            "<text x=\"{x:.1}\" y=\"222\" font-family=\"monospace\" font-size=\"9\" fill=\"#334155\">{}</text>",
            xml_escape(labels[i])
        );
        let _ = write!(
            b,
            "<text x=\"{x:.1}\" y=\"{:.1}\" font-family=\"monospace\" font-size=\"8\" fill=\"#0f172a\">{v:.1}{}</text>",
            y - 3.0,
            xml_escape(unit)
        );
    }
    b.push_str("</svg>");
    b
}

pub fn render_heatmap_svg(
    title: &str,
    subtitle: &str,
    row_labels: &[&str],
    col_labels: &[&str],
    grid: &[Vec<f64>],
    v_min: f64,
    v_max: f64,
) -> String {
    let mut b = String::with_capacity(2600);
    b.push_str(&svg_header(460, 285, title, subtitle));
    let rows = grid.len().max(1);
    let cols = grid.first().map(|r| r.len()).unwrap_or(1).max(1);
    let cw = 350.0 / (cols as f64);
    let ch = 175.0 / (rows as f64);
    for (r, row) in grid.iter().enumerate() {
        let _ = write!(
            b,
            "<text x=\"16\" y=\"{:.1}\" font-family=\"monospace\" font-size=\"9\" fill=\"#334155\">{}</text>",
            60.0 + (r as f64) * ch + ch * 0.6,
            xml_escape(row_labels[r])
        );
        for (c, &v) in row.iter().enumerate() {
            let t = if v_max > v_min {
                ((v - v_min) / (v_max - v_min)).clamp(0.0, 1.0)
            } else {
                0.5
            };
            let red = (30.0 + 195.0 * t) as i32;
            let grn = (185.0 - 110.0 * t) as i32;
            let blu = (215.0 - 175.0 * t) as i32;
            let x = 82.0 + (c as f64) * cw;
            let y = 56.0 + (r as f64) * ch;
            let _ = write!(
                b,
                "<rect x=\"{x:.1}\" y=\"{y:.1}\" width=\"{cw:.1}\" height=\"{ch:.1}\" fill=\"rgb({red},{grn},{blu})\" stroke=\"#f8fafc\"/>"
            );
            let _ = write!(
                b,
                "<text x=\"{:.1}\" y=\"{:.1}\" font-family=\"monospace\" font-size=\"8\" fill=\"#0f172a\">{v:.1}</text>",
                x + 4.0,
                y + ch * 0.6
            );
        }
    }
    for (c, &lbl) in col_labels.iter().enumerate() {
        let _ = write!(
            b,
            "<text x=\"{:.1}\" y=\"252\" font-family=\"monospace\" font-size=\"9\" fill=\"#334155\">{}</text>",
            86.0 + (c as f64) * cw,
            xml_escape(lbl)
        );
    }
    b.push_str("</svg>");
    b
}

pub fn render_ci_svg(title: &str, subtitle: &str, labels: &[&str], means: &[f64], los: &[f64], his: &[f64]) -> String {
    let mut b = String::with_capacity(1800);
    b.push_str(&svg_header(440, 255, title, subtitle));
    b.push_str("<rect x=\"48\" y=\"52\" width=\"372\" height=\"160\" fill=\"#ffffff\" stroke=\"#cbd5e1\"/>");
    let lo_all = los.iter().cloned().fold(1e18, f64::min) - 0.5;
    let mut hi_all = his.iter().cloned().fold(-1e18, f64::max) + 0.5;
    if hi_all <= lo_all {
        hi_all = lo_all + 1.0;
    }
    let slot = 350.0 / (means.len().max(1) as f64);
    for i in 0..means.len() {
        let x = 66.0 + (i as f64) * slot;
        let ym = 52.0 + 160.0 * (1.0 - (means[i] - lo_all) / (hi_all - lo_all));
        let yl = 52.0 + 160.0 * (1.0 - (los[i] - lo_all) / (hi_all - lo_all));
        let yh = 52.0 + 160.0 * (1.0 - (his[i] - lo_all) / (hi_all - lo_all));
        let col = PALETTE[i % PALETTE.len()];
        let _ = write!(
            b,
            "<line x1=\"{x:.1}\" y1=\"{yl:.1}\" x2=\"{x:.1}\" y2=\"{yh:.1}\" stroke=\"{col}\" stroke-width=\"2\"/>"
        );
        let _ = write!(b, "<circle cx=\"{x:.1}\" cy=\"{ym:.1}\" r=\"4\" fill=\"{col}\"/>");
        let _ = write!(
            b,
            "<text x=\"{:.1}\" y=\"232\" font-family=\"monospace\" font-size=\"9\" fill=\"#334155\">{}</text>",
            x - 10.0,
            xml_escape(labels[i])
        );
    }
    b.push_str("</svg>");
    b
}
