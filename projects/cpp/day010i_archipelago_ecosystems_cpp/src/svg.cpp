#include "svg.hpp"
#include "stats.hpp"
#include <cstdio>

namespace nawasagara {

namespace {
const char* SVG_PALETTE[5] = {"#0b6e4f", "#2a9d8f", "#264653", "#e76f51", "#f4a261"};
} // namespace

std::string escape_xml(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '&') out += "&amp;";
        else if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '"') out += "&quot;";
        else out.push_back(c);
    }
    return out;
}

bool validate_svg_xml(const std::string& s) {
    return s.rfind("<?xml", 0) == 0 &&
           s.find("<svg ") != std::string::npos &&
           s.find("</svg>") != std::string::npos &&
           s.size() <= 15360;
}

std::string render_bar_svg(const std::string& title, const std::string& subtitle, const std::vector<std::string>& labels, const std::vector<int64_t>& vals_fp, const std::string& unit) {
    int w = 640, h = 320, pad_l = 64, pad_r = 24, pad_t = 52, pad_b = 48;
    int plot_w = w - pad_l - pad_r;
    int plot_h = h - pad_t - pad_b;
    int64_t max_v = FP_SCALE;
    for (int64_t v : vals_fp) {
        if (v > max_v) max_v = v;
    }
    if (max_v <= 0) max_v = FP_SCALE;

    std::string sb;
    sb.reserve(2048);
    char buf[512];
    sb += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    std::snprintf(buf, sizeof(buf), "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\">\n", w, h, w, h);
    sb += buf;
    std::snprintf(buf, sizeof(buf), "<rect width=\"%d\" height=\"%d\" fill=\"#f8fafc\"/>\n", w, h);
    sb += buf;
    sb += "<text x=\"20\" y=\"24\" font-family=\"monospace\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">" + escape_xml(title) + "</text>\n";
    sb += "<text x=\"20\" y=\"42\" font-family=\"monospace\" font-size=\"11\" fill=\"#475569\">" + escape_xml(subtitle) + " (" + escape_xml(unit) + ")</text>\n";
    std::snprintf(buf, sizeof(buf), "<line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" stroke=\"#334155\" stroke-width=\"1\"/>\n", pad_l, pad_t + plot_h, pad_l + plot_w, pad_t + plot_h);
    sb += buf;

    int n = static_cast<int>(labels.size());
    if (n > 0) {
        int slot = plot_w / n;
        int bar_w = slot * 65 / 100;
        if (bar_w < 8) bar_w = 8;
        for (int i = 0; i < n; ++i) {
            int64_t v = max64(0, vals_fp[static_cast<size_t>(i)]);
            int bh = static_cast<int>(fp_mul_div(v, static_cast<int64_t>(plot_h), max_v));
            if (bh > plot_h) bh = plot_h;
            int x = pad_l + i * slot + (slot - bar_w) / 2;
            int y = pad_t + plot_h - bh;
            const char* col = SVG_PALETTE[i % 5];
            std::snprintf(buf, sizeof(buf), "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" fill=\"%s\"/>\n", x, y, bar_w, bh, col);
            sb += buf;
            std::snprintf(buf, sizeof(buf), "<text x=\"%d\" y=\"%d\" font-family=\"monospace\" font-size=\"10\" text-anchor=\"middle\" fill=\"#1e293b\">%s</text>\n",
                          x + bar_w / 2, pad_t + plot_h + 16, escape_xml(labels[static_cast<size_t>(i)]).c_str());
            sb += buf;
            int ty = static_cast<int>(max64(static_cast<int64_t>(pad_t + 10), static_cast<int64_t>(y - 4)));
            std::snprintf(buf, sizeof(buf), "<text x=\"%d\" y=\"%d\" font-family=\"monospace\" font-size=\"9\" text-anchor=\"middle\" fill=\"#334155\">%s</text>\n",
                          x + bar_w / 2, ty, fmt_fp2(v).c_str());
            sb += buf;
        }
    }
    sb += "</svg>\n";
    return sb;
}

