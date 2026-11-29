use crate::model::{N_BUILDINGS, N_ZONES, ZONES};
use crate::stats::escape_xml;

pub fn validate_svg_xml(s: &str) -> Result<(), &'static str> {
    if s.len() > 30_720 {
        return Err("oversize_30kb");
    }
    if !s.starts_with("<?xml") || !s.contains("<svg ") || !s.trim_end().ends_with("</svg>") {
        return Err("missing_svg_wrapper");
    }
    let open_lt = s.bytes().filter(|&b| b == b'<').count();
    let close_gt = s.bytes().filter(|&b| b == b'>').count();
    if open_lt == 0 || open_lt != close_gt {
        return Err("unbalanced_angle_brackets");
    }
    Ok(())
}

pub fn render_xy(
    title: &str,
    subtitle: &str,
    x_label: &str,
    y_label: &str,
    series: &[(&str, &str, &[f64])],
    ref_y: Option<(f64, &str)>,
) -> String {
    let w = 720.0_f64;
    let h = 380.0_f64;
    let ml = 58.0_f64;
    let mr = 18.0_f64;
    let mt = 50.0_f64;
    let mb = 52.0_f64;
    let pw = w - ml - mr;
    let ph = h - mt - mb;

    let mut y_min = f64::INFINITY;
    let mut y_max = f64::NEG_INFINITY;
    let mut max_n = 1usize;
    for &(_, _, ys) in series {
        if ys.len() > max_n { max_n = ys.len(); }
        for &v in ys {
            if v < y_min { y_min = v; }
            if v > y_max { y_max = v; }
        }
    }
    if let Some((ry, _)) = ref_y {
        if ry < y_min { y_min = ry; }
        if ry > y_max { y_max = ry; }
    }
    if !y_min.is_finite() || !y_max.is_finite() {
        y_min = 0.0;
        y_max = 1.0;
    }
    if (y_max - y_min).abs() < 1e-9 {
        y_min -= 1.0;
        y_max += 1.0;
    }
    let pad = 0.06 * (y_max - y_min);
    y_min -= pad;
    y_max += pad;

    let mut svg = String::with_capacity(4096);
    svg.push_str(&format!(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{}\" height=\"{}\" viewBox=\"0 0 {} {}\">\n",
        w as i32, h as i32, w as i32, h as i32
    ));
    svg.push_str("<rect width=\"100%\" height=\"100%\" fill=\"#ffffff\"/>\n");
    svg.push_str(&format!(
        "<text x=\"{}\" y=\"22\" font-family=\"sans-serif\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">{}</text>\n",
        ml as i32, escape_xml(title)
    ));
    svg.push_str(&format!(
        "<text x=\"{}\" y=\"38\" font-family=\"sans-serif\" font-size=\"10.5\" fill=\"#475569\">{}</text>\n",
        ml as i32, escape_xml(subtitle)
    ));
    svg.push_str(&format!(
        "<rect x=\"{:.1}\" y=\"{:.1}\" width=\"{:.1}\" height=\"{:.1}\" fill=\"#f8fafc\" stroke=\"#cbd5e1\"/>\n",
        ml, mt, pw, ph
    ));

    for k in 0..=4 {
        let frac = (k as f64) / 4.0;
        let gy = mt + ph * (1.0 - frac);
        let gv = y_min + frac * (y_max - y_min);
        svg.push_str(&format!(
            "<line x1=\"{:.1}\" y1=\"{:.1}\" x2=\"{:.1}\" y2=\"{:.1}\" stroke=\"#e2e8f0\" stroke-width=\"1\"/>\n",
            ml, gy, ml + pw, gy
        ));
        svg.push_str(&format!(
            "<text x=\"{:.1}\" y=\"{:.1}\" text-anchor=\"end\" font-family=\"sans-serif\" font-size=\"9.5\" fill=\"#475569\">{:.1}</text>\n",
            ml - 5.0, gy + 3.0, gv
        ));
    }

    if let Some((ry, rlabel)) = ref_y {
        let py = mt + ph * (1.0 - (ry - y_min) / (y_max - y_min));
        svg.push_str(&format!(
            "<line x1=\"{:.1}\" y1=\"{:.1}\" x2=\"{:.1}\" y2=\"{:.1}\" stroke=\"#dc2626\" stroke-width=\"1.2\" stroke-dasharray=\"5,4\"/>\n",
            ml, py, ml + pw, py
        ));
        svg.push_str(&format!(
            "<text x=\"{:.1}\" y=\"{:.1}\" text-anchor=\"end\" font-family=\"sans-serif\" font-size=\"9\" fill=\"#dc2626\">{}</text>\n",
            ml + pw - 4.0, py - 4.0, escape_xml(rlabel)
        ));
    }

    for (si, &(name, color, ys)) in series.iter().enumerate() {
        if ys.is_empty() { continue; }
        let stride = (ys.len() / 168).max(1);
        let mut d = String::with_capacity(ys.len() * 10);
        let mut first = true;
        let denom = (ys.len() - 1).max(1) as f64;
        for (i, &v) in ys.iter().enumerate() {
            if i % stride != 0 && i + 1 != ys.len() { continue; }
            let px = ml + pw * ((i as f64) / denom);
            let py = mt + ph * (1.0 - (v - y_min) / (y_max - y_min));
            d.push_str(&format!("{}{:.1},{:.1}", if first { "M" } else { " L" }, px, py));
            first = false;
        }
        svg.push_str(&format!(
            "<path d=\"{}\" fill=\"none\" stroke=\"{}\" stroke-width=\"1.8\"/>\n",
            d, color
        ));
        let lx = ml + 12.0 + ((si as f64) * 145.0);
        let ly = h - 12.0;
        svg.push_str(&format!(
            "<rect x=\"{:.1}\" y=\"{:.1}\" width=\"10\" height=\"3\" fill=\"{}\"/><text x=\"{:.1}\" y=\"{:.1}\" font-family=\"sans-serif\" font-size=\"9.5\" fill=\"#1e293b\">{}</text>\n",
            lx, ly - 5.0, color, lx + 14.0, ly - 1.5, escape_xml(name)
        ));
    }

    svg.push_str(&format!(
        "<text x=\"{:.1}\" y=\"{:.1}\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#334155\">{}</text>\n",
        ml + pw * 0.5, mt + ph + 22.0, escape_xml(x_label)
    ));
    svg.push_str(&format!(
        "<text x=\"15\" y=\"{:.1}\" transform=\"rotate(-90 15 {:.1})\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#334155\">{}</text>\n",
        mt + ph * 0.5, mt + ph * 0.5, escape_xml(y_label)
    ));
    svg.push_str("</svg>\n");
    svg
}

