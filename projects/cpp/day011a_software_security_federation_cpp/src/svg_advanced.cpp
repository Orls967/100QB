#include "svg_advanced.hpp"
#include <algorithm>
#include <cstdio>
#include <sstream>

namespace fed {

std::string render_forest_svg(
    const std::string& title,
    const std::string& subtitle,
    const std::string& x_label,
    const std::vector<ForestPoint>& points) {

    std::ostringstream os;
    const int W = 640, H = 360, ML = 130, MR = 28, MT = 56, MB = 48;
    const int PW = W - ML - MR, PH = H - MT - MB;
    double min_x = -0.1, max_x = 0.1;
    for (const auto& p : points) {
        if (p.lo < min_x) min_x = p.lo;
        if (p.hi > max_x) max_x = p.hi;
    }
    double span = std::max(1e-6, max_x - min_x);
    auto to_x = [&](double v) { return ML + ((v - min_x) / span) * PW; };

    os << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << W << "\" height=\"" << H
       << "\" viewBox=\"0 0 " << W << " " << H << "\">\n";
    os << "<rect width=\"" << W << "\" height=\"" << H << "\" fill=\"#ffffff\"/>\n";
    os << "<text x=\"" << ML << "\" y=\"24\" font-family=\"sans-serif\" font-size=\"14\" font-weight=\"bold\" fill=\"#0f172a\">"
       << title << "</text>\n";
    os << "<text x=\"" << ML << "\" y=\"42\" font-family=\"sans-serif\" font-size=\"11\" fill=\"#475569\">"
       << subtitle << "</text>\n";
    double zx = to_x(0.0);
    os << "<line x1=\"" << zx << "\" y1=\"" << MT << "\" x2=\"" << zx << "\" y2=\"" << (MT + PH)
       << "\" stroke=\"#94a3b8\" stroke-dasharray=\"4,4\" stroke-width=\"1.2\"/>\n";
    os << "<line x1=\"" << ML << "\" y1=\"" << (MT + PH) << "\" x2=\"" << (ML + PW) << "\" y2=\"" << (MT + PH)
       << "\" stroke=\"#334155\" stroke-width=\"1.2\"/>\n";
    os << "<text x=\"" << (ML + PW / 2) << "\" y=\"" << (H - 12) << "\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#334155\">"
       << x_label << "</text>\n";

    int n = static_cast<int>(points.size());
    if (n > 0) {
        double row_h = static_cast<double>(PH) / n;
        for (int i = 0; i < n; ++i) {
            double y = MT + i * row_h + row_h * 0.5;
            double x_lo = to_x(points[i].lo);
            double x_hi = to_x(points[i].hi);
            double x_m = to_x(points[i].mean);
            const char* col = (points[i].mean < 0.0) ? "#16a34a" : "#dc2626";
            os << "<text x=\"" << (ML - 8) << "\" y=\"" << (y + 3) << "\" text-anchor=\"end\" font-family=\"sans-serif\" font-size=\"10\" fill=\"#1e293b\">"
               << points[i].label << "</text>\n";
            os << "<line x1=\"" << x_lo << "\" y1=\"" << y << "\" x2=\"" << x_hi << "\" y2=\"" << y
               << "\" stroke=\"" << col << "\" stroke-width=\"2\"/>\n";
            os << "<circle cx=\"" << x_m << "\" cy=\"" << y << "\" r=\"4\" fill=\"" << col << "\"/>\n";
        }
    }
    os << "</svg>\n";
    return os.str();
}

} // namespace fed
