//! Deterministic integer-formatted XML SVG renderer (<= 15 KB per SVG).

use crate::stats::{clamp64, fmt_fp2, fp_mul_div, max64, FP_SCALE};

const PALETTE: [&str; 5] = ["#0b6e4f", "#2a9d8f", "#264653", "#e76f51", "#f4a261"];

pub fn escape_xml(s: &str) -> String {
    let mut out = String::with_capacity(s.len());
    for c in s.chars() {
        match c {
            '&' => out.push_str("&amp;"),
            '<' => out.push_str("&lt;"),
            '>' => out.push_str("&gt;"),
            '"' => out.push_str("&quot;"),
            _ => out.push(c),
        }
    }
    out
}

pub fn validate_svg_xml(s: &str) -> bool {
    s.starts_with("<?xml") && s.contains("<svg ") && s.contains("</svg>") && s.len() <= 15360
}

pub fn render_bar_svg(
    title: &str,
    subtitle: &str,
    labels: &[&str],
    vals_fp: &[i64],
    unit: &str,
) -> String {
    let (w, h, pad_l, pad_r, pad_t, pad_b) = (640i64, 320i64, 64i64, 24i64, 52i64, 48i64);
    let plot_w = w - pad_l - pad_r;
    let plot_h = h - pad_t - pad_b;
    let mut max_v = FP_SCALE;
    for &v in vals_fp {
        if v > max_v {
            max_v = v;
        }
    }
    if max_v <= 0 {
        max_v = FP_SCALE;
    }

    let mut sb = String::with_capacity(2048);
    use std::fmt::Write;
    sb.push_str("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    let _ = writeln!(sb, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">");
    let _ = writeln!(sb, "<rect width=\"{w}\" height=\"{h}\" fill=\"#f8fafc\"/>");
    let _ = writeln!(sb, "<text x=\"20\" y=\"24\" font-family=\"monospace\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">{}</text>", escape_xml(title));
    let _ = writeln!(sb, "<text x=\"20\" y=\"42\" font-family=\"monospace\" font-size=\"11\" fill=\"#475569\">{} ({})</text>", escape_xml(subtitle), escape_xml(unit));
    let _ = writeln!(sb, "<line x1=\"{pad_l}\" y1=\"{}\" x2=\"{}\" y2=\"{}\" stroke=\"#334155\" stroke-width=\"1\"/>", pad_t + plot_h, pad_l + plot_w, pad_t + plot_h);

    let n = labels.len() as i64;
    if n > 0 {
        let slot = plot_w / n;
        let bar_w = (slot * 65 / 100).max(8);
        for (i, lbl) in labels.iter().enumerate() {
            let v = max64(0, vals_fp[i]);
            let bh = fp_mul_div(v, plot_h, max_v).min(plot_h);
            let x = pad_l + (i as i64) * slot + (slot - bar_w) / 2;
            let y = pad_t + plot_h - bh;
            let col = PALETTE[i % PALETTE.len()];
            let _ = writeln!(
                sb,
                "<rect x=\"{x}\" y=\"{y}\" width=\"{bar_w}\" height=\"{bh}\" fill=\"{col}\"/>"
            );
            let _ = writeln!(sb, "<text x=\"{}\" y=\"{}\" font-family=\"monospace\" font-size=\"10\" text-anchor=\"middle\" fill=\"#1e293b\">{}</text>", x + bar_w / 2, pad_t + plot_h + 16, escape_xml(lbl));
            let _ = writeln!(sb, "<text x=\"{}\" y=\"{}\" font-family=\"monospace\" font-size=\"9\" text-anchor=\"middle\" fill=\"#334155\">{}</text>", x + bar_w / 2, max64(pad_t + 10, y - 4), fmt_fp2(v));
        }
    }
    sb.push_str("</svg>\n");
    sb
}

pub fn render_series_svg(title: &str, subtitle: &str, series: &[&[i64]], names: &[&str]) -> String {
    let (w, h, pad_l, pad_r, pad_t, pad_b) = (640i64, 320i64, 64i64, 24i64, 52i64, 42i64);
    let plot_w = w - pad_l - pad_r;
    let plot_h = h - pad_t - pad_b;
    let mut max_v = FP_SCALE;
    for s in series {
        for &v in *s {
            if v > max_v {
                max_v = v;
            }
        }
    }
    let mut sb = String::with_capacity(3072);
    use std::fmt::Write;
    sb.push_str("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    let _ = writeln!(sb, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">");
    let _ = writeln!(sb, "<rect width=\"{w}\" height=\"{h}\" fill=\"#f8fafc\"/>");
    let _ = writeln!(sb, "<text x=\"20\" y=\"24\" font-family=\"monospace\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">{}</text>", escape_xml(title));
    let _ = writeln!(sb, "<text x=\"20\" y=\"42\" font-family=\"monospace\" font-size=\"11\" fill=\"#475569\">{}</text>", escape_xml(subtitle));
    let _ = writeln!(sb, "<rect x=\"{pad_l}\" y=\"{pad_t}\" width=\"{plot_w}\" height=\"{plot_h}\" fill=\"#ffffff\" stroke=\"#cbd5e1\"/>");

    for (si, s) in series.iter().enumerate() {
        if s.len() < 2 {
            continue;
        }
        let col = PALETTE[si % PALETTE.len()];
        let _ = write!(
            sb,
            "<polyline fill=\"none\" stroke=\"{col}\" stroke-width=\"2\" points=\""
        );
        let denom = (s.len() - 1) as i64;
        for (i, &v) in s.iter().enumerate() {
            let x = pad_l + ((i as i64) * plot_w) / denom;
            let y = pad_t + plot_h - fp_mul_div(clamp64(v, 0, max_v), plot_h, max_v);
            if i > 0 {
                sb.push(' ');
            }
            let _ = write!(sb, "{x},{y}");
        }
        sb.push_str("\"/>\n");
        if si < names.len() {
            let _ = writeln!(sb, "<text x=\"{}\" y=\"{}\" font-family=\"monospace\" font-size=\"10\" fill=\"{col}\">{}</text>", pad_l + 10 + (si as i64) * 120, h - 14, escape_xml(names[si]));
        }
    }
    sb.push_str("</svg>\n");
    sb
}

pub fn render_heatmap_svg(
    title: &str,
    subtitle: &str,
    row_labels: &[&str],
    col_labels: &[&str],
    grid: &[Vec<i64>],
    min_v: i64,
    max_v: i64,
) -> String {
    let (w, h, pad_l, pad_t) = (640i64, 360i64, 88i64, 60i64);
    let cell_w = if col_labels.is_empty() {
        92
    } else {
        (w - pad_l - 24) / (col_labels.len() as i64)
    };
    let cell_h = if row_labels.is_empty() {
        46
    } else {
        (h - pad_t - 36) / (row_labels.len() as i64)
    };
    let mut sb = String::with_capacity(3072);
    use std::fmt::Write;
    sb.push_str("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    let _ = writeln!(sb, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{w}\" height=\"{h}\" viewBox=\"0 0 {w} {h}\">");
    let _ = writeln!(sb, "<rect width=\"{w}\" height=\"{h}\" fill=\"#f8fafc\"/>");
    let _ = writeln!(sb, "<text x=\"20\" y=\"24\" font-family=\"monospace\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">{}</text>", escape_xml(title));
    let _ = writeln!(sb, "<text x=\"20\" y=\"42\" font-family=\"monospace\" font-size=\"11\" fill=\"#475569\">{}</text>", escape_xml(subtitle));

    let span = max64(1, max_v - min_v);
    for (c, cl) in col_labels.iter().enumerate() {
        let _ = writeln!(sb, "<text x=\"{}\" y=\"{}\" font-family=\"monospace\" font-size=\"10\" text-anchor=\"middle\" fill=\"#1e293b\">{}</text>", pad_l + (c as i64) * cell_w + cell_w / 2, pad_t - 6, escape_xml(cl));
    }
    for (r, rl) in row_labels.iter().enumerate() {
        let _ = writeln!(sb, "<text x=\"{}\" y=\"{}\" font-family=\"monospace\" font-size=\"10\" text-anchor=\"end\" fill=\"#1e293b\">{}</text>", pad_l - 8, pad_t + (r as i64) * cell_h + cell_h / 2 + 4, escape_xml(rl));
        for c in 0..col_labels.len() {
            let v = grid[r][c];
            let t = clamp64(fp_mul_div(v - min_v, 255, span), 0, 255);
            let red = 230 - t * 170 / 255;
            let grn = 90 + t * 120 / 255;
            let blu = 90 + t * 40 / 255;
            let x = pad_l + (c as i64) * cell_w;
            let y = pad_t + (r as i64) * cell_h;
            let _ = writeln!(sb, "<rect x=\"{x}\" y=\"{y}\" width=\"{cell_w}\" height=\"{cell_h}\" fill=\"rgb({red},{grn},{blu})\" stroke=\"#ffffff\"/>");
            let _ = writeln!(sb, "<text x=\"{}\" y=\"{}\" font-family=\"monospace\" font-size=\"10\" text-anchor=\"middle\" fill=\"#0f172a\">{}</text>", x + cell_w / 2, y + cell_h / 2 + 4, fmt_fp2(v));
        }
    }
    sb.push_str("</svg>\n");
    sb
}
