/**
 * Trace les courbes H3 en SVG, sans dependance externe.
 *
 *   h3_plot <dossier_resultats>
 *
 * Lit learning_curve_test.csv et convergence.csv et ecrit
 * learning_curve.svg et convergence.svg dans le meme dossier.
 */
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct Row {
    std::vector<std::string> fields;
};

std::vector<Row> readCsv(const std::string& path, std::vector<std::string>& header) {
    std::ifstream in(path);
    std::vector<Row> rows;
    std::string line;
    if (!std::getline(in, line)) return rows;
    std::stringstream hs(line);
    std::string cell;
    while (std::getline(hs, cell, ',')) header.push_back(cell);

    while (std::getline(in, line)) {
        if (line.empty()) continue;
        Row row;
        std::stringstream ss(line);
        while (std::getline(ss, cell, ',')) row.fields.push_back(cell);
        if (row.fields.size() == header.size()) rows.push_back(std::move(row));
    }
    return rows;
}

int column(const std::vector<std::string>& header, const std::string& name) {
    for (std::size_t i = 0; i < header.size(); ++i)
        if (header[i] == name) return static_cast<int>(i);
    return -1;
}

std::string fmt(double v, int precision = 3) {
    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    oss.precision(precision);
    oss << v;
    return oss.str();
}

struct Point {
    double x = 0.0;
    double y = 0.0;
};

class Svg {
public:
    Svg(int width, int height, const std::string& title)
        : width_(width), height_(height), title_(title) {}

    void line(double x1, double y1, double x2, double y2,
              const std::string& stroke = "#cccccc", double width = 1.0,
              bool dashed = false) {
        out_ << "<line x1='" << fmt(x1, 1) << "' y1='" << fmt(y1, 1)
             << "' x2='" << fmt(x2, 1) << "' y2='" << fmt(y2, 1)
             << "' stroke='" << stroke << "' stroke-width='" << fmt(width, 1) << "'";
        if (dashed) out_ << " stroke-dasharray='6 4'";
        out_ << "/>\n";
    }

    void text(double x, double y, const std::string& value, int size = 12,
              const std::string& anchor = "middle", const std::string& fill = "#333333") {
        out_ << "<text x='" << fmt(x, 1) << "' y='" << fmt(y, 1)
             << "' font-family='Helvetica,Arial,sans-serif' font-size='" << size
             << "' text-anchor='" << anchor << "' fill='" << fill << "'>" << value << "</text>\n";
    }

    void polyline(const std::vector<Point>& points, const std::string& color,
                  bool dashed = false) {
        if (points.size() < 2) return;
        out_ << "<polyline fill='none' stroke='" << color << "' stroke-width='2.5'";
        if (dashed) out_ << " stroke-dasharray='6 4'";
        out_ << " points='";
        for (const Point& p : points)
            out_ << fmt(p.x, 1) << "," << fmt(p.y, 1) << " ";
        out_ << "'/>\n";
    }

    void circle(double x, double y, const std::string& color) {
        out_ << "<circle cx='" << fmt(x, 1) << "' cy='" << fmt(y, 1)
             << "' r='3' fill='" << color << "'/>\n";
    }

    bool save(const std::string& path) const {
        std::ofstream file(path);
        if (!file) return false;
        file << "<svg xmlns='http://www.w3.org/2000/svg' width='" << width_
             << "' height='" << height_ << "' viewBox='0 0 " << width_ << " " << height_ << "'>\n";
        file << "<rect width='100%' height='100%' fill='#ffffff'/>\n";
        file << out_.str();
        file << "</svg>\n";
        return true;
    }

private:
    int width_;
    int height_;
    std::string title_;
    std::ostringstream out_;
};

struct Series {
    std::string name;
    std::string color;
    std::vector<Point> points;
    bool dashed = false;
};