pub fn render_bars(title: &str, subtitle: &str, y_label: &str, items: &[(&str, f64, &str)]) -> String {
    let w = 680.0_f64;
    let h = 360.0_f64;
    let ml = 62.0_f64;
    let mr = 20.0_f64;
    let mt = 52.0_f64;
    let mb = 58.0_f64;
    let pw = w - ml - mr;
    let ph = h - mt - mb;

    let mut y_max = items.iter().map(|x| x.1).fold(0.0_f64, f64::max);
    if y_max <= 1e-9 { y_max = 1.0; }
    y_max *= 1.12;

    let mut svg = String::with_capacity(2500);
    svg.push_str(&format!(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{}\" height=\"{}\" viewBox=\"0 0 {} {}\">\n",
        w as i32, h as i32, w as i32, h as i32
    ));
    svg.push_str("<rect width=\"100%\" height=\"100%\" fill=\"#ffffff\"/>\n");
    svg.push_str(&format!(
        "<text x=\"{}\" y=\"22\" font-family=\"sans-serif\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">{}</text>\n",
        ml as i32, escape_xml(title)
    ));
    svg.push_str(&format!(
        "<text x=\"{}\" y=\"38\" font-family=\"sans-serif\" font-size=\"10.5\" fill=\"#475569\">{}</text>\n",
        ml as i32, escape_xml(subtitle)
    ));
    svg.push_str(&format!(
        "<rect x=\"{:.1}\" y=\"{:.1}\" width=\"{:.1}\" height=\"{:.1}\" fill=\"#f8fafc\" stroke=\"#cbd5e1\"/>\n",
        ml, mt, pw, ph
    ));

    let n = items.len().max(1) as f64;
    let slot = pw / n;
    let bw = slot * 0.62;
    for (idx, &(lbl, val, col)) in items.iter().enumerate() {
        let bh = (val.max(0.0) / y_max) * ph;
        let bx = ml + (idx as f64) * slot + (slot - bw) * 0.5;
        let by = mt + ph - bh;
        svg.push_str(&format!(
            "<rect x=\"{:.1}\" y=\"{:.1}\" width=\"{:.1}\" height=\"{:.1}\" fill=\"{}\" rx=\"2\"/>\n",
            bx, by, bw, bh, col
        ));
        svg.push_str(&format!(
            "<text x=\"{:.1}\" y=\"{:.1}\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"9.5\" fill=\"#0f172a\">{:.1}</text>\n",
            bx + bw * 0.5, (by - 4.0).max(mt + 10.0), val
        ));
        svg.push_str(&format!(
            "<text x=\"{:.1}\" y=\"{:.1}\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#334155\">{}</text>\n",
            bx + bw * 0.5, mt + ph + 16.0, escape_xml(lbl)
        ));
    }
    svg.push_str(&format!(
        "<text x=\"16\" y=\"{:.1}\" transform=\"rotate(-90 16 {:.1})\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#334155\">{}</text>\n",
        mt + ph * 0.5, mt + ph * 0.5, escape_xml(y_label)
    ));
    svg.push_str("</svg>\n");
    svg
}

