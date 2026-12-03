use std::fs;
use std::path::Path;

fn r2(v: f64) -> String {
    format!("{:.2}", v)
}

fn xml_escape(s: &str) -> String {
    s.replace('&', "&amp;")
        .replace('<', "&lt;")
        .replace('>', "&gt;")
        .replace('"', "&quot;")
}

pub struct Series<'a> {
    pub label: &'a str,
    pub xs: &'a [f64],
    pub ys: &'a [f64],
    pub color: &'a str,
    pub dash: Option<&'a str>,
}

pub fn line_chart_svg(title: &str, xlab: &str, ylab: &str, series: &[Series<'_>]) -> String {
    let width = 640.0;
    let height = 360.0;
    let pad_l = 65.0;
    let pad_r = 25.0;
    let pad_t = 40.0;
    let pad_b = 50.0;
    let pw = width - pad_l - pad_r;
    let ph = height - pad_t - pad_b;

    let mut xmin = f64::INFINITY;
    let mut xmax = f64::NEG_INFINITY;
    let mut ymin = f64::INFINITY;
    let mut ymax = f64::NEG_INFINITY;
    for s in series {
        for &x in s.xs {
            if x < xmin {
                xmin = x;
            }
            if x > xmax {
                xmax = x;
            }
        }
        for &y in s.ys {
            if y < ymin {
                ymin = y;
            }
            if y > ymax {
                ymax = y;
            }
        }
    }
    if (xmax - xmin).abs() < 1e-12 {
        xmax += 1.0;
    }
    if (ymax - ymin).abs() < 1e-12 {
        ymax += 1.0;
    }

    let sx = |x: f64| pad_l + (x - xmin) / (xmax - xmin) * pw;
    let sy = |y: f64| pad_t + ph - (y - ymin) / (ymax - ymin) * ph;

    let mut lines = Vec::new();
    lines.push(r#"<?xml version="1.0" encoding="UTF-8"?>"#.to_string());
    lines.push(format!(
        r#"<svg xmlns="http://www.w3.org/2000/svg" width="640" height="360" viewBox="0 0 640 360">"#
    ));
    lines.push(r##"<rect width="640" height="360" fill="#ffffff"/>"##.to_string());
    lines.push(format!(
        r##"<text x="320" y="24" text-anchor="middle" font-family="sans-serif" font-size="14" font-weight="bold" fill="#111827">{}</text>"##,
        xml_escape(title)
    ));

    for i in 0..5 {
        let frac = (i as f64) / 4.0;
        let yv = ymin + frac * (ymax - ymin);
        let yp = sy(yv);
        lines.push(format!(
            r##"<line x1="{}" y1="{}" x2="{}" y2="{}" stroke="#e5e7eb" stroke-width="1"/>"##,
            r2(pad_l),
            r2(yp),
            r2(pad_l + pw),
            r2(yp)
        ));
        lines.push(format!(
            r##"<text x="{}" y="{}" text-anchor="end" font-family="sans-serif" font-size="10" fill="#4b5563">{:.3}</text>"##,
            r2(pad_l - 8.0), r2(yp + 4.0), yv
        ));
        let xv = xmin + frac * (xmax - xmin);
        let xp = sx(xv);
        lines.push(format!(
            r##"<line x1="{}" y1="{}" x2="{}" y2="{}" stroke="#e5e7eb" stroke-width="1"/>"##,
            r2(xp),
            r2(pad_t),
            r2(xp),
            r2(pad_t + ph)
        ));
        lines.push(format!(
            r##"<text x="{}" y="{}" text-anchor="middle" font-family="sans-serif" font-size="10" fill="#4b5563">{:.2}</text>"##,
            r2(xp), r2(pad_t + ph + 16.0), xv
        ));
    }

    lines.push(format!(
        r##"<rect x="{}" y="{}" width="{}" height="{}" fill="none" stroke="#9ca3af" stroke-width="1"/>"##,
        r2(pad_l), r2(pad_t), r2(pw), r2(ph)
    ));
    lines.push(format!(
        r##"<text x="{}" y="{}" text-anchor="middle" font-family="sans-serif" font-size="11" fill="#374151">{}</text>"##,
        r2(pad_l + pw / 2.0), r2(height - 10.0), xml_escape(xlab)
    ));
    lines.push(format!(
        r##"<text x="16" y="{}" text-anchor="middle" font-family="sans-serif" font-size="11" fill="#374151" transform="rotate(-90 16 {})">{}</text>"##,
        r2(pad_t + ph / 2.0), r2(pad_t + ph / 2.0), xml_escape(ylab)
    ));

    for (idx, s) in series.iter().enumerate() {
        let pts: Vec<String> =
            s.xs.iter()
                .zip(s.ys.iter())
                .map(|(&x, &y)| format!("{},{}", r2(sx(x)), r2(sy(y))))
                .collect();
        let dash_attr = match s.dash {
            Some(d) => format!(r#" stroke-dasharray="{}""#, d),
            None => String::new(),
        };
        lines.push(format!(
            r#"<polyline fill="none" stroke="{}" stroke-width="2"{} points="{}"/>"#,
            s.color,
            dash_attr,
            pts.join(" ")
        ));
        let lx = pad_l + 10.0 + (idx as f64) * 145.0;
        let ly = pad_t + 16.0;
        lines.push(format!(
            r#"<line x1="{}" y1="{}" x2="{}" y2="{}" stroke="{}" stroke-width="2"{}/>"#,
            r2(lx),
            r2(ly - 4.0),
            r2(lx + 18.0),
            r2(ly - 4.0),
            s.color,
            dash_attr
        ));
        lines.push(format!(
            r##"<text x="{}" y="{}" font-family="sans-serif" font-size="10" fill="#111827">{}</text>"##,
            r2(lx + 24.0), r2(ly), xml_escape(s.label)
        ));
    }

    lines.push("</svg>".to_string());
    lines.join("\n")
}

pub fn write_svg(out_dir: &Path, name: &str, content: &str) -> String {
    fs::write(out_dir.join(name), content).expect("failed to write svg");
    name.to_string()
}

pub fn write_gallery(out_dir: &Path, files: &[String]) {
    let mut cards = String::new();
    for f in files {
        cards.push_str(&format!(
            "<div class=\"card\"><h3>{}</h3><img src=\"{}\" alt=\"{}\"/></div>\n",
            xml_escape(f),
            xml_escape(f),
            xml_escape(f)
        ));
    }
    let html = format!(
        r#"<!DOCTYPE html>
<html lang="id">
<head>
  <meta charset="utf-8"/>
  <title>Day 014h — SPRT &amp; Peeking Gallery</title>
  <style>
    body {{ font-family: system-ui, sans-serif; margin: 24px; background: #f9fafb; color: #111827; }}
    .grid {{ display: grid; grid-template-columns: repeat(auto-fit, minmax(520px, 1fr)); gap: 18px; }}
    .card {{ background: #fff; border: 1px solid #e5e7eb; border-radius: 8px; padding: 12px; }}
    .card h3 {{ margin: 0 0 8px 0; font-size: 14px; }}
    .card img {{ width: 100%; height: auto; display: block; }}
  </style>
</head>
<body>
  <h1>Day 014h — SPRT Wald, Peeking &amp; Alpha-Spending (Rust Murni)</h1>
  <div class="grid">
    {cards}
  </div>
</body>
</html>
"#
    );
    fs::write(out_dir.join("index.html"), html).expect("failed to write index.html");
}