void drawChart(const std::string& path, const std::string& title,
               const std::string& xLabel, const std::string& yLabel,
               const std::vector<Series>& series, bool logX,
               bool clipZero = false) {
    const int width = 860, height = 540;
    const double left = 90, right = 30, top = 60, bottom = 70;
    const double plotW = width - left - right;
    const double plotH = height - top - bottom;

    double xMin = 1e30, xMax = -1e30;
    for (const Series& s : series)
        for (const Point& p : s.points) {
            xMin = std::min(xMin, p.x);
            xMax = std::max(xMax, p.x);
        }
    if (!std::isfinite(xMin) || !std::isfinite(xMax) || xMax <= xMin) return;

    auto transformX = [&](double x) {
        if (!logX) return left + (x - xMin) / (xMax - xMin) * plotW;
        const double lx = std::log2(std::max(1.0, x));
        const double lmin = std::log2(std::max(1.0, xMin));
        const double lmax = std::log2(std::max(2.0, xMax));
        return left + (lx - lmin) / (lmax - lmin) * plotW;
    };

    double yMin = 1e30, yMax = -1e30;
    for (const Series& s : series)
        for (const Point& p : s.points) {
            yMin = std::min(yMin, p.y);
            yMax = std::max(yMax, p.y);
        }
    if (!std::isfinite(yMin) || !std::isfinite(yMax)) return;
    const double pad = 0.08 * std::max(1e-9, yMax - yMin);
    yMin -= pad;
    yMax += pad;
    if (clipZero) yMin = std::max(0.0, yMin);

    Svg svg(width, height, title);
    svg.text(width / 2.0, 32, title, 18);
    svg.line(left, top, left, top + plotH, "#888888", 1.2);
    svg.line(left, top + plotH, left + plotW, top + plotH, "#888888", 1.2);

    // Grille et graduations Y
    const int yTicks = 6;
    for (int i = 0; i <= yTicks; ++i) {
        const double value = yMin + (yMax - yMin) * i / yTicks;
        const double y = top + plotH - (value - yMin) / (yMax - yMin) * plotH;
        svg.line(left, y, left + plotW, y, "#eeeeee", 1.0);
        svg.text(left - 12, y + 4, fmt(value, 3), 11, "end");
    }
    svg.text(left + plotW / 2.0, height - 24, xLabel, 13);
    svg.text(18, top + plotH / 2.0, yLabel, 13, "middle");

    // Graduations X
    if (logX) {
        for (double v : {1.0, 2.0, 4.0, 8.0, 16.0, 32.0, 64.0, 128.0, 256.0}) {
            if (v < xMin - 0.01 || v > xMax + 0.01) continue;
            const double x = transformX(v);
            svg.line(x, top + plotH, x, top + plotH + 6, "#888888", 1.0);
            svg.text(x, top + plotH + 22, fmt(v, 0), 11);
        }
    } else {
        for (int i = 0; i <= 5; ++i) {
            const double value = xMin + (xMax - xMin) * i / 5.0;
            const double x = transformX(value);
            svg.line(x, top + plotH, x, top + plotH + 6, "#888888", 1.0);
            svg.text(x, top + plotH + 22, fmt(value, 0), 11);
        }
    }

    auto transformY = [&](double y) {
        return top + plotH - (y - yMin) / (yMax - yMin) * plotH;
    };

    // Legendes et courbes
    for (std::size_t s = 0; s < series.size(); ++s) {
        const double lx = left + 20 + s * 190.0;
        svg.line(lx, top - 18, lx + 30, top - 18, series[s].color, 3.0, series[s].dashed);
        svg.text(lx + 38, top - 14, series[s].name, 12, "start");

        std::vector<Point> screen;
        screen.reserve(series[s].points.size());
        for (const Point& p : series[s].points)
            screen.push_back({transformX(p.x), transformY(p.y)});
        svg.polyline(screen, series[s].color, series[s].dashed);
        if (!series[s].dashed)
            for (const Point& p : screen) svg.circle(p.x, p.y, series[s].color);
    }

    if (!svg.save(path))
        std::cerr << "Impossible d'ecrire " << path << "\n";
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage : h3_plot <dossier_resultats>\n";
        return 1;
    }
    const std::string dir = argv[1];

    // Courbe d'apprentissage : F_BSDS vs nombre d'images.
    {
        std::vector<std::string> header;
        const std::vector<Row> rows = readCsv(dir + "/learning_curve_test.csv", header);
        const int op = column(header, "operator");
        const int seed = column(header, "seed");
        const int images = column(header, "train_images");
        const int f = column(header, "mean_f");
        if (op >= 0 && seed >= 0 && images >= 0 && f >= 0 && !rows.empty()) {
            const std::string mainSeed = rows.front().fields[seed];
            std::map<std::string, Series> byOperator;
            byOperator["Sobel"] = {"Sobel", "#1f77b4", {}};
            byOperator["Tropical"] = {"Tropical", "#d62728", {}};
            for (const Row& row : rows) {
                if (row.fields[seed] != mainSeed) continue;
                const std::string& name = row.fields[op];
                if (!byOperator.count(name)) continue;
                byOperator[name].points.push_back(
                    {std::stod(row.fields[images]), std::stod(row.fields[f])});
            }
            std::vector<Series> series;
            for (auto& entry : byOperator) {
                std::sort(entry.second.points.begin(), entry.second.points.end(),
                          [](const Point& a, const Point& b) { return a.x < b.x; });
                series.push_back(entry.second);
            }
            drawChart(dir + "/learning_curve.svg",
                      "H3 - F_BSDS de test vs nombre d'images d'entrainement",
                      "Images d'entrainement (echelle log2)",
                      "F_BSDS (appariement un-a-un)", series, true, true);
        }
    }

    // Courbe de convergence : F_BSDS de validation vs epoque, modele plein.
    {
        std::vector<std::string> header;
        const std::vector<Row> rows = readCsv(dir + "/convergence.csv", header);
        const int op = column(header, "operator");
        const int seed = column(header, "seed");
        const int images = column(header, "train_images");
        const int epoch = column(header, "epoch");
        const int ftau = column(header, "val_f1_tau_05");
        if (op >= 0 && seed >= 0 && images >= 0 && epoch >= 0 && ftau >= 0 && !rows.empty()) {
            const std::string mainSeed = rows.front().fields[seed];
            std::string maxImages = rows.front().fields[images];
            for (const Row& row : rows)
                if (std::stoi(row.fields[images]) > std::stoi(maxImages))
                    maxImages = row.fields[images];

            std::map<std::string, Series> byOperator;
            byOperator["Sobel"] = {"Sobel @0,5", "#1f77b4", {}};
            byOperator["Tropical"] = {"Tropical @0,5", "#d62728", {}};
            const int ftauCalibrated = column(header, "val_f1_tau_calibrated");
            byOperator["SobelCal"] = {"Sobel calibre", "#9ecae1", {}, true};
            byOperator["TropicalCal"] = {"Tropical calibre", "#f4a3a3", {}, true};
            for (const Row& row : rows) {
                if (row.fields[seed] != mainSeed || row.fields[images] != maxImages) continue;
                const std::string& name = row.fields[op];
                if (!byOperator.count(name)) continue;
                byOperator[name].points.push_back(
                    {std::stod(row.fields[epoch]), std::stod(row.fields[ftau])});
                if (ftauCalibrated >= 0)
                    byOperator[name + "Cal"].points.push_back(
                        {std::stod(row.fields[epoch]),
                         std::stod(row.fields[ftauCalibrated])});
            }
            std::vector<Series> series;
            for (const std::string key : {"Sobel", "Tropical", "SobelCal", "TropicalCal"}) {
                auto& entry = byOperator[key];
                std::sort(entry.points.begin(), entry.points.end(),
                          [](const Point& a, const Point& b) { return a.x < b.x; });
                if (!entry.points.empty()) series.push_back(entry);
            }
            drawChart(dir + "/convergence.svg",
                      "H3 - F_BSDS de validation vs epoque (" + maxImages + " images)",
                      "Epoque", "F_BSDS (trait plein : seuil 0,5)", series, false, true);
        }
    }

    // Courbe de convergence : perte de validation vs epoque, modele plein.
    {
        std::vector<std::string> header;
        const std::vector<Row> rows = readCsv(dir + "/convergence.csv", header);
        const int op = column(header, "operator");
        const int seed = column(header, "seed");
        const int images = column(header, "train_images");
        const int epoch = column(header, "epoch");
        const int valLoss = column(header, "val_loss");
        if (op >= 0 && seed >= 0 && images >= 0 && epoch >= 0 && valLoss >= 0 && !rows.empty()) {
            const std::string mainSeed = rows.front().fields[seed];
            std::string maxImages = rows.front().fields[images];
            for (const Row& row : rows)
                if (std::stoi(row.fields[images]) > std::stoi(maxImages))
                    maxImages = row.fields[images];

            std::map<std::string, Series> byOperator;
            byOperator["Sobel"] = {"Sobel", "#1f77b4", {}};
            byOperator["Tropical"] = {"Tropical", "#d62728", {}};
            for (const Row& row : rows) {
                if (row.fields[seed] != mainSeed || row.fields[images] != maxImages) continue;
                const std::string& name = row.fields[op];
                if (!byOperator.count(name)) continue;
                byOperator[name].points.push_back(
                    {std::stod(row.fields[epoch]), std::stod(row.fields[valLoss])});
            }
            std::vector<Series> series;
            for (auto& entry : byOperator) {
                std::sort(entry.second.points.begin(), entry.second.points.end(),
                          [](const Point& a, const Point& b) { return a.x < b.x; });
                series.push_back(entry.second);
            }
            drawChart(dir + "/convergence_loss.svg",
                      "H3 - perte de validation vs epoque (" + maxImages + " images)",
                      "Epoque", "Perte de validation", series, false);
        }
    }

    std::cout << "Courbes ecrites dans " << dir << "\n";
    return 0;
}
