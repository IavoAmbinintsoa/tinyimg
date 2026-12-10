/**
 * Lecture des CSV produits par h3_experiment et utilitaires d'analyse
 * partages par les outils de rapport (h3_compare, h3_ablation).
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace h3 {

struct Table {
    std::vector<std::string> header;
    std::vector<std::vector<std::string>> rows;

    int col(const std::string& name) const {
        for (std::size_t i = 0; i < header.size(); ++i)
            if (header[i] == name) return static_cast<int>(i);
        return -1;
    }
    bool empty() const { return rows.empty(); }
};

inline Table readTable(const std::string& path) {
    Table table;
    std::ifstream in(path);
    std::string line;
    if (!std::getline(in, line)) return table;
    std::stringstream hs(line);
    std::string cell;
    while (std::getline(hs, cell, ',')) table.header.push_back(cell);
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::vector<std::string> row;
        std::stringstream ss(line);
        while (std::getline(ss, cell, ',')) row.push_back(cell);
        if (row.size() == table.header.size()) table.rows.push_back(std::move(row));
    }
    return table;
}

inline double toDouble(const std::string& text) {
    try { return std::stod(text); } catch (...) { return 0.0; }
}

inline int toInt(const std::string& text) {
    try { return std::stoi(text); } catch (...) { return 0; }
}

// Format fixed avec virgule decimale (convention des rapports FR).
inline std::string fr(double value, int precision = 4) {
    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    oss.precision(precision);
    oss << value;
    std::string text = oss.str();
    std::replace(text.begin(), text.end(), '.', ',');
    return text;
}

struct Delta {
    double mean = 0.0;
    double lo = 0.0;
    double hi = 0.0;
    double dz = 0.0;
    int wins = 0;
    int ties = 0;
    int n = 0;
};

inline Delta deltaOfDifferences(const std::vector<double>& differences) {
    Delta delta;
    delta.n = static_cast<int>(differences.size());
    if (differences.empty()) return delta;

    for (double difference : differences) {
        delta.mean += difference;
        if (difference > 1e-12) ++delta.wins;
        else if (std::fabs(difference) <= 1e-12) ++delta.ties;
    }
    delta.mean /= differences.size();

    double sumSquares = 0.0;
    for (double difference : differences)
        sumSquares += (difference - delta.mean) * (difference - delta.mean);
    const double sd = differences.size() > 1
        ? std::sqrt(sumSquares / (differences.size() - 1)) : 0.0;
    delta.dz = sd > 1e-12 ? delta.mean / sd : 0.0;

    std::mt19937 rng(7);
    std::uniform_int_distribution<std::size_t> pick(0, differences.size() - 1);
    std::vector<double> means;
    means.reserve(10000);
    for (int b = 0; b < 10000; ++b) {
        double sum = 0.0;
        for (std::size_t i = 0; i < differences.size(); ++i)
            sum += differences[pick(rng)];
        means.push_back(sum / differences.size());
    }
    std::sort(means.begin(), means.end());
    delta.lo = means[250];
    delta.hi = means[9749];
    return delta;
}

inline Delta pairedDelta(const std::map<std::string, double>& left,
                         const std::map<std::string, double>& right) {
    std::vector<double> differences;
    for (const auto& entry : left) {
        const auto it = right.find(entry.first);
        if (it == right.end()) continue;
        differences.push_back(entry.second - it->second);
    }
    return deltaOfDifferences(differences);
}

inline Delta oneSampleDelta(const std::map<std::string, double>& values) {
    std::vector<double> differences;
    differences.reserve(values.size());
    for (const auto& entry : values) differences.push_back(entry.second);
    return deltaOfDifferences(differences);
}

// Une valeur de configuration d'un run, lue dans run_config.csv.
inline std::string configValue(const std::string& dir, const std::string& name,
                               const std::string& fallback) {
    const Table table = readTable(dir + "/run_config.csv");
    const int key = table.col("key");
    const int value = table.col("value");
    if (key < 0 || value < 0) return fallback;
    for (const auto& row : table.rows)
        if (row[key] == name) return row[value];
    return fallback;
}

}  // namespace h3