pub fn render_heatmap(
    title: &str,
    subtitle: &str,
    row_labels: &[&str],
    col_labels: &[&str],
    matrix: &[Vec<f64>],
    low_is_good: bool,
) -> String {
    let w = 680.0_f64;
    let h = 380.0_f64;
    let ml = 92.0_f64;
    let mr = 24.0_f64;
    let mt = 54.0_f64;
    let mb = 52.0_f64;
    let pw = w - ml - mr;
    let ph = h - mt - mb;

    let mut vmin = f64::INFINITY;
    let mut vmax = f64::NEG_INFINITY;
    for row in matrix {
        for &v in row {
            if v < vmin { vmin = v; }
            if v > vmax { vmax = v; }
        }
    }
    if (vmax - vmin).abs() < 1e-12 { vmax = vmin + 1.0; }

    let nr = row_labels.len().max(1) as f64;
    let nc = col_labels.len().max(1) as f64;
    let cw = pw / nc;
    let ch = ph / nr;

    let mut svg = String::with_capacity(3500);
    svg.push_str(&format!(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{}\" height=\"{}\" viewBox=\"0 0 {} {}\">\n",
        w as i32, h as i32, w as i32, h as i32
    ));
    svg.push_str("<rect width=\"100%\" height=\"100%\" fill=\"#ffffff\"/>\n");
    svg.push_str(&format!(
        "<text x=\"20\" y=\"22\" font-family=\"sans-serif\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">{}</text>\n",
        escape_xml(title)
    ));
    svg.push_str(&format!(
        "<text x=\"20\" y=\"38\" font-family=\"sans-serif\" font-size=\"10.5\" fill=\"#475569\">{}</text>\n",
        escape_xml(subtitle)
    ));

    for (ri, rlbl) in row_labels.iter().enumerate() {
        let y = mt + (ri as f64) * ch;
        svg.push_str(&format!(
            "<text x=\"{:.1}\" y=\"{:.1}\" text-anchor=\"end\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#1e293b\">{}</text>\n",
            ml - 6.0, y + ch * 0.55, escape_xml(rlbl)
        ));
        for (ci, _) in col_labels.iter().enumerate() {
            let v = matrix[ri][ci];
            let t = ((v - vmin) / (vmax - vmin)).clamp(0.0, 1.0);
            let frac = if low_is_good { t } else { 1.0 - t };
            let r = (34.0 + 205.0 * frac) as u8;
            let g = (180.0 - 110.0 * frac) as u8;
            let b = (110.0 - 65.0 * frac) as u8;
            let x = ml + (ci as f64) * cw;
            svg.push_str(&format!(
                "<rect x=\"{:.1}\" y=\"{:.1}\" width=\"{:.1}\" height=\"{:.1}\" fill=\"rgb({},{},{})\" stroke=\"#ffffff\"/>\n",
                x, y, cw, ch, r, g, b
            ));
            let text_col = if frac > 0.58 { "#ffffff" } else { "#0f172a" };
            svg.push_str(&format!(
                "<text x=\"{:.1}\" y=\"{:.1}\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"9.5\" fill=\"{}\">{:.1}</text>\n",
                x + cw * 0.5, y + ch * 0.55, text_col, v
            ));
        }
    }
    for (ci, clbl) in col_labels.iter().enumerate() {
        let x = ml + (ci as f64) * cw + cw * 0.5;
        svg.push_str(&format!(
            "<text x=\"{:.1}\" y=\"{:.1}\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#1e293b\">{}</text>\n",
            x, mt + ph + 18.0, escape_xml(clbl)
        ));
    }
    svg.push_str("</svg>\n");
    svg
}

