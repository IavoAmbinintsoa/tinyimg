#include "h3/Metrics.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

#include "h3/Filters.hpp"

namespace h3 {

BoundaryMap dilateDisk(const BoundaryMap& map, double tau) {
    BoundaryMap out(map.width, map.height, 0);
    const int r = static_cast<int>(std::floor(tau));
    const double tau2 = tau * tau;
    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            if (!map.at(x, y)) continue;
            for (int dy = -r; dy <= r; ++dy) {
                for (int dx = -r; dx <= r; ++dx) {
                    if (dx * dx + dy * dy > tau2) continue;
                    const int nx = x + dx;
                    const int ny = y + dy;
                    if (nx >= 0 && ny >= 0 && nx < map.width && ny < map.height)
                        out.at(nx, ny) = 1;
                }
            }
        }
    }
    return out;
}

TruthContext prepareTruth(const BoundaryMap& truth, double tau, int margin) {
    TruthContext context;
    context.truth = truth;
    context.near = dilateDisk(truth, tau);
    for (int y = margin; y < truth.height - margin; ++y)
        for (int x = margin; x < truth.width - margin; ++x)
            if (truth.at(x, y)) ++context.pixels;
    return context;
}

Score fmeasurePrepared(const BoundaryMap& detected, const TruthContext& truth,
                       double tau, int margin) {
    const BoundaryMap detectedNear = dilateDisk(detected, tau);

    long long nDetected = 0, nGoodDetected = 0, nFoundTruth = 0;
    for (int y = margin; y < truth.truth.height - margin; ++y) {
        for (int x = margin; x < truth.truth.width - margin; ++x) {
            if (detected.at(x, y)) {
                ++nDetected;
                if (truth.near.at(x, y)) ++nGoodDetected;
            }
            if (truth.truth.at(x, y) && detectedNear.at(x, y)) ++nFoundTruth;
        }
    }

    Score score;
    score.precision = nDetected ? static_cast<double>(nGoodDetected) / nDetected : 0.0;
    score.recall = truth.pixels ? static_cast<double>(nFoundTruth) / truth.pixels : 0.0;
    score.f = (score.precision + score.recall > 0.0)
        ? 2.0 * score.precision * score.recall / (score.precision + score.recall) : 0.0;
    return score;
}

Score fmeasure(const BoundaryMap& detected, const BoundaryMap& truth, double tau, int margin) {
    return fmeasurePrepared(detected, prepareTruth(truth, tau, margin), tau, margin);
}

BoundaryMap thresholdProbability(const GrayImage& probability, double threshold) {
    BoundaryMap map(probability.width, probability.height, 0);
    for (std::size_t k = 0; k < probability.data.size(); ++k)
        map.data[k] = probability.data[k] >= threshold ? 1 : 0;
    return map;
}

GrayImage nonMaximumSuppression(const GrayImage& probability, const GrayImage& gray, double sigma) {
    const GrayImage smooth = gaussianBlur(gray, sigma);
    GrayImage result(probability.width, probability.height, 0.0f);

    for (int y = 1; y < probability.height - 1; ++y) {
        for (int x = 1; x < probability.width - 1; ++x) {
            const float gx =
                -smooth.at(x - 1, y - 1) + smooth.at(x + 1, y - 1)
                - 2.0f * smooth.at(x - 1, y) + 2.0f * smooth.at(x + 1, y)
                - smooth.at(x - 1, y + 1) + smooth.at(x + 1, y + 1);
            const float gy =
                -smooth.at(x - 1, y - 1) - 2.0f * smooth.at(x, y - 1) - smooth.at(x + 1, y - 1)
                + smooth.at(x - 1, y + 1) + 2.0f * smooth.at(x, y + 1) + smooth.at(x + 1, y + 1);

            double angle = std::atan2(static_cast<double>(gy), static_cast<double>(gx)) * 180.0 / M_PI;
            if (angle < 0.0) angle += 180.0;
            int dx = 1, dy = 0;
            if (angle >= 22.5 && angle < 67.5) { dx = 1; dy = 1; }
            else if (angle >= 67.5 && angle < 112.5) { dx = 0; dy = 1; }
            else if (angle >= 112.5 && angle < 157.5) { dx = -1; dy = 1; }

            const float p = probability.at(x, y);
            const float pForward = probability.at(x + dx, y + dy);
            const float pBackward = probability.at(x - dx, y - dy);
            // Un cote strict pour casser les plateaux et obtenir des contours fins.
            if (p >= pForward && p > pBackward)
                result.at(x, y) = p;
        }
    }
    return result;
}

double sampleF1(const std::vector<double>& probabilities,
                const std::vector<std::uint8_t>& labels,
                double threshold,
                double* precisionOut,
                double* recallOut) {
    long long tp = 0, fp = 0, fn = 0;
    for (std::size_t i = 0; i < labels.size(); ++i) {
        const bool pred = probabilities[i] >= threshold;
        if (pred && labels[i]) ++tp;
        else if (pred && !labels[i]) ++fp;
        else if (!pred && labels[i]) ++fn;
    }
    const double precision = (tp + fp) ? static_cast<double>(tp) / (tp + fp) : 0.0;
    const double recall = (tp + fn) ? static_cast<double>(tp) / (tp + fn) : 0.0;
    if (precisionOut) *precisionOut = precision;
    if (recallOut) *recallOut = recall;
    return (precision + recall > 0.0) ? 2.0 * precision * recall / (precision + recall) : 0.0;
}

double sampleAuc(const std::vector<double>& probabilities,
                 const std::vector<std::uint8_t>& labels) {
    std::vector<std::size_t> order(labels.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return probabilities[a] < probabilities[b];
    });

    double rankSum = 0.0;
    long long nPositive = 0, nNegative = 0;
    std::size_t i = 0;
    while (i < order.size()) {
        std::size_t j = i;
        while (j + 1 < order.size()
               && probabilities[order[j + 1]] == probabilities[order[i]])
            ++j;
        const double averageRank = 0.5 * (static_cast<double>(i + 1) + static_cast<double>(j + 1));
        for (std::size_t k = i; k <= j; ++k) {
            if (labels[order[k]]) {
                rankSum += averageRank;
                ++nPositive;
            } else {
                ++nNegative;
            }
        }
        i = j + 1;
    }
    if (nPositive == 0 || nNegative == 0) return 0.5;
    return (rankSum - 0.5 * nPositive * (nPositive + 1))
         / (static_cast<double>(nPositive) * nNegative);
}

}  // namespace h3
