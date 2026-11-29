#include "svg.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace fed {

static std::string xml_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '&') out += "&amp;";
        else if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '"') out += "&quot;";
        else out += c;
    }
    return out;
}

std::string render_bar_svg(
    const std::string& title,
    const std::string& subtitle,
    const std::string& y_label,
    const std::vector<SvgBarItem>& items) {

    std::ostringstream os;
    const int W = 640, H = 360, ML = 64, MR = 24, MT = 56, MB = 68;
    const int PW = W - ML - MR, PH = H - MT - MB;
    double max_v = 1e-9;
    for (const auto& it : items) {
        if (it.value > max_v) max_v = it.value;
    }
    os << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << W << "\" height=\"" << H
       << "\" viewBox=\"0 0 " << W << " " << H << "\">\n";
    os << "<rect width=\"" << W << "\" height=\"" << H << "\" fill=\"#ffffff\"/>\n";
    os << "<text x=\"" << ML << "\" y=\"24\" font-family=\"sans-serif\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">"
       << xml_escape(title) << "</text>\n";
    os << "<text x=\"" << ML << "\" y=\"42\" font-family=\"sans-serif\" font-size=\"11\" fill=\"#475569\">"
       << xml_escape(subtitle) << "</text>\n";
    os << "<line x1=\"" << ML << "\" y1=\"" << MT << "\" x2=\"" << ML << "\" y2=\"" << (MT + PH)
       << "\" stroke=\"#334155\" stroke-width=\"1.2\"/>\n";
    os << "<line x1=\"" << ML << "\" y1=\"" << (MT + PH) << "\" x2=\"" << (ML + PW) << "\" y2=\"" << (MT + PH)
       << "\" stroke=\"#334155\" stroke-width=\"1.2\"/>\n";
    os << "<text x=\"16\" y=\"" << (MT + PH / 2) << "\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#334155\" transform=\"rotate(-90 16 "
       << (MT + PH / 2) << ")\">" << xml_escape(y_label) << "</text>\n";

    int n = static_cast<int>(items.size());
    if (n > 0) {
        double slot = static_cast<double>(PW) / n;
        double bw = std::max(8.0, slot * 0.64);
        for (int i = 0; i < n; ++i) {
            double h = (items[i].value / max_v) * (PH - 8);
            double x = ML + i * slot + (slot - bw) * 0.5;
            double y = MT + PH - h;
            char valbuf[32];
            std::snprintf(valbuf, sizeof(valbuf), "%.2f", items[i].value);
            os << "<rect x=\"" << x << "\" y=\"" << y << "\" width=\"" << bw << "\" height=\"" << h
               << "\" fill=\"" << items[i].color << "\" rx=\"2\"/>\n";
            os << "<text x=\"" << (x + bw * 0.5) << "\" y=\"" << (y - 4)
               << "\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"9\" fill=\"#1e293b\">"
               << valbuf << "</text>\n";
            os << "<text x=\"" << (x + bw * 0.5) << "\" y=\"" << (MT + PH + 16)
               << "\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"9\" fill=\"#334155\">"
               << xml_escape(items[i].label) << "</text>\n";
        }
    }
    os << "</svg>\n";
    return os.str();
}

std::string render_line_svg(
    const std::string& title,
    const std::string& subtitle,
    const std::string& x_label,
    const std::string& y_label,
    const std::vector<std::vector<double>>& series,
    const std::vector<std::string>& names,
    const std::vector<std::string>& colors) {

    std::ostringstream os;
    const int W = 640, H = 360, ML = 64, MR = 24, MT = 56, MB = 58;
    const int PW = W - ML - MR, PH = H - MT - MB;
    double max_v = 1e-9;
    size_t max_len = 2;
    for (const auto& s : series) {
        if (s.size() > max_len) max_len = s.size();
        for (double v : s) {
            if (v > max_v) max_v = v;
        }
    }
    os << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << W << "\" height=\"" << H
       << "\" viewBox=\"0 0 " << W << " " << H << "\">\n";
    os << "<rect width=\"" << W << "\" height=\"" << H << "\" fill=\"#ffffff\"/>\n";
    os << "<text x=\"" << ML << "\" y=\"24\" font-family=\"sans-serif\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">"
       << xml_escape(title) << "</text>\n";
    os << "<text x=\"" << ML << "\" y=\"42\" font-family=\"sans-serif\" font-size=\"11\" fill=\"#475569\">"
       << xml_escape(subtitle) << "</text>\n";
    os << "<line x1=\"" << ML << "\" y1=\"" << MT << "\" x2=\"" << ML << "\" y2=\"" << (MT + PH)
       << "\" stroke=\"#334155\" stroke-width=\"1.2\"/>\n";
    os << "<line x1=\"" << ML << "\" y1=\"" << (MT + PH) << "\" x2=\"" << (ML + PW) << "\" y2=\"" << (MT + PH)
       << "\" stroke=\"#334155\" stroke-width=\"1.2\"/>\n";
    os << "<text x=\"" << (ML + PW / 2) << "\" y=\"" << (H - 12) << "\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#334155\">"
       << xml_escape(x_label) << "</text>\n";
    os << "<text x=\"16\" y=\"" << (MT + PH / 2) << "\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#334155\" transform=\"rotate(-90 16 "
       << (MT + PH / 2) << ")\">" << xml_escape(y_label) << "</text>\n";

    for (size_t si = 0; si < series.size(); ++si) {
        const auto& s = series[si];
        if (s.size() < 2) continue;
        std::string col = (si < colors.size()) ? colors[si] : "#2563eb";
        os << "<polyline fill=\"none\" stroke=\"" << col << "\" stroke-width=\"2\" points=\"";
        for (size_t i = 0; i < s.size(); ++i) {
            double x = ML + (static_cast<double>(i) / static_cast<double>(s.size() - 1)) * PW;
            double y = MT + PH - (s[i] / max_v) * (PH - 8);
            if (i > 0) os << " ";
            os << x << "," << y;
        }
        os << "\"/>\n";
        if (si < names.size()) {
            double lx = ML + static_cast<double>(si % 4) * 140.0;
            double ly = H - 30.0 + static_cast<double>(si / 4) * 12.0;
            os << "<rect x=\"" << lx << "\" y=\"" << (ly - 8) << "\" width=\"10\" height=\"6\" fill=\"" << col << "\"/>\n";
            os << "<text x=\"" << (lx + 14) << "\" y=\"" << ly << "\" font-family=\"sans-serif\" font-size=\"9\" fill=\"#1e293b\">"
               << xml_escape(names[si]) << "</text>\n";
        }
    }
    os << "</svg>\n";
    return os.str();
}

