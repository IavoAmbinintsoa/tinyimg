#include "h3/Metrics.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <queue>
#include <vector>

#include "h3/CoreOperators.hpp"
#include "h3/Filters.hpp"

namespace h3 {
namespace {

int safeMargin(int margin) {
    return std::max(0, margin);
}

}  // namespace

double tauForImage(int width, int height, double scale) {
    return scale * std::sqrt(static_cast<double>(width) * width
                             + static_cast<double>(height) * height);
}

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
    const int m = safeMargin(margin);
    TruthContext context;
    context.truth = truth;
    context.near = dilateDisk(truth, tau);
    for (int y = m; y < truth.height - m; ++y)
        for (int x = m; x < truth.width - m; ++x)
            if (truth.at(x, y)) ++context.pixels;
    return context;
}

Score consensusFmeasurePrepared(const BoundaryMap& detected, const TruthContext& truth,
                                double tau, int margin) {
    const int m = safeMargin(margin);
    const BoundaryMap detectedNear = dilateDisk(detected, tau);

    long long nDetected = 0, nGoodDetected = 0, nFoundTruth = 0;
    for (int y = m; y < truth.truth.height - m; ++y) {
        for (int x = m; x < truth.truth.width - m; ++x) {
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

Score consensusFmeasure(const BoundaryMap& detected, const BoundaryMap& truth,
                        double tau, int margin) {
    return consensusFmeasurePrepared(
        detected, prepareTruth(truth, tau, margin), tau, margin);
}

Score fmeasure(const BoundaryMap& detected, const BoundaryMap& truth, double tau, int margin) {
    return consensusFmeasure(detected, truth, tau, margin);
}

MatchResult matchBoundaries(const BoundaryMap& detected, const BoundaryMap& truth,
                            double tau, int margin) {
    MatchResult result;
    if (detected.width != truth.width || detected.height != truth.height
        || detected.width <= 0 || detected.height <= 0) {
        return result;
    }

    const int m = safeMargin(margin);
    const int width = detected.width;
    const int height = detected.height;

    std::vector<int> left;
    std::vector<int> right;
    left.reserve(4096);
    right.reserve(4096);
    for (int y = m; y < height - m; ++y) {
        for (int x = m; x < width - m; ++x) {
            if (detected.at(x, y)) left.push_back(y * width + x);
            if (truth.at(x, y)) right.push_back(y * width + x);
        }
    }

    result.nDetected = static_cast<long long>(left.size());
    result.nTruth = static_cast<long long>(right.size());
    if (left.empty() || right.empty()) return result;

    // Grille spatiale des pixels de verite. Une cellule de cote ceil(tau)
    // garantit qu'un voisin a distance <= tau est dans l'une des 9 cellules.
    const int cell = std::max(1, static_cast<int>(std::ceil(tau)));
    const int gridWidth = (width + cell - 1) / cell;
    const int gridHeight = (height + cell - 1) / cell;
    std::vector<std::vector<int>> grid(
        static_cast<std::size_t>(gridWidth) * gridHeight);
    for (std::size_t j = 0; j < right.size(); ++j) {
        const int index = right[j];
        const int x = index % width;
        const int y = index / width;
        grid[static_cast<std::size_t>(y / cell) * gridWidth + (x / cell)]
            .push_back(static_cast<int>(j));
    }

    std::vector<std::vector<int>> adjacency(left.size());
    const double tau2 = tau * tau;
    for (std::size_t i = 0; i < left.size(); ++i) {
        const int index = left[i];
        const int x = index % width;
        const int y = index / width;
        const int cx = x / cell;
        const int cy = y / cell;
        for (int gy = std::max(0, cy - 1); gy <= std::min(gridHeight - 1, cy + 1); ++gy) {
            for (int gx = std::max(0, cx - 1); gx <= std::min(gridWidth - 1, cx + 1); ++gx) {
                for (int j : grid[static_cast<std::size_t>(gy) * gridWidth + gx]) {
                    const int other = right[static_cast<std::size_t>(j)];
                    const int ox = other % width;
                    const int oy = other / width;
                    const double dx = static_cast<double>(x - ox);
                    const double dy = static_cast<double>(y - oy);
                    if (dx * dx + dy * dy <= tau2) adjacency[i].push_back(j);
                }
            }
        }
    }

    // Hopcroft-Karp : cardinalite maximale.
    const int nLeft = static_cast<int>(left.size());
    const int nRight = static_cast<int>(right.size());
    std::vector<int> matchLeft(static_cast<std::size_t>(nLeft), -1);
    std::vector<int> matchRight(static_cast<std::size_t>(nRight), -1);
    std::vector<int> distance(static_cast<std::size_t>(nLeft), -1);

    auto bfs = [&]() {
        std::queue<int> queue;
        bool foundFree = false;
        for (int i = 0; i < nLeft; ++i) {
            if (matchLeft[static_cast<std::size_t>(i)] == -1) {
                distance[static_cast<std::size_t>(i)] = 0;
                queue.push(i);
            } else {
                distance[static_cast<std::size_t>(i)] = -1;
            }
        }
        while (!queue.empty()) {
            const int i = queue.front();
            queue.pop();
            for (int j : adjacency[static_cast<std::size_t>(i)]) {
                const int next = matchRight[static_cast<std::size_t>(j)];
                if (next == -1) {
                    foundFree = true;
                } else if (distance[static_cast<std::size_t>(next)] == -1) {
                    distance[static_cast<std::size_t>(next)] =
                        distance[static_cast<std::size_t>(i)] + 1;
                    queue.push(next);
                }
            }
        }
        return foundFree;
    };

    auto dfs = [&](auto&& self, int i) -> bool {
        for (int j : adjacency[static_cast<std::size_t>(i)]) {
            const int next = matchRight[static_cast<std::size_t>(j)];
            if (next == -1
                || (distance[static_cast<std::size_t>(next)]
                        == distance[static_cast<std::size_t>(i)] + 1
                    && self(self, next))) {
                matchLeft[static_cast<std::size_t>(i)] = j;
                matchRight[static_cast<std::size_t>(j)] = i;
                return true;
            }
        }
        distance[static_cast<std::size_t>(i)] = -1;
        return false;
    };

    long long matches = 0;
    while (bfs()) {
        for (int i = 0; i < nLeft; ++i) {
            if (matchLeft[static_cast<std::size_t>(i)] == -1 && dfs(dfs, i))
                ++matches;
        }
    }

    result.matchedDetected = matches;
    result.matchedTruth = matches;
    return result;
}

Score bsdsFmeasure(const BoundaryMap& detected,
                   const std::vector<BoundaryMap>& annotations,
                   double tau, int margin,
                   MatchResult* aggregate) {
    long long sumDetected = 0;
    long long sumTruth = 0;
    long long matchedDetected = 0;
    long long matchedTruth = 0;
    for (const BoundaryMap& annotation : annotations) {
        const MatchResult match = matchBoundaries(detected, annotation, tau, margin);
        sumDetected += match.nDetected;
        sumTruth += match.nTruth;
        matchedDetected += match.matchedDetected;
        matchedTruth += match.matchedTruth;
    }
    if (aggregate) {
        aggregate->nDetected += sumDetected;
        aggregate->nTruth += sumTruth;
        aggregate->matchedDetected += matchedDetected;
        aggregate->matchedTruth += matchedTruth;
    }

    Score score;
    score.precision = sumDetected
        ? static_cast<double>(matchedDetected) / static_cast<double>(sumDetected) : 0.0;
    score.recall = sumTruth
        ? static_cast<double>(matchedTruth) / static_cast<double>(sumTruth) : 0.0;
    score.f = (score.precision + score.recall > 0.0)
        ? 2.0 * score.precision * score.recall / (score.precision + score.recall) : 0.0;
    return score;
}

BoundaryMap thresholdProbability(const GrayImage& probability, double threshold) {
    BoundaryMap map(probability.width, probability.height, 0);
    for (std::size_t k = 0; k < probability.data.size(); ++k)
        map.data[k] = probability.data[k] >= threshold ? 1 : 0;
    return map;
}

GrayImage nonMaximumSuppression(const GrayImage& probability, const GrayImage& gray,
                                double sigma, int radius) {
    const GrayImage smooth = gaussianBlur(gray, sigma);
    // NMS 3x3 (reference) : direction du Sobel du coeur TinyIMG.
    // NMS 7x7 (ablation experimentale H3) : variante 7x7 locale.
    const GrayImage direction = radius <= 1
        ? coreSobelDirection(smooth)
        : experimentalSobelDirection(smooth, radius);
    GrayImage result(probability.width, probability.height, 0.0f);

    for (int y = 1; y < probability.height - 1; ++y) {
        for (int x = 1; x < probability.width - 1; ++x) {
            double angle = static_cast<double>(direction.at(x, y)) * 180.0 / M_PI;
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

double sampleAveragePrecision(const std::vector<double>& probabilities,
                              const std::vector<std::uint8_t>& labels) {
    if (labels.empty()) return 0.0;
    std::vector<std::size_t> order(labels.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return probabilities[a] > probabilities[b];
    });

    long long positives = 0;
    for (std::uint8_t label : labels)
        if (label) ++positives;
    if (positives == 0) return 0.0;

    double averagePrecision = 0.0;
    long long tp = 0, fp = 0;
    long long previousTp = 0;
    std::size_t i = 0;
    while (i < order.size()) {
        std::size_t j = i;
        while (j + 1 < order.size()
               && probabilities[order[j + 1]] == probabilities[order[i]])
            ++j;
        for (std::size_t k = i; k <= j; ++k) {
            if (labels[order[k]]) ++tp;
            else ++fp;
        }
        const double precision = (tp + fp)
            ? static_cast<double>(tp) / static_cast<double>(tp + fp) : 0.0;
        averagePrecision += precision * static_cast<double>(tp - previousTp);
        previousTp = tp;
        i = j + 1;
    }
    return averagePrecision / static_cast<double>(positives);
}

}  // namespace h3