std::string render_series_svg(const std::string& title, const std::string& subtitle, const std::vector<std::vector<int64_t>>& series, const std::vector<std::string>& names) {
    int w = 640, h = 320, pad_l = 64, pad_r = 24, pad_t = 52, pad_b = 42;
    int plot_w = w - pad_l - pad_r;
    int plot_h = h - pad_t - pad_b;
    int64_t max_v = FP_SCALE;
    for (const auto& s : series) {
        for (int64_t v : s) {
            if (v > max_v) max_v = v;
        }
    }
    std::string sb;
    sb.reserve(3072);
    char buf[512];
    sb += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    std::snprintf(buf, sizeof(buf), "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\">\n", w, h, w, h);
    sb += buf;
    std::snprintf(buf, sizeof(buf), "<rect width=\"%d\" height=\"%d\" fill=\"#f8fafc\"/>\n", w, h);
    sb += buf;
    sb += "<text x=\"20\" y=\"24\" font-family=\"monospace\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">" + escape_xml(title) + "</text>\n";
    sb += "<text x=\"20\" y=\"42\" font-family=\"monospace\" font-size=\"11\" fill=\"#475569\">" + escape_xml(subtitle) + "</text>\n";
    std::snprintf(buf, sizeof(buf), "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" fill=\"#ffffff\" stroke=\"#cbd5e1\"/>\n", pad_l, pad_t, plot_w, plot_h);
    sb += buf;

    for (size_t si = 0; si < series.size(); ++si) {
        const auto& s = series[si];
        if (s.size() < 2) continue;
        const char* col = SVG_PALETTE[si % 5];
        std::snprintf(buf, sizeof(buf), "<polyline fill=\"none\" stroke=\"%s\" stroke-width=\"2\" points=\"", col);
        sb += buf;
        for (size_t i = 0; i < s.size(); ++i) {
            int x = pad_l + static_cast<int>((i * static_cast<size_t>(plot_w)) / (s.size() - 1));
            int y = pad_t + plot_h - static_cast<int>(fp_mul_div(clamp64(s[i], 0, max_v), static_cast<int64_t>(plot_h), max_v));
            if (i > 0) sb.push_back(' ');
            std::snprintf(buf, sizeof(buf), "%d,%d", x, y);
            sb += buf;
        }
        sb += "\"/>\n";
        if (si < names.size()) {
            std::snprintf(buf, sizeof(buf), "<text x=\"%d\" y=\"%d\" font-family=\"monospace\" font-size=\"10\" fill=\"%s\">%s</text>\n",
                          pad_l + 10 + static_cast<int>(si) * 120, h - 14, col, escape_xml(names[si]).c_str());
            sb += buf;
        }
    }
    sb += "</svg>\n";
    return sb;
}

std::string render_heatmap_svg(const std::string& title, const std::string& subtitle, const std::vector<std::string>& row_labels, const std::vector<std::string>& col_labels, const std::vector<std::vector<int64_t>>& grid, int64_t min_v, int64_t max_v) {
    int w = 640, h = 360, pad_l = 88, pad_t = 60;
    int cell_w = col_labels.empty() ? 92 : (w - pad_l - 24) / static_cast<int>(col_labels.size());
    int cell_h = row_labels.empty() ? 46 : (h - pad_t - 36) / static_cast<int>(row_labels.size());
    std::string sb;
    sb.reserve(3072);
    char buf[512];
    sb += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    std::snprintf(buf, sizeof(buf), "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\">\n", w, h, w, h);
    sb += buf;
    std::snprintf(buf, sizeof(buf), "<rect width=\"%d\" height=\"%d\" fill=\"#f8fafc\"/>\n", w, h);
    sb += buf;
    sb += "<text x=\"20\" y=\"24\" font-family=\"monospace\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">" + escape_xml(title) + "</text>\n";
    sb += "<text x=\"20\" y=\"42\" font-family=\"monospace\" font-size=\"11\" fill=\"#475569\">" + escape_xml(subtitle) + "</text>\n";

    int64_t span = max64(1, max_v - min_v);
    for (size_t c = 0; c < col_labels.size(); ++c) {
        std::snprintf(buf, sizeof(buf), "<text x=\"%d\" y=\"%d\" font-family=\"monospace\" font-size=\"10\" text-anchor=\"middle\" fill=\"#1e293b\">%s</text>\n",
                      pad_l + static_cast<int>(c) * cell_w + cell_w / 2, pad_t - 6, escape_xml(col_labels[c]).c_str());
        sb += buf;
    }
    for (size_t r = 0; r < row_labels.size(); ++r) {
        std::snprintf(buf, sizeof(buf), "<text x=\"%d\" y=\"%d\" font-family=\"monospace\" font-size=\"10\" text-anchor=\"end\" fill=\"#1e293b\">%s</text>\n",
                      pad_l - 8, pad_t + static_cast<int>(r) * cell_h + cell_h / 2 + 4, escape_xml(row_labels[r]).c_str());
        sb += buf;
        for (size_t c = 0; c < col_labels.size(); ++c) {
            int64_t v = grid[r][c];
            int64_t t = clamp64(fp_mul_div(v - min_v, 255, span), 0, 255);
            int red = 230 - static_cast<int>(t) * 170 / 255;
            int grn = 90 + static_cast<int>(t) * 120 / 255;
            int blu = 90 + static_cast<int>(t) * 40 / 255;
            int x = pad_l + static_cast<int>(c) * cell_w;
            int y = pad_t + static_cast<int>(r) * cell_h;
            std::snprintf(buf, sizeof(buf), "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" fill=\"rgb(%d,%d,%d)\" stroke=\"#ffffff\"/>\n",
                          x, y, cell_w, cell_h, red, grn, blu);
            sb += buf;
            std::snprintf(buf, sizeof(buf), "<text x=\"%d\" y=\"%d\" font-family=\"monospace\" font-size=\"10\" text-anchor=\"middle\" fill=\"#0f172a\">%s</text>\n",
                          x + cell_w / 2, y + cell_h / 2 + 4, fmt_fp2(v).c_str());
            sb += buf;
        }
    }
    sb += "</svg>\n";
    return sb;
}

} // namespace nawasagara