std::string render_matrix_svg(
    const std::string& title,
    const std::string& subtitle,
    const std::vector<std::string>& row_labels,
    const std::vector<std::string>& col_labels,
    const std::vector<std::vector<double>>& values) {

    std::ostringstream os;
    const int W = 640, H = 380, ML = 96, MR = 24, MT = 60, MB = 36;
    const int PW = W - ML - MR, PH = H - MT - MB;
    double max_v = 1e-9;
    for (const auto& row : values) {
        for (double v : row) {
            if (v > max_v) max_v = v;
        }
    }
    os << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << W << "\" height=\"" << H
       << "\" viewBox=\"0 0 " << W << " " << H << "\">\n";
    os << "<rect width=\"" << W << "\" height=\"" << H << "\" fill=\"#ffffff\"/>\n";
    os << "<text x=\"" << ML << "\" y=\"24\" font-family=\"sans-serif\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">"
       << xml_escape(title) << "</text>\n";
    os << "<text x=\"" << ML << "\" y=\"42\" font-family=\"sans-serif\" font-size=\"11\" fill=\"#475569\">"
       << xml_escape(subtitle) << "</text>\n";

    int nr = static_cast<int>(row_labels.size());
    int nc = static_cast<int>(col_labels.size());
    if (nr > 0 && nc > 0) {
        double cw = static_cast<double>(PW) / nc;
        double ch = static_cast<double>(PH) / nr;
        for (int c = 0; c < nc; ++c) {
            os << "<text x=\"" << (ML + c * cw + cw * 0.5) << "\" y=\"" << (MT - 6)
               << "\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"9\" fill=\"#334155\">"
               << xml_escape(col_labels[c]) << "</text>\n";
        }
        for (int r = 0; r < nr; ++r) {
            os << "<text x=\"" << (ML - 6) << "\" y=\"" << (MT + r * ch + ch * 0.6)
               << "\" text-anchor=\"end\" font-family=\"sans-serif\" font-size=\"9\" fill=\"#334155\">"
               << xml_escape(row_labels[r]) << "</text>\n";
            for (int c = 0; c < nc; ++c) {
                double v = (r < static_cast<int>(values.size()) && c < static_cast<int>(values[r].size())) ? values[r][c] : 0.0;
                double norm = std::max(0.0, std::min(1.0, v / max_v));
                int red = static_cast<int>(240 - norm * 190);
                int green = static_cast<int>(245 - norm * 130);
                int blue = static_cast<int>(255 - norm * 40);
                char colbuf[16];
                std::snprintf(colbuf, sizeof(colbuf), "#%02x%02x%02x", red, green, blue);
                os << "<rect x=\"" << (ML + c * cw) << "\" y=\"" << (MT + r * ch)
                   << "\" width=\"" << (cw - 1) << "\" height=\"" << (ch - 1)
                   << "\" fill=\"" << colbuf << "\"/>\n";
            }
        }
    }
    os << "</svg>\n";
    return os.str();
}

bool validate_svg_xml(const std::string& xml) {
    if (xml.size() > 15360 || xml.size() < 64) return false;
    if (xml.find("<svg ") == std::string::npos) return false;
    if (xml.find("</svg>") == std::string::npos) return false;
    return true;
}

} // namespace fed