pub fn render_campus_schematic(
    title: &str,
    subtitle: &str,
    zone_dh: &[f64; N_ZONES],
    zone_max_c: &[f64; N_ZONES],
) -> String {
    let w = 740.0_f64;
    let h = 380.0_f64;
    let vmax = zone_dh.iter().copied().fold(1.0_f64, f64::max).max(1.0);
    let b_names = ["B0 NorthWing", "B1 CentralLab", "B2 SouthHall"];

    let mut svg = String::with_capacity(4200);
    svg.push_str(&format!(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{}\" height=\"{}\" viewBox=\"0 0 {} {}\">\n",
        w as i32, h as i32, w as i32, h as i32
    ));
    svg.push_str("<rect width=\"100%\" height=\"100%\" fill=\"#ffffff\"/>\n");
    svg.push_str(&format!(
        "<text x=\"20\" y=\"24\" font-family=\"sans-serif\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">{}</text>\n",
        escape_xml(title)
    ));
    svg.push_str(&format!(
        "<text x=\"20\" y=\"40\" font-family=\"sans-serif\" font-size=\"10.5\" fill=\"#475569\">{}</text>\n",
        escape_xml(subtitle)
    ));

    // Walkway coupling lines between shelter hubs Z00 -> Z04 -> Z08
    svg.push_str("<path d=\"M 135 128 L 370 128 L 605 128\" fill=\"none\" stroke=\"#64748b\" stroke-width=\"2\" stroke-dasharray=\"6,4\"/>\n");

    for b in 0..N_BUILDINGS {
        let bx = 24.0 + (b as f64) * 238.0;
        let by = 58.0;
        let bw = 216.0;
        let bh = 295.0;
        svg.push_str(&format!(
            "<rect x=\"{:.1}\" y=\"{:.1}\" width=\"{:.1}\" height=\"{:.1}\" fill=\"#f1f5f9\" stroke=\"#94a3b8\" rx=\"8\"/>\n",
            bx, by, bw, bh
        ));
        svg.push_str(&format!(
            "<text x=\"{:.1}\" y=\"{:.1}\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"11\" font-weight=\"bold\" fill=\"#1e293b\">{}</text>\n",
            bx + bw * 0.5, by + 18.0, b_names[b]
        ));
        for k in 0..4 {
            let zi = b * 4 + k;
            let zx = bx + 14.0;
            let zy = by + 30.0 + (k as f64) * 64.0;
            let zw = bw - 28.0;
            let zh = 54.0;
            let frac = (zone_dh[zi] / vmax).clamp(0.0, 1.0);
            let r = (45.0 + 195.0 * frac) as u8;
            let g = (185.0 - 115.0 * frac) as u8;
            let bl = (120.0 - 70.0 * frac) as u8;
            let stroke = if ZONES[zi].is_shelter { "#0284c7" } else { "#475569" };
            let sw = if ZONES[zi].is_shelter { "2.4" } else { "1" };
            svg.push_str(&format!(
                "<rect x=\"{:.1}\" y=\"{:.1}\" width=\"{:.1}\" height=\"{:.1}\" fill=\"rgb({},{},{})\" stroke=\"{}\" stroke-width=\"{}\" rx=\"5\"/>\n",
                zx, zy, zw, zh, r, g, bl, stroke, sw
            ));
            let tc = if frac > 0.55 { "#ffffff" } else { "#0f172a" };
            let tag = if ZONES[zi].is_shelter { " [SHELTER]" } else { "" };
            svg.push_str(&format!(
                "<text x=\"{:.1}\" y=\"{:.1}\" font-family=\"sans-serif\" font-size=\"10.5\" font-weight=\"bold\" fill=\"{}\">{}{}</text>\n",
                zx + 8.0, zy + 20.0, tc, ZONES[zi].code, tag
            ));
            svg.push_str(&format!(
                "<text x=\"{:.1}\" y=\"{:.1}\" font-family=\"sans-serif\" font-size=\"9.5\" fill=\"{}\">Max {:.1}C | DH {:.1}</text>\n",
                zx + 8.0, zy + 38.0, tc, zone_max_c[zi], zone_dh[zi]
            ));
        }
    }
    svg.push_str("</svg>\n");
    svg
}
