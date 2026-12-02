//! Pure Rust SVG chart generator (14 valid XML SVGs <= 15 KB each) + relative HTML gallery.

use std::fs;
use std::path::Path;

#[derive(Clone, Debug)]
pub struct Series<'a> {
    pub label: &'a str,
    pub color: &'a str,
    pub dashed: bool,
    pub points: Vec<(f64, f64)>,
}

fn xml_escape(s: &str) -> String {
    s.replace('&', "&amp;")
        .replace('<', "&lt;")
        .replace('>', "&gt;")
        .replace('"', "&quot;")
}

pub fn render_line_svg(
    title: &str,
    x_label: &str,
    y_label: &str,
    series: &[Series<'_>],
    y_min_force: Option<f64>,
    y_max_force: Option<f64>,
) -> String {
    let w = 680.0_f64;
    let h = 400.0_f64;
    let ml = 72.0_f64;
    let mr = 24.0_f64;
    let mt = 48.0_f64;
    let mb = 58.0_f64;
    let pw = w - ml - mr;
    let ph = h - mt - mb;

    let mut xmin = f64::INFINITY;
    let mut xmax = f64::NEG_INFINITY;
    let mut ymin = f64::INFINITY;
    let mut ymax = f64::NEG_INFINITY;
    for s in series {
        for &(x, y) in &s.points {
            if x.is_finite() && y.is_finite() {
                xmin = xmin.min(x);
                xmax = xmax.max(x);
                ymin = ymin.min(y);
                ymax = ymax.max(y);
            }
        }
    }
    if let Some(v) = y_min_force {
        ymin = v;
    }
    if let Some(v) = y_max_force {
        ymax = v;
    }
    if !xmin.is_finite() || (xmax - xmin).abs() < 1e-12 {
        xmin = 0.0;
        xmax = 1.0;
    }
    if !ymin.is_finite() || (ymax - ymin).abs() < 1e-12 {
        ymin -= 1.0;
        ymax += 1.0;
    } else {
        let pad = 0.06 * (ymax - ymin);
        if y_min_force.is_none() {
            ymin -= pad;
        }
        if y_max_force.is_none() {
            ymax += pad;
        }
    }

    let map_x = |x: f64| ml + ((x - xmin) / (xmax - xmin)) * pw;
    let map_y = |y: f64| mt + ph - ((y - ymin) / (ymax - ymin)) * ph;

    let mut out = String::with_capacity(4096);
    out.push_str(&format!(
        r##"<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}" font-family="system-ui,-apple-system,sans-serif">
<rect width="{w}" height="{h}" fill="#ffffff"/>
<text x="{}" y="26" text-anchor="middle" font-size="14" font-weight="600" fill="#111827">{}</text>
"##,
        w * 0.5,
        xml_escape(title)
    ));

    // Gridlines & ticks (5 ticks)
    for i in 0..=4 {
        let frac = (i as f64) / 4.0;
        let yv = ymin + frac * (ymax - ymin);
        let yp = map_y(yv);
        out.push_str(&format!(
            r##"<line x1="{ml:.1}" y1="{yp:.1}" x2="{:.1}" y2="{yp:.1}" stroke="#e5e7eb" stroke-width="1"/>
<text x="{:.1}" y="{:.1}" text-anchor="end" font-size="10" fill="#4b5563">{:.3}</text>
"##,
            ml + pw,
            ml - 6.0,
            yp + 3.5,
            yv
        ));

        let xv = xmin + frac * (xmax - xmin);
        let xp = map_x(xv);
        out.push_str(&format!(
            r##"<line x1="{xp:.1}" y1="{mt:.1}" x2="{xp:.1}" y2="{:.1}" stroke="#e5e7eb" stroke-width="1"/>
<text x="{xp:.1}" y="{:.1}" text-anchor="middle" font-size="10" fill="#4b5563">{:.2}</text>
"##,
            mt + ph,
            mt + ph + 16.0,
            xv
        ));
    }

    // Axes box
    out.push_str(&format!(
        r##"<rect x="{ml:.1}" y="{mt:.1}" width="{pw:.1}" height="{ph:.1}" fill="none" stroke="#374151" stroke-width="1.2"/>
<text x="{:.1}" y="{:.1}" text-anchor="middle" font-size="11" fill="#1f2937">{}</text>
<text x="16" y="{:.1}" text-anchor="middle" font-size="11" fill="#1f2937" transform="rotate(-90 16 {:.1})">{}</text>
"##,
        ml + pw * 0.5,
        h - 14.0,
        xml_escape(x_label),
        mt + ph * 0.5,
        mt + ph * 0.5,
        xml_escape(y_label)
    ));

    // Series polylines & markers
    for s in series {
        if s.points.is_empty() {
            continue;
        }
        let mut pts = String::new();
        for &(x, y) in &s.points {
            if x.is_finite() && y.is_finite() {
                pts.push_str(&format!("{:.1},{:.1} ", map_x(x), map_y(y)));
            }
        }
        let dash = if s.dashed {
            r#" stroke-dasharray="5,4""#
        } else {
            ""
        };
        out.push_str(&format!(
            r#"<polyline fill="none" stroke="{}" stroke-width="2"{} points="{}"/>
"#,
            s.color,
            dash,
            pts.trim()
        ));
        for &(x, y) in &s.points {
            if x.is_finite() && y.is_finite() {
                out.push_str(&format!(
                    r#"<circle cx="{:.1}" cy="{:.1}" r="2.8" fill="{}"/>
"#,
                    map_x(x),
                    map_y(y),
                    s.color
                ));
            }
        }
    }

    // Legend (top-left inside plot)
    let mut ly = mt + 14.0;
    for s in series {
        out.push_str(&format!(
            r##"<line x1="{:.1}" y1="{ly:.1}" x2="{:.1}" y2="{ly:.1}" stroke="{}" stroke-width="2.5"/>
<text x="{:.1}" y="{:.1}" font-size="10" fill="#111827">{}</text>
"##,
            ml + 10.0,
            ml + 26.0,
            s.color,
            ml + 32.0,
            ly + 3.5,
            xml_escape(s.label)
        ));
        ly += 15.0;
    }

    out.push_str("</svg>\n");
    out
}

pub fn render_bar_svg(title: &str, y_label: &str, bars: &[(&str, f64, &str)]) -> String {
    let w = 680.0_f64;
    let h = 400.0_f64;
    let ml = 72.0_f64;
    let mr = 24.0_f64;
    let mt = 48.0_f64;
    let mb = 72.0_f64;
    let pw = w - ml - mr;
    let ph = h - mt - mb;

    let mut ymax = bars
        .iter()
        .map(|b| b.1)
        .fold(0.0_f64, f64::max)
        .max(1e-9);
    ymax *= 1.12;

    let mut out = String::with_capacity(3072);
    out.push_str(&format!(
        r##"<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}" font-family="system-ui,-apple-system,sans-serif">
<rect width="{w}" height="{h}" fill="#ffffff"/>
<text x="{:.1}" y="26" text-anchor="middle" font-size="14" font-weight="600" fill="#111827">{}</text>
"##,
        w * 0.5,
        xml_escape(title)
    ));

    for i in 0..=4 {
        let yv = ymax * (i as f64) / 4.0;
        let yp = mt + ph - (yv / ymax) * ph;
        out.push_str(&format!(
            r##"<line x1="{ml:.1}" y1="{yp:.1}" x2="{:.1}" y2="{yp:.1}" stroke="#e5e7eb" stroke-width="1"/>
<text x="{:.1}" y="{:.1}" text-anchor="end" font-size="10" fill="#4b5563">{:.4}</text>
"##,
            ml + pw,
            ml - 6.0,
            yp + 3.5,
            yv
        ));
    }

    out.push_str(&format!(
        r##"<rect x="{ml:.1}" y="{mt:.1}" width="{pw:.1}" height="{ph:.1}" fill="none" stroke="#374151" stroke-width="1.2"/>
<text x="16" y="{:.1}" text-anchor="middle" font-size="11" fill="#1f2937" transform="rotate(-90 16 {:.1})">{}</text>
"##,
        mt + ph * 0.5,
        mt + ph * 0.5,
        xml_escape(y_label)
    ));

    let n = bars.len().max(1) as f64;
    let slot_w = pw / n;
    let bar_w = slot_w * 0.56;
    for (idx, &(label, val, color)) in bars.iter().enumerate() {
        let bx = ml + (idx as f64 + 0.5) * slot_w - bar_w * 0.5;
        let bh = (val.max(0.0) / ymax) * ph;
        let by = mt + ph - bh;
        out.push_str(&format!(
            r##"<rect x="{bx:.1}" y="{by:.1}" width="{bar_w:.1}" height="{bh:.1}" fill="{color}"/>
<text x="{:.1}" y="{:.1}" text-anchor="middle" font-size="10" fill="#111827">{:.4}</text>
<text x="{:.1}" y="{:.1}" text-anchor="middle" font-size="10" fill="#374151">{}</text>
"##,
            bx + bar_w * 0.5,
            by - 5.0,
            val,
            bx + bar_w * 0.5,
            mt + ph + 18.0,
            xml_escape(label)
        ));
    }

    out.push_str("</svg>\n");
    out
}

pub fn write_gallery_html(out_dir: &Path, svg_files: &[(&str, &str)]) -> std::io::Result<()> {
    let mut html = String::from(
        r#"<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="utf-8"/>
<title>Day 014d — CPPI, TIPP, OBPI &amp; Risiko Gap Eksak</title>
<style>
body{font-family:system-ui,-apple-system,sans-serif;max-width:1180px;margin:24px auto;padding:0 16px;background:#f9fafb;color:#111827}
h1{font-size:1.5rem;margin-bottom:6px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(520px,1fr));gap:18px;margin-top:18px}
.card{background:#fff;border:1px solid #e5e7eb;border-radius:8px;padding:12px}
.card h2{font-size:.95rem;margin:0 0 8px 0;color:#1f2937}
.card img{width:100%;height:auto;display:block}
</style>
</head>
<body>
<h1>Day 014d — Asuransi Portofolio Dinamis (CPPI, TIPP, OBPI) &amp; Risiko Gap Eksak</h1>
<p>Galeri 14 grafik SVG (data sintetis, Rust murni).</p>
<div class="grid">
"#,
    );
    for &(rel_path, caption) in svg_files {
        html.push_str(&format!(
            "<div class=\"card\"><h2>{}</h2><img src=\"{}\" alt=\"{}\"/></div>\n",
            xml_escape(caption),
            rel_path,
            xml_escape(caption)
        ));
    }
    html.push_str("</div>\n</body>\n</html>\n");
    fs::write(out_dir.join("cppi_gallery.html"), html)
}
