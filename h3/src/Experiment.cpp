#include "h3/Experiment.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "h3/Dataset.hpp"
#include "h3/Features.hpp"
#include "h3/Jpeg.hpp"
#include "h3/LogisticRegression.hpp"
#include "h3/MatGroundTruth.hpp"
#include "h3/Metrics.hpp"
#include "h3/NyuReader.hpp"

namespace h3 {
namespace fs = std::filesystem;

namespace {

using Clock = std::chrono::steady_clock;

double secondsSince(const Clock::time_point& start) {
    return std::chrono::duration<double>(Clock::now() - start).count();
}

double toleranceFor(const ExperimentConfig& config, int width, int height) {
    return config.tau > 0.0 ? config.tau : tauForImage(width, height, config.tauScale);
}

FeatureConfig makeFeatureConfig(const ExperimentConfig& config, Operator op) {
    FeatureConfig feature;
    feature.op = op;
    feature.support = config.sobelSupport;
    feature.sigmas = {1.0, 2.0, 4.0};
    if (op == Operator::Tropical) {
        if (config.tropicalVariant == "flat7")
            feature.tropicalWeights = flat7x7Weights();
        else if (config.tropicalVariant == "flat3")
            feature.tropicalWeights = flat3x3Weights();
        else if (config.tropicalVariant == "weighted7")
            feature.tropicalWeights = weighted7x7Weights();
        else
            throw std::invalid_argument("Unknown tropical variant: " + config.tropicalVariant);
    }
    return feature;
}

std::string tropicalVariantLabel(const ExperimentConfig& config) {
    if (config.tropicalVariant == "flat7") return "plat 7x7";
    if (config.tropicalVariant == "flat3") return "plat 3x3";
    if (config.tropicalVariant == "weighted7") return "pondere 7x7";
    return config.tropicalVariant;
}

// Implementation exacte, ecrite dans run_config.csv et summary.txt pour
// qu'aucune mesure ne soit attribuee au mauvais code.
std::string sobelImplementationLabel(const ExperimentConfig& config) {
    return config.sobelSupport == 3
        ? "tinyimg-core:Sobel::magnitude-3x3"
        : "h3-experimental:Sobel-7x7";
}

std::string tropicalImplementationLabel(const ExperimentConfig& config) {
    return "tinyimg-core:Tropical::gradient-" + config.tropicalVariant;
}

bool isTinyimgTropicalReference(const ExperimentConfig& config) {
    return config.tropicalVariant == "flat3";
}

std::string tropicalWeightsLabel(const ExperimentConfig& config) {
    if (config.tropicalVariant == "flat3") return "0;0;Tropical::OFF;Tropical::OFF";
    if (config.tropicalVariant == "flat7") return "0;0;0;0";
    if (config.tropicalVariant == "weighted7") return "0;-4;-1.5;-13.5";
    return "unknown";
}

std::string nmsDirectionImplementationLabel(const ExperimentConfig& config) {
    if (config.nmsRadius <= 0) return "disabled";
    return config.nmsRadius <= 1
        ? "tinyimg-core:Sobel::direction-3x3"
        : "h3-experimental:Sobel-direction-7x7";
}

GrayImage thinProbability(const GrayImage& probability, const GrayImage& gray,
                          const ExperimentConfig& config) {
    if (config.nmsRadius <= 0) return probability;
    return nonMaximumSuppression(probability, gray, 1.0, config.nmsRadius);
}

// ---------------------------------------------------------------------------
// Convergence
// ---------------------------------------------------------------------------

struct Convergence {
    int e90 = 0;
    int e95 = 0;
    int e99 = 0;
    int eAuc95 = 0;
    int eAp95 = 0;
    int eFtau95 = 0;
    int eMinValLoss = 0;
    int eLoss95 = 0;
    double initialValLoss = 0.0;
    double minValLoss = 0.0;
    double bestF1 = 0.0;
    double bestAuc = 0.0;
    double bestAp = 0.0;
    double bestFtau = 0.0;
};

int firstEpochAtValLoss(const TrainResult& model, double target) {
    for (const EpochRecord& record : model.history)
        if (record.valLoss <= target) return record.epoch;
    return 0;
}

Convergence convergenceOf(const TrainResult& model,
                          const std::vector<std::pair<int, double>>& ftauHistory) {
    Convergence c;
    if (model.history.empty()) return c;

    c.initialValLoss = model.history.front().valLoss;
    c.minValLoss = model.history.front().valLoss;
    for (const EpochRecord& r : model.history) {
        c.minValLoss = std::min(c.minValLoss, r.valLoss);
        c.bestF1 = std::max(c.bestF1, r.valF1);
        c.bestAuc = std::max(c.bestAuc, r.valAuc);
        c.bestAp = std::max(c.bestAp, r.valAp);
    }
    for (const auto& entry : ftauHistory)
        c.bestFtau = std::max(c.bestFtau, entry.second);

    const double lossTarget =
        c.minValLoss + 0.05 * std::max(1e-12, c.initialValLoss - c.minValLoss);
    for (const EpochRecord& r : model.history) {
        if (c.e90 == 0 && c.bestF1 > 0.0 && r.valF1 >= 0.90 * c.bestF1) c.e90 = r.epoch;
        if (c.e95 == 0 && c.bestF1 > 0.0 && r.valF1 >= 0.95 * c.bestF1) c.e95 = r.epoch;
        if (c.e99 == 0 && c.bestF1 > 0.0 && r.valF1 >= 0.99 * c.bestF1) c.e99 = r.epoch;
        if (c.eAuc95 == 0 && c.bestAuc > 0.0 && r.valAuc >= 0.95 * c.bestAuc)
            c.eAuc95 = r.epoch;
        if (c.eAp95 == 0 && c.bestAp > 0.0 && r.valAp >= 0.95 * c.bestAp)
            c.eAp95 = r.epoch;
        if (c.eMinValLoss == 0 && r.valLoss <= c.minValLoss + 1e-12)
            c.eMinValLoss = r.epoch;
        if (c.eLoss95 == 0 && r.valLoss <= lossTarget) c.eLoss95 = r.epoch;
    }
    for (const auto& entry : ftauHistory) {
        if (c.eFtau95 == 0 && c.bestFtau > 0.0 && entry.second >= 0.95 * c.bestFtau)
            c.eFtau95 = entry.first;
    }
    return c;
}

// ---------------------------------------------------------------------------
// Pixel-level metrics on a balanced sample
// ---------------------------------------------------------------------------

struct SampleScore {
    double loss = 0.0;
    double precision = 0.0;
    double recall = 0.0;
    double f1 = 0.0;
    double auc = 0.0;
    double ap = 0.0;
};

SampleScore scoreSample(const TrainResult& model, const SampleSet& set) {
    SampleScore score;
    std::vector<double> probabilities(static_cast<std::size_t>(set.size()), 0.0);
    for (int i = 0; i < set.size(); ++i) {
        const double p = LogisticRegression::predict(model, set.row(i));
        probabilities[static_cast<std::size_t>(i)] = p;
        const double y = static_cast<double>(set.y[static_cast<std::size_t>(i)]);
        const double q = std::min(1.0 - 1e-15, std::max(1e-15, p));
        score.loss += -(y * std::log(q) + (1.0 - y) * std::log(1.0 - q));
    }
    score.loss /= std::max(1, set.size());
    score.f1 = sampleF1(probabilities, set.y, 0.5, &score.precision, &score.recall);
    score.auc = sampleAuc(probabilities, set.y);
    score.ap = sampleAveragePrecision(probabilities, set.y);
    return score;
}

// ---------------------------------------------------------------------------
// Inference
// ---------------------------------------------------------------------------

GrayImage predictProbability(const GrayImage& gray, const FeatureMaps& maps,
                             int nFeatures, const std::vector<double>& weightsRaw,
                             double biasRaw) {
    GrayImage probability(gray.width, gray.height, 0.0f);
    const std::size_t plane = static_cast<std::size_t>(gray.width) * gray.height;
    for (int y = 0; y < gray.height; ++y) {
        for (int x = 0; x < gray.width; ++x) {
            const std::size_t offset = static_cast<std::size_t>(y) * gray.width + x;
            double score = biasRaw;
            for (int f = 0; f < nFeatures; ++f)
                score += weightsRaw[static_cast<std::size_t>(f)]
                       * maps.data[static_cast<std::size_t>(f) * plane + offset];
            probability.data[offset] = static_cast<float>(LogisticRegression::sigmoid(score));
        }
    }
    return probability;
}

GrayImage predictProbability(const GrayImage& gray, const FeatureMaps& maps,
                             const TrainResult& model) {
    return predictProbability(gray, maps, model.nFeatures, model.weightsRaw, model.biasRaw);
}

// ---------------------------------------------------------------------------
// Threshold calibration on validation images
// ---------------------------------------------------------------------------

struct PreparedImage {
    GrayImage thin;   // probabilite apres NMS
    std::vector<BoundaryMap> annotations;
    TruthContext consensusTruth;
    double tau = 0.0;
    std::string name;
};

std::vector<PreparedImage> prepareValidationImages(const std::vector<BsrItem>& items,
                                                   const FeatureExtractor& extractor,
                                                   const TrainResult& model,
                                                   int limit,
                                                   int firstIndex,
                                                   const ExperimentConfig& config) {
    std::vector<PreparedImage> prepared;
    const int begin = std::max(0, std::min(firstIndex, static_cast<int>(items.size())));
    const int available = static_cast<int>(items.size()) - begin;
    const int count = (limit > 0) ? std::min(limit, available) : available;
    extractor.resetOperatorSeconds();
    for (int i = begin; i < begin + count; ++i) {
        const BsrItem& item = items[static_cast<std::size_t>(i)];
        const RGBImage rgb = readJpeg(item.imagePath);
        const GrayImage gray = toGrayscale(rgb);
        const GroundTruth votes = readBsdsGroundTruth(item.groundTruthPath);
        if (gray.width != votes.width || gray.height != votes.height)
            continue;

        const FeatureMaps maps = extractor.compute(gray);
        const GrayImage probability = predictProbability(gray, maps, model);
        PreparedImage entry;
        entry.thin = thinProbability(probability, gray, config);
        entry.annotations = votes.annotations;
        const double tau = toleranceFor(config, gray.width, gray.height);
        entry.consensusTruth = prepareTruth(unionOfVotes(votes), tau, config.margin);
        entry.tau = tau;
        entry.name = fs::path(item.imagePath).filename().string();
        prepared.push_back(std::move(entry));
    }
    return prepared;
}

struct ThresholdPoint {
    double threshold = 0.0;
    double meanF = 0.0;
    double meanConsensusF = 0.0;
    double globalF = 0.0;
};

ThresholdChoice chooseThreshold(const std::vector<PreparedImage>& prepared,
                                const ExperimentConfig& config,
                                std::vector<ThresholdPoint>* curve = nullptr) {
    ThresholdChoice best;
    best.f1 = -1.0;
    if (prepared.empty()) return best;

    for (int step = 1; step <= 99; ++step) {
        const double threshold = 0.01 * step;
        double sumF = 0.0;
        double sumFc = 0.0;
        MatchResult total;
        for (const PreparedImage& image : prepared) {
            const BoundaryMap detected = thresholdProbability(image.thin, threshold);
            const Score score = bsdsFmeasure(
                detected, image.annotations, image.tau, config.margin, &total);
            const Score consensus = consensusFmeasurePrepared(
                detected, image.consensusTruth, image.tau, config.margin);
            sumF += score.f;
            sumFc += consensus.f;
        }
        const double n = static_cast<double>(prepared.size());
        const double globalPrecision = total.nDetected
            ? static_cast<double>(total.matchedDetected) / total.nDetected : 0.0;
        const double globalRecall = total.nTruth
            ? static_cast<double>(total.matchedTruth) / total.nTruth : 0.0;
        const double globalF = (globalPrecision + globalRecall > 0.0)
            ? 2.0 * globalPrecision * globalRecall / (globalPrecision + globalRecall)
            : 0.0;
        if (curve) curve->push_back({threshold, sumF / n, sumFc / n, globalF});
        if (globalF > best.f1) {
            best.f1 = globalF;
            best.precision = globalPrecision;
            best.recall = globalRecall;
            best.meanImageF = sumF / n;
            best.consensusF1 = sumFc / n;
            best.threshold = threshold;
        }
    }
    return best;
}

// ---------------------------------------------------------------------------
// Convergence images (features cached once)
// ---------------------------------------------------------------------------

struct ConvergenceImage {
    GrayImage gray;
    FeatureMaps maps;
    std::vector<BoundaryMap> annotations;
    double tau = 0.0;
    std::string name;
};

std::vector<ConvergenceImage> prepareConvergenceImages(const std::vector<BsrItem>& items,
                                                       const FeatureExtractor& extractor,
                                                       int limit,
                                                       const ExperimentConfig& config) {
    std::vector<ConvergenceImage> prepared;
    const int count = (limit > 0) ? std::min(limit, static_cast<int>(items.size()))
                                  : static_cast<int>(items.size());
    for (int i = 0; i < count; ++i) {
        const BsrItem& item = items[static_cast<std::size_t>(i)];
        const RGBImage rgb = readJpeg(item.imagePath);
        const GrayImage gray = toGrayscale(rgb);
        const GroundTruth votes = readBsdsGroundTruth(item.groundTruthPath);
        if (gray.width != votes.width || gray.height != votes.height)
            continue;

        ConvergenceImage entry;
        entry.gray = gray;
        entry.maps = extractor.compute(gray);
        entry.annotations = votes.annotations;
        entry.tau = toleranceFor(config, gray.width, gray.height);
        entry.name = fs::path(item.imagePath).filename().string();
        prepared.push_back(std::move(entry));
    }
    return prepared;
}

double globalFtauAtThreshold(const EpochSnapshot& snapshot,
                           const std::vector<ConvergenceImage>& images,
                           const ExperimentConfig& config,
                           double threshold) {
    if (images.empty()) return 0.0;
    MatchResult total;
    for (const ConvergenceImage& image : images) {
        const GrayImage probability = predictProbability(
            image.gray, image.maps, static_cast<int>(snapshot.weightsRaw.size()),
            snapshot.weightsRaw, snapshot.biasRaw);
        const GrayImage thinned = thinProbability(probability, image.gray, config);
        const BoundaryMap detected = thresholdProbability(thinned, threshold);
        bsdsFmeasure(detected, image.annotations, image.tau, config.margin, &total);
    }
    const double precision = total.nDetected
        ? static_cast<double>(total.matchedDetected) / total.nDetected : 0.0;
    const double recall = total.nTruth
        ? static_cast<double>(total.matchedTruth) / total.nTruth : 0.0;
    return (precision + recall > 0.0)
        ? 2.0 * precision * recall / (precision + recall) : 0.0;
}

// ---------------------------------------------------------------------------
// Evaluation on image sets
// ---------------------------------------------------------------------------

TestSummary evaluateBsr(const std::vector<BsrItem>& items,
                        const FeatureExtractor& extractor,
                        const TrainResult& model,
                        double threshold,
                        const ExperimentConfig& config,
                        int limit) {
    const auto start = Clock::now();
    TestSummary summary;
    const int count = (limit > 0) ? std::min(limit, static_cast<int>(items.size()))
                                  : static_cast<int>(items.size());
    extractor.resetOperatorSeconds();
    for (int i = 0; i < count; ++i) {
        const BsrItem& item = items[static_cast<std::size_t>(i)];
        const RGBImage rgb = readJpeg(item.imagePath);
        const GrayImage gray = toGrayscale(rgb);
        const GroundTruth votes = readBsdsGroundTruth(item.groundTruthPath);
        if (gray.width != votes.width || gray.height != votes.height)
            continue;

        const FeatureMaps maps = extractor.compute(gray);
        const GrayImage probability = predictProbability(gray, maps, model);
        const GrayImage thinned = thinProbability(probability, gray, config);
        const BoundaryMap detected = thresholdProbability(thinned, threshold);
        const double tau = toleranceFor(config, gray.width, gray.height);
        MatchResult counts;
        const Score score = bsdsFmeasure(
            detected, votes.annotations, tau, config.margin, &counts);
        const Score consensus = consensusFmeasure(
            detected, unionOfVotes(votes), tau, config.margin);

        summary.nDetected += counts.nDetected;
        summary.nTruth += counts.nTruth;
        summary.matchedDetected += counts.matchedDetected;
        summary.matchedTruth += counts.matchedTruth;
        summary.meanPrecision += score.precision;
        summary.meanRecall += score.recall;
        summary.meanF += score.f;
        summary.meanConsensusPrecision += consensus.precision;
        summary.meanConsensusRecall += consensus.recall;
        summary.meanConsensusF += consensus.f;
        summary.perImageF.push_back(score.f);
        summary.perImageConsensusF.push_back(consensus.f);
        summary.imageNames.push_back(fs::path(item.imagePath).filename().string());
        ++summary.nImages;
    }
    if (summary.nImages > 0) {
        const double n = summary.nImages;
        summary.meanPrecision /= n;
        summary.meanRecall /= n;
        summary.meanF /= n;
        summary.meanConsensusPrecision /= n;
        summary.meanConsensusRecall /= n;
        summary.meanConsensusF /= n;
    }
    summary.globalPrecision = summary.nDetected
        ? static_cast<double>(summary.matchedDetected) / summary.nDetected : 0.0;
    summary.globalRecall = summary.nTruth
        ? static_cast<double>(summary.matchedTruth) / summary.nTruth : 0.0;
    summary.globalF = (summary.globalPrecision + summary.globalRecall > 0.0)
        ? 2.0 * summary.globalPrecision * summary.globalRecall
          / (summary.globalPrecision + summary.globalRecall)
        : 0.0;
    summary.seconds = secondsSince(start);
    summary.operatorSeconds = extractor.operatorSeconds();
    return summary;
}

BoundaryMap nyuLabelBoundaries(const std::vector<std::uint16_t>& labels, int width, int height) {
    BoundaryMap map(width, height, 0);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const std::uint16_t value = labels[static_cast<std::size_t>(y) * width + x];
            if (x + 1 < width && labels[static_cast<std::size_t>(y) * width + x + 1] != value)
                map.at(x, y) = 1;
            if (y + 1 < height && labels[static_cast<std::size_t>(y + 1) * width + x] != value)
                map.at(x, y) = 1;
        }
    }
    return map;
}

// Discontinuites de profondeur : norme du gradient central, seuil en metres
// par pixel, puis suppression des non-maxima pour obtenir une carte fine.
BoundaryMap nyuDepthBoundaries(const std::vector<float>& depth, int width, int height,
                               double threshold) {
    GrayImage magnitude(width, height, 0.0f);
    GrayImage gx(width, height, 0.0f);
    GrayImage gy(width, height, 0.0f);
    for (int y = 1; y < height - 1; ++y) {
        for (int x = 1; x < width - 1; ++x) {
            const float centre = depth[static_cast<std::size_t>(y) * width + x];
            if (!(centre > 0.0f) || centre > 20.0f) continue;
            const float left = depth[static_cast<std::size_t>(y) * width + x - 1];
            const float right = depth[static_cast<std::size_t>(y) * width + x + 1];
            const float up = depth[static_cast<std::size_t>(y - 1) * width + x];
            const float down = depth[static_cast<std::size_t>(y + 1) * width + x];
            if (!(left > 0.0f) || !(right > 0.0f) || !(up > 0.0f) || !(down > 0.0f))
                continue;
            const float dx = 0.5f * (right - left);
            const float dy = 0.5f * (down - up);
            gx.at(x, y) = dx;
            gy.at(x, y) = dy;
            magnitude.at(x, y) = std::sqrt(dx * dx + dy * dy);
        }
    }

    BoundaryMap map(width, height, 0);
    for (int y = 1; y < height - 1; ++y) {
        for (int x = 1; x < width - 1; ++x) {
            const float value = magnitude.at(x, y);
            if (value < static_cast<float>(threshold)) continue;
            double angle = std::atan2(static_cast<double>(gy.at(x, y)),
                                      static_cast<double>(gx.at(x, y))) * 180.0 / M_PI;
            if (angle < 0.0) angle += 180.0;
            int dx = 1, dy = 0;
            if (angle >= 22.5 && angle < 67.5) { dx = 1; dy = 1; }
            else if (angle >= 67.5 && angle < 112.5) { dx = 0; dy = 1; }
            else if (angle >= 112.5 && angle < 157.5) { dx = -1; dy = 1; }
            const float forward = magnitude.at(x + dx, y + dy);
            const float backward = magnitude.at(x - dx, y - dy);
            if (value >= forward && value > backward) map.at(x, y) = 1;
        }
    }
    return map;
}

struct NyuSummary {
    TestSummary depth;
    TestSummary labels;
};

NyuSummary evaluateNyu(const std::string& nyuPath,
                       const FeatureExtractor& extractor,
                       const TrainResult& model,
                       double threshold,
                       const ExperimentConfig& config,
                       int limit) {
    const auto start = Clock::now();
    NyuSummary result;
    NyuReader reader(nyuPath);
    const int count = (limit > 0) ? std::min(limit, reader.count()) : reader.count();
    extractor.resetOperatorSeconds();
    for (int i = 0; i < count; ++i) {
        const int index = (count == reader.count())
            ? i
            : static_cast<int>((static_cast<long long>(i) * reader.count()) / count);
        const RGBImage rgb = reader.readImage(index);
        const GrayImage gray = toGrayscale(rgb);
        const std::vector<std::uint16_t> labels = reader.readLabels(index);
        const std::vector<float> depth = reader.readDepth(index);
        const BoundaryMap depthTruth = nyuDepthBoundaries(
            depth, gray.width, gray.height, config.nyuDepthThreshold);
        const BoundaryMap labelTruth = nyuLabelBoundaries(labels, gray.width, gray.height);

        const FeatureMaps maps = extractor.compute(gray);
        const GrayImage probability = predictProbability(gray, maps, model);
        const GrayImage thinned = thinProbability(probability, gray, config);
        const BoundaryMap detected = thresholdProbability(thinned, threshold);
        const double tau = toleranceFor(config, gray.width, gray.height);

        MatchResult depthCounts;
        MatchResult labelCounts;
        const Score depthScore = bsdsFmeasure(
            detected, std::vector<BoundaryMap>{depthTruth}, tau, config.margin, &depthCounts);
        const Score labelScore = bsdsFmeasure(
            detected, std::vector<BoundaryMap>{labelTruth}, tau, config.margin, &labelCounts);

        result.depth.nDetected += depthCounts.nDetected;
        result.depth.nTruth += depthCounts.nTruth;
        result.depth.matchedDetected += depthCounts.matchedDetected;
        result.depth.matchedTruth += depthCounts.matchedTruth;
        result.labels.nDetected += labelCounts.nDetected;
        result.labels.nTruth += labelCounts.nTruth;
        result.labels.matchedDetected += labelCounts.matchedDetected;
        result.labels.matchedTruth += labelCounts.matchedTruth;
        result.depth.meanPrecision += depthScore.precision;
        result.depth.meanRecall += depthScore.recall;
        result.depth.meanF += depthScore.f;
        result.depth.perImageF.push_back(depthScore.f);
        result.depth.imageNames.push_back("nyu_" + std::to_string(index));

        result.labels.meanPrecision += labelScore.precision;
        result.labels.meanRecall += labelScore.recall;
        result.labels.meanF += labelScore.f;
        result.labels.perImageF.push_back(labelScore.f);
        result.labels.imageNames.push_back("nyu_" + std::to_string(index));
        ++result.depth.nImages;
        ++result.labels.nImages;
    }
    if (result.depth.nImages > 0) {
        const double n = result.depth.nImages;
        result.depth.meanPrecision /= n;
        result.depth.meanRecall /= n;
        result.depth.meanF /= n;
        result.labels.meanPrecision /= n;
        result.labels.meanRecall /= n;
        result.labels.meanF /= n;
    }
    auto finishGlobal = [](TestSummary& summary) {
        summary.globalPrecision = summary.nDetected
            ? static_cast<double>(summary.matchedDetected) / summary.nDetected : 0.0;
        summary.globalRecall = summary.nTruth
            ? static_cast<double>(summary.matchedTruth) / summary.nTruth : 0.0;
        summary.globalF = (summary.globalPrecision + summary.globalRecall > 0.0)
            ? 2.0 * summary.globalPrecision * summary.globalRecall
              / (summary.globalPrecision + summary.globalRecall)
            : 0.0;
    };
    finishGlobal(result.depth);
    finishGlobal(result.labels);
    const double seconds = secondsSince(start);
    result.depth.seconds = seconds;
    result.labels.seconds = seconds;
    result.depth.operatorSeconds = extractor.operatorSeconds();
    result.labels.operatorSeconds = extractor.operatorSeconds();
    return result;
}

// ---------------------------------------------------------------------------
// Statistics
// ---------------------------------------------------------------------------

void bootstrapDelta(const std::vector<double>& tropical,
                    const std::vector<double>& sobel,
                    double& meanDelta, double& lo, double& hi,
                    double& effectSize, int& wins, int& ties) {
    const std::size_t n = std::min(tropical.size(), sobel.size());
    meanDelta = 0.0;
    lo = hi = 0.0;
    effectSize = 0.0;
    wins = ties = 0;
    if (n == 0) return;

    std::vector<double> differences(n);
    double sumSquares = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        differences[i] = tropical[i] - sobel[i];
        meanDelta += differences[i];
        if (differences[i] > 1e-12) ++wins;
        else if (std::fabs(differences[i]) <= 1e-12) ++ties;
    }
    meanDelta /= n;
    for (double difference : differences)
        sumSquares += (difference - meanDelta) * (difference - meanDelta);
    const double sd = (n > 1) ? std::sqrt(sumSquares / (n - 1)) : 0.0;
    effectSize = (sd > 1e-12) ? meanDelta / sd : 0.0;

    std::mt19937 rng(7);
    std::uniform_int_distribution<std::size_t> pick(0, n - 1);
    std::vector<double> means;
    means.reserve(10000);
    for (int b = 0; b < 10000; ++b) {
        double sum = 0.0;
        for (std::size_t i = 0; i < n; ++i) sum += differences[pick(rng)];
        means.push_back(sum / n);
    }
    std::sort(means.begin(), means.end());
    lo = means[250];
    hi = means[9749];
}

double meanOf(const std::vector<double>& values) {
    if (values.empty()) return 0.0;
    return std::accumulate(values.begin(), values.end(), 0.0) / values.size();
}

double stddevOf(const std::vector<double>& values) {
    if (values.size() < 2) return 0.0;
    const double mean = meanOf(values);
    double sum = 0.0;
    for (double v : values) sum += (v - mean) * (v - mean);
    return std::sqrt(sum / (values.size() - 1));
}

std::string fmt(double v, int precision = 4) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << v;
    return oss.str();
}

}  // namespace

// ---------------------------------------------------------------------------
// Driver
// ---------------------------------------------------------------------------

void runExperiment(const ExperimentConfig& config) {
    fs::create_directories(config.outDir);

    const std::vector<BsrItem> trainItems = listBsrSplit(config.bsrRoot, "train");
    const std::vector<BsrItem> valItems = listBsrSplit(config.bsrRoot, "val");
    const std::vector<BsrItem> testItems = listBsrSplit(config.bsrRoot, "test");

    std::cout << "BSDS500 : " << trainItems.size() << " train, "
              << valItems.size() << " val, " << testItems.size() << " test\n";
    std::cout << "Sortie : " << config.outDir << "\n";

    const std::uint32_t poolSeed = config.seeds.empty() ? 12345u : config.seeds.front();

    std::ofstream valCsv(fs::path(config.outDir) / "learning_curve_val.csv");
    valCsv << "operator,seed,train_images,n_samples,best_epoch,epochs_to_90,epochs_to_95,"
              "epochs_to_99,epochs_to_auc95,epochs_to_ap95,epochs_to_ftau95,"
              "epochs_to_min_val_loss,epochs_to_loss_95,train_seconds,threshold,"
              "val_pixel_precision,val_pixel_recall,val_pixel_f1,val_auc,val_ap,"
              "val_f1_tau,val_precision_tau,val_recall_tau,val_f1_consensus,train_loss\n";

    std::ofstream testCsv(fs::path(config.outDir) / "learning_curve_test.csv");
    testCsv << "operator,seed,train_images,test_images,mean_precision,mean_recall,mean_f,"
               "mean_f_consensus,seconds\n";

    std::ofstream convergenceCsv(fs::path(config.outDir) / "convergence.csv");
    convergenceCsv << "operator,seed,train_images,epoch,train_loss,val_loss,val_f1,"
                      "val_auc,val_ap,val_f1_tau_calibrated,val_f1_tau_05\n";

    std::ofstream targetCsv(fs::path(config.outDir) / "convergence_targets.csv");
    targetCsv << "operator,seed,train_images,target_val_loss,epoch\n";

    std::ofstream finalCsv(fs::path(config.outDir) / "final_test.csv");
    finalCsv << "operator,seed,images,threshold,mean_precision,mean_recall,mean_f,"
                "global_precision,global_recall,global_f,"
                "mean_precision_consensus,mean_recall_consensus,mean_f_consensus,"
                "seconds,operator_seconds\n";

    std::ofstream perImageCsv(fs::path(config.outDir) / "per_image_test.csv");
    perImageCsv << "operator,seed,image,f1,f1_consensus\n";

    std::ofstream nyuCsv(fs::path(config.outDir) / "nyu_ood.csv");
    nyuCsv << "operator,seed,truth,images,threshold,mean_precision,mean_recall,mean_f,"
              "global_precision,global_recall,global_f,mean_f_consensus,seconds\n";

    std::ofstream seedCsv(fs::path(config.outDir) / "seed_robustness.csv");
    seedCsv << "operator,seed,train_images,epochs_to_90,epochs_to_95,epochs_to_99,"
               "epochs_to_auc95,epochs_to_ap95,epochs_to_loss_95,train_seconds,threshold,"
               "test_images,mean_precision,mean_recall,mean_f\n";

    std::ofstream costCsv(fs::path(config.outDir) / "cost.csv");
    costCsv << "operator,stage,images,seconds,seconds_per_image,operator_seconds,"
               "operator_seconds_per_image\n";

    std::ofstream thresholdCsv(fs::path(config.outDir) / "threshold_curve.csv");
    thresholdCsv << "operator,seed,train_images,threshold,mean_f,mean_f_consensus,global_f\n";

    // Resultats conserves pour le resume final.
    TestSummary finalSobel, finalTropical;
    double finalThresholdSobel = 0.5, finalThresholdTropical = 0.5;
    std::vector<double> seedDeltaF;
    std::vector<double> seedF1Sobel, seedF1Tropical;
    std::vector<std::vector<double>> seedPerImageSobel, seedPerImageTropical;
    std::vector<std::vector<std::vector<double>>> allSeedImages(2);  // 0=Sobel, 1=Tropical
    struct CurvePoint { int images; double f; double consensus; };
    std::vector<CurvePoint> curveSobel, curveTropical;
    struct ConvergenceSummary {
        int e90 = 0, e95 = 0, e99 = 0, eAuc95 = 0, eAp95 = 0, eFtau95 = 0;
        int eLoss95 = 0, eMinValLoss = 0;
        int targetEpochs[6] = {0, 0, 0, 0, 0, 0};
        double minValLoss = 0.0;
        double trainLoss = 0.0, seconds = 0.0;
    };
    ConvergenceSummary convSobel, convTropical;
    struct CostSummary {
        double poolSeconds = 0.0, poolOperatorSeconds = 0.0;
        double valSeconds = 0.0, valOperatorSeconds = 0.0;
        double testSeconds = 0.0, testOperatorSeconds = 0.0;
        int testImages = 0;
    };
    CostSummary costSobel, costTropical;
    int effectiveMargin = 0;

    for (Operator op : {Operator::Sobel, Operator::Tropical}) {
        const std::string opName = operatorName(op);
        std::cout << "\n=== Operateur " << opName;
        if (op == Operator::Tropical) std::cout << " (" << tropicalVariantLabel(config) << ")";
        else std::cout << " (" << config.sobelSupport << "x" << config.sobelSupport << ")";
        std::cout << " ===\n";

        ExperimentConfig effective = config;
        const FeatureExtractor extractor(makeFeatureConfig(config, op));
        effective.margin = extractor.margin();
        effectiveMargin = extractor.margin();
        CostSummary& cost = (op == Operator::Sobel) ? costSobel : costTropical;
        std::cout << "Caracteristiques : " << extractor.nFeatures()
                  << " (marge " << extractor.margin() << " px, rayon operateur "
                  << extractor.operatorRadius() << ")\n";

        std::cout << "Extraction des caracteristiques d'entrainement (pool)...\n";
        auto start = Clock::now();
        const SampleSet pool = buildSampleSet(
            trainItems, extractor, config.poolPositivesPerImage, config.poolNegativesPerImage,
            config.minVotes, config.negativeMargin, poolSeed, config.verbose);
        const double poolSeconds = secondsSince(start);
        cost.poolSeconds = poolSeconds;
        cost.poolOperatorSeconds = pool.operatorSeconds;
        std::cout << "  " << pool.size() << " pixels sur " << pool.nImages()
                  << " images en " << fmt(poolSeconds, 1) << " s\n";
        costCsv << opName << ",train_pool," << pool.nImages() << ',' << fmt(poolSeconds)
                << ',' << fmt(poolSeconds / std::max(1, pool.nImages()), 4)
                << ',' << fmt(pool.operatorSeconds)
                << ',' << fmt(pool.operatorSeconds / std::max(1, pool.nImages()), 4) << '\n';

        std::cout << "Extraction des caracteristiques de validation...\n";
        start = Clock::now();
        const SampleSet val = buildSampleSet(
            valItems, extractor, config.positivesPerImage, config.negativesPerImage,
            config.minVotes, config.negativeMargin, poolSeed + 1u, config.verbose);
        const double valSeconds = secondsSince(start);
        cost.valSeconds = valSeconds;
        cost.valOperatorSeconds = val.operatorSeconds;
        std::cout << "  " << val.size() << " pixels sur " << val.nImages()
                  << " images en " << fmt(valSeconds, 1) << " s\n";
        costCsv << opName << ",val_pool," << val.nImages() << ',' << fmt(valSeconds)
                << ',' << fmt(valSeconds / std::max(1, val.nImages()), 4)
                << ',' << fmt(val.operatorSeconds)
                << ',' << fmt(val.operatorSeconds / std::max(1, val.nImages()), 4) << '\n';

        // Images de convergence : sous-ensemble fixe, disjoint des images de
        // calibration du seuil.
        const std::vector<ConvergenceImage> convergenceImages =
            prepareConvergenceImages(valItems, extractor, config.convergenceImages, effective);

        // Modele principal : graine 0, courbe d'apprentissage complete.
        const std::uint32_t mainSeed = config.seeds.empty() ? 12345u : config.seeds.front();
        const SampleSet trainPool = subsamplePerImage(
            pool, config.positivesPerImage, config.negativesPerImage, mainSeed);

        TrainResult fullModel;
        int fullTrainImages = 0;
        double fullThreshold = 0.5;

        for (int requested : config.trainSizes) {
            const int nImages = std::min(requested, trainPool.nImages());
            if (nImages <= 0) continue;
            const int nSamples = trainPool.offsets[static_cast<std::size_t>(nImages)];
            if (nSamples < 100) continue;

            const bool isFullModel = (requested == config.trainSizes.back());
            std::cout << "  entrainement " << nImages << " images ("
                      << nSamples << " pixels)...\n";
            LogisticConfig logistic;
            logistic.maxEpochs = config.maxEpochs;
            logistic.evalEvery = config.evalEvery;
            logistic.learningRate = config.learningRate;
            logistic.l2 = config.l2;
            logistic.patience = 0;
            logistic.verbose = config.verbose;
            logistic.recordSnapshots = isFullModel;

            LogisticRegression regression;
            TrainResult model = regression.fit(
                trainPool.X.data(), trainPool.y.data(), nSamples, trainPool.nFeatures,
                val.X.data(), val.y.data(), val.size(), logistic);

            const SampleScore sampleScore = scoreSample(model, val);

            start = Clock::now();
            const std::vector<PreparedImage> prepared = prepareValidationImages(
                valItems, extractor, model, config.thresholdImages,
                config.convergenceImages, effective);
            std::vector<ThresholdPoint> sweep;
            const ThresholdChoice threshold = chooseThreshold(prepared, effective, &sweep);
            const double thresholdSeconds = secondsSince(start);

            // Trajectoire F_BSDS sur les images de convergence. Le critere de
            // convergence pre-specifie utilise le seuil fixe 0,5 ; le seuil
            // calibre une seule fois sur d'autres images sert de sensibilite
            // (jamais reoptimise par epoque).
            std::vector<std::pair<int, double>> ftauCalibratedHistory;
            std::vector<std::pair<int, double>> ftauHistory;
            if (isFullModel) {
                for (const EpochSnapshot& snapshot : model.snapshots) {
                    ftauCalibratedHistory.emplace_back(
                        snapshot.epoch,
                        globalFtauAtThreshold(snapshot, convergenceImages, effective,
                                            threshold.threshold));
                    ftauHistory.emplace_back(
                        snapshot.epoch,
                        globalFtauAtThreshold(snapshot, convergenceImages, effective, 0.5));
                }
            }

            const Convergence convergence = convergenceOf(model, ftauHistory);

            if (isFullModel) {
                for (const ThresholdPoint& entry : sweep)
                    thresholdCsv << opName << ',' << mainSeed << ',' << nImages << ','
                                 << fmt(entry.threshold, 2) << ',' << fmt(entry.meanF, 6)
                                 << ',' << fmt(entry.meanConsensusF, 6) << ','
                                 << fmt(entry.globalF, 6) << '\n';
            }

            valCsv << opName << ',' << mainSeed << ',' << nImages << ',' << nSamples << ','
                   << model.bestEpoch << ',' << convergence.e90 << ','
                   << convergence.e95 << ',' << convergence.e99 << ','
                   << convergence.eAuc95 << ',' << convergence.eAp95 << ','
                   << convergence.eFtau95 << ',' << convergence.eMinValLoss << ','
                   << convergence.eLoss95 << ','
                   << fmt(model.trainSeconds) << ',' << fmt(threshold.threshold) << ','
                   << fmt(sampleScore.precision) << ',' << fmt(sampleScore.recall) << ','
                   << fmt(sampleScore.f1) << ',' << fmt(sampleScore.auc) << ','
                   << fmt(sampleScore.ap) << ',' << fmt(threshold.f1) << ','
                   << fmt(threshold.precision) << ',' << fmt(threshold.recall) << ','
                   << fmt(threshold.consensusF1) << ','
                   << fmt(model.finalTrainLoss, 6) << '\n';

            // Trajectoire detaillee : seulement pour le modele plein, seul modele
            // dont les snapshots sont enregistres. Les autres tailles n'ont pas
            // de F_BSDS par epoque ; ne pas ecrire de lignes a zero trompeuses.
            if (isFullModel) {
                std::map<int, double> ftauByEpoch;
                std::map<int, double> ftau05ByEpoch;
                for (const auto& entry : ftauCalibratedHistory) ftauByEpoch[entry.first] = entry.second;
                for (const auto& entry : ftauHistory) ftau05ByEpoch[entry.first] = entry.second;
                for (const EpochRecord& record : model.history) {
                    const auto it = ftauByEpoch.find(record.epoch);
                    const auto it05 = ftau05ByEpoch.find(record.epoch);
                    convergenceCsv << opName << ',' << mainSeed << ',' << nImages << ','
                                   << record.epoch << ',' << fmt(record.trainLoss, 6) << ','
                                   << fmt(record.valLoss, 6) << ',' << fmt(record.valF1, 6) << ','
                                   << fmt(record.valAuc, 6) << ',' << fmt(record.valAp, 6) << ','
                                   << (it == ftauByEpoch.end() ? "" : fmt(it->second, 6))
                                   << ',' << (it05 == ftau05ByEpoch.end() ? "" : fmt(it05->second, 6))
                                   << '\n';
                }
            }

            for (double target : {0.60, 0.55, 0.50, 0.47, 0.45, 0.44}) {
                targetCsv << opName << ',' << mainSeed << ',' << nImages << ','
                          << fmt(target, 2) << ',' << firstEpochAtValLoss(model, target) << '\n';
            }

            std::cout << "    bestEpoch=" << model.bestEpoch
                      << " valF1=" << fmt(sampleScore.f1)
                      << " valAUC=" << fmt(sampleScore.auc)
                      << " valAP=" << fmt(sampleScore.ap)
                      << " Ftau=" << fmt(threshold.f1)
                      << " seuil=" << fmt(threshold.threshold)
                      << " eF1-95=" << convergence.e95
                      << " eAUC-95=" << convergence.eAuc95
                      << " eAP-95=" << convergence.eAp95
                      << " eFtau-95=" << convergence.eFtau95
                      << " eLoss95=" << convergence.eLoss95
                      << " train=" << fmt(model.trainSeconds, 2) << " s"
                      << " seuil_cal=" << fmt(thresholdSeconds, 2) << " s\n";

            if (config.testCurveLimit != 0) {
                const TestSummary test = evaluateBsr(
                    testItems, extractor, model, threshold.threshold, effective,
                    config.testCurveLimit);
                testCsv << opName << ',' << mainSeed << ',' << nImages << ',' << test.nImages
                        << ',' << fmt(test.meanPrecision) << ',' << fmt(test.meanRecall) << ','
                        << fmt(test.meanF) << ',' << fmt(test.meanConsensusF) << ','
                        << fmt(test.seconds) << '\n';
                std::cout << "    test (" << test.nImages << " images) F=" << fmt(test.meanF)
                          << " P=" << fmt(test.meanPrecision)
                          << " R=" << fmt(test.meanRecall)
                          << " F_consensus=" << fmt(test.meanConsensusF) << '\n';
                (op == Operator::Sobel ? curveSobel : curveTropical)
                    .push_back({nImages, test.meanF, test.meanConsensusF});
            }

            fullModel = std::move(model);
            fullTrainImages = nImages;
            fullThreshold = threshold.threshold;

            if (isFullModel) {
                ConvergenceSummary summaryRecord;
                summaryRecord.e90 = convergence.e90;
                summaryRecord.e95 = convergence.e95;
                summaryRecord.e99 = convergence.e99;
                summaryRecord.eAuc95 = convergence.eAuc95;
                summaryRecord.eAp95 = convergence.eAp95;
                summaryRecord.eFtau95 = convergence.eFtau95;
                summaryRecord.eLoss95 = convergence.eLoss95;
                summaryRecord.eMinValLoss = convergence.eMinValLoss;
                summaryRecord.trainLoss = fullModel.finalTrainLoss;
                summaryRecord.minValLoss = convergence.minValLoss;
                summaryRecord.seconds = fullModel.trainSeconds;
                const double targets[6] = {0.60, 0.55, 0.50, 0.47, 0.45, 0.44};
                for (int t = 0; t < 6; ++t)
                    summaryRecord.targetEpochs[t] =
                        firstEpochAtValLoss(fullModel, targets[t]);
                if (op == Operator::Sobel) convSobel = summaryRecord;
                else convTropical = summaryRecord;
            }
        }

        if (fullTrainImages == 0) {
            std::cout << "Aucun modele entraine pour " << opName << "\n";
            continue;
        }

        // Evaluation finale sur tout le jeu de test.
        std::cout << "Evaluation finale sur le test complet...\n";
        const TestSummary test = evaluateBsr(
            testItems, extractor, fullModel, fullThreshold, effective, config.testFinalLimit);
        cost.testSeconds = test.seconds;
        cost.testOperatorSeconds = test.operatorSeconds;
        cost.testImages = test.nImages;
        finalCsv << opName << ',' << mainSeed << ',' << test.nImages << ','
                 << fmt(fullThreshold) << ',' << fmt(test.meanPrecision) << ','
                 << fmt(test.meanRecall) << ',' << fmt(test.meanF) << ','
                 << fmt(test.globalPrecision) << ',' << fmt(test.globalRecall) << ','
                 << fmt(test.globalF) << ',' << fmt(test.meanConsensusPrecision) << ','
                 << fmt(test.meanConsensusRecall) << ','
                 << fmt(test.meanConsensusF) << ','
                 << fmt(test.seconds) << ',' << fmt(test.operatorSeconds) << '\n';
        for (std::size_t i = 0; i < test.perImageF.size(); ++i)
            perImageCsv << opName << ',' << mainSeed << ',' << test.imageNames[i] << ','
                        << fmt(test.perImageF[i], 6) << ','
                        << fmt(test.perImageConsensusF[i], 6) << '\n';
        costCsv << opName << ",test," << test.nImages << ',' << fmt(test.seconds)
                << ',' << fmt(test.seconds / std::max(1, test.nImages), 4)
                << ',' << fmt(test.operatorSeconds)
                << ',' << fmt(test.operatorSeconds / std::max(1, test.nImages), 4) << '\n';
        std::cout << "  F=" << fmt(test.meanF) << " P=" << fmt(test.meanPrecision)
                  << " R=" << fmt(test.meanRecall) << " (BSDS, " << test.nImages
                  << " images)\n";
        std::cout << "  F_consensus=" << fmt(test.meanConsensusF) << " (metrique du pilote)\n";

        if (op == Operator::Sobel) {
            finalSobel = test;
            finalThresholdSobel = fullThreshold;
        } else {
            finalTropical = test;
            finalThresholdTropical = fullThreshold;
        }

        // Robustesse multi-graines sur le modele plein.
        seedPerImageSobel.clear();
        seedPerImageTropical.clear();
        for (std::size_t k = 0; k < config.seeds.size(); ++k) {
            const std::uint32_t seed = config.seeds[k];
            const SampleSet seedTrain = subsamplePerImage(
                pool, config.positivesPerImage, config.negativesPerImage, seed);
            const int nSamples = seedTrain.offsets[static_cast<std::size_t>(fullTrainImages)];

            TrainResult model;
            if (k == 0) {
                model = fullModel;
            } else {
                std::cout << "  graine " << seed << " : entrainement...\n";
                LogisticConfig logistic;
                logistic.maxEpochs = config.maxEpochs;
                logistic.evalEvery = config.evalEvery;
                logistic.learningRate = config.learningRate;
                logistic.l2 = config.l2;
                logistic.patience = 0;
                LogisticRegression regression;
                model = regression.fit(
                    seedTrain.X.data(), seedTrain.y.data(), nSamples, seedTrain.nFeatures,
                    val.X.data(), val.y.data(), val.size(), logistic);
            }
            const Convergence convergence = convergenceOf(model, {});

            double seedThreshold = fullThreshold;
            if (k != 0) {
                const std::vector<PreparedImage> prepared = prepareValidationImages(
                    valItems, extractor, model, config.thresholdImages,
                    config.convergenceImages, effective);
                seedThreshold = chooseThreshold(prepared, effective).threshold;
            }

            const TestSummary seedTest = evaluateBsr(
                testItems, extractor, model, seedThreshold, effective, config.seedTestLimit);
            seedCsv << opName << ',' << seed << ',' << fullTrainImages << ','
                    << convergence.e90 << ',' << convergence.e95 << ','
                    << convergence.e99 << ',' << convergence.eAuc95 << ','
                    << convergence.eAp95 << ',' << convergence.eLoss95 << ','
                    << fmt(model.trainSeconds) << ',' << fmt(seedThreshold) << ','
                    << seedTest.nImages << ',' << fmt(seedTest.meanPrecision) << ','
                    << fmt(seedTest.meanRecall) << ',' << fmt(seedTest.meanF) << '\n';
            std::cout << "    graine " << seed << " : F=" << fmt(seedTest.meanF)
                      << " seuil=" << fmt(seedThreshold)
                      << " eAUC95=" << convergence.eAuc95
                      << " eAP95=" << convergence.eAp95 << '\n';

            (op == Operator::Sobel ? seedF1Sobel : seedF1Tropical).push_back(seedTest.meanF);
            (op == Operator::Sobel ? seedPerImageSobel : seedPerImageTropical)
                .push_back(seedTest.perImageF);
        }

        if (op == Operator::Sobel) allSeedImages[0] = seedPerImageSobel;
        else allSeedImages[1] = seedPerImageTropical;

        // NYU : transfert hors distribution, deux verites terrain.
        if (config.useNyu) {
            if (!fs::exists(config.nyuPath)) {
                std::cout << "  NYU absent (" << config.nyuPath << "), evaluation ignoree\n";
            } else {
                std::cout << "Evaluation OOD sur NYU Depth V2 (" << config.nyuLimit
                          << " images, profondeur + labels)...\n";
                const NyuSummary nyu = evaluateNyu(
                    config.nyuPath, extractor, fullModel, fullThreshold, effective,
                    config.nyuLimit);
                nyuCsv << opName << ',' << mainSeed << ",depth," << nyu.depth.nImages << ','
                       << fmt(fullThreshold) << ',' << fmt(nyu.depth.meanPrecision) << ','
                       << fmt(nyu.depth.meanRecall) << ',' << fmt(nyu.depth.meanF) << ','
                       << fmt(nyu.depth.globalPrecision) << ','
                       << fmt(nyu.depth.globalRecall) << ','
                       << fmt(nyu.depth.globalF) << ','
                       << "0," << fmt(nyu.depth.seconds) << '\n';
                nyuCsv << opName << ',' << mainSeed << ",labels," << nyu.labels.nImages << ','
                       << fmt(fullThreshold) << ',' << fmt(nyu.labels.meanPrecision) << ','
                       << fmt(nyu.labels.meanRecall) << ',' << fmt(nyu.labels.meanF) << ','
                       << fmt(nyu.labels.globalPrecision) << ','
                       << fmt(nyu.labels.globalRecall) << ','
                       << fmt(nyu.labels.globalF) << ','
                       << "0," << fmt(nyu.labels.seconds) << '\n';
                std::cout << "  NYU profondeur F=" << fmt(nyu.depth.meanF)
                          << " P=" << fmt(nyu.depth.meanPrecision)
                          << " R=" << fmt(nyu.depth.meanRecall) << '\n';
                std::cout << "  NYU labels     F=" << fmt(nyu.labels.meanF)
                          << " P=" << fmt(nyu.labels.meanPrecision)
                          << " R=" << fmt(nyu.labels.meanRecall) << '\n';
            }
        }
    }

    // -----------------------------------------------------------------------
    // Resume
    // -----------------------------------------------------------------------

    // Configuration effective, pour que le rapport soit regenerable sans
    // recopier a la main des valeurs de protocole.
    {
        std::ofstream configOut(fs::path(config.outDir) / "run_config.csv");
        configOut << "key,value\n";
        auto put = [&](const std::string& key, const std::string& value) {
            configOut << key << ',' << value << '\n';
        };
        std::ostringstream sizes;
        for (std::size_t i = 0; i < config.trainSizes.size(); ++i) {
            if (i) sizes << ' ';
            sizes << config.trainSizes[i];
        }
        std::ostringstream seeds;
        for (std::size_t i = 0; i < config.seeds.size(); ++i) {
            if (i) seeds << ' ';
            seeds << config.seeds[i];
        }
        put("train_sizes", sizes.str());
        put("positives_per_image", std::to_string(config.positivesPerImage));
        put("negatives_per_image", std::to_string(config.negativesPerImage));
        put("min_votes", std::to_string(config.minVotes));
        put("negative_margin", std::to_string(config.negativeMargin));
        put("max_epochs", std::to_string(config.maxEpochs));
        put("eval_every", std::to_string(config.evalEvery));
        put("learning_rate", fmt(config.learningRate, 4));
        put("l2", fmt(config.l2, 6));
        put("threshold_images", std::to_string(config.thresholdImages));
        put("convergence_images", std::to_string(config.convergenceImages));
        put("test_curve_limit", std::to_string(config.testCurveLimit));
        put("test_final_limit", std::to_string(config.testFinalLimit));
        put("seed_test_limit", std::to_string(config.seedTestLimit));
        put("nyu_limit", std::to_string(config.nyuLimit));
        put("seeds", seeds.str());
        put("tau_scale", fmt(config.tauScale, 6));
        put("tau_fixed", fmt(config.tau, 6));
        put("margin", std::to_string(effectiveMargin > 0 ? effectiveMargin : config.margin));
        put("sobel_support", std::to_string(config.sobelSupport));
        put("tropical_variant", config.tropicalVariant);
        put("tropical_weights_u", tropicalWeightsLabel(config));
        put("operator_source",
            "include/method/sobel.h;include/method/tropical.h");
        put("operator_adapter", "h3::CoreOperators;float-to-double-to-float");
        put("input_intensity", "grayscale-0-255;no-rescaling");
        put("response_scaling", "Sobel-core-/8;tropical-raw-dilation-minus-erosion");
        put("preprocessing", "same-gaussian-blur-sigma-1-2-4-for-both");
        put("metric_implementation", "H3::bsdsFmeasure;Hopcroft-Karp-max-cardinality-per-annotation;pooled-counts");
        put("official_evaluator", "not-run;local-H3-metric");
        put("sobel_implementation", sobelImplementationLabel(config));
        put("tropical_implementation", tropicalImplementationLabel(config));
        put("tropical_reference",
            isTinyimgTropicalReference(config) ? "tinyimg-main" : "h3-experimental-config");
        put("sobel_border_px", config.sobelSupport == 3 ? "1" : "3");
        put("tropical_border_px", "3");
        put("nms_radius", std::to_string(config.nmsRadius));
        put("nms_direction_implementation", nmsDirectionImplementationLabel(config));
        put("nyu_depth_threshold", fmt(config.nyuDepthThreshold, 4));
        put("bsr_root", config.bsrRoot);
        put("nyu_path", config.nyuPath);
    }

    const std::size_t commonSeedSets = std::min(allSeedImages[0].size(), allSeedImages[1].size());
    for (std::size_t k = 0; k < commonSeedSets; ++k) {
        double delta = 0.0, lo = 0.0, hi = 0.0, effect = 0.0;
        int wins = 0, ties = 0;
        bootstrapDelta(allSeedImages[1][k], allSeedImages[0][k],
                       delta, lo, hi, effect, wins, ties);
        seedDeltaF.push_back(delta);
    }

    double meanDelta = 0.0, lo = 0.0, hi = 0.0, effectSize = 0.0;
    int wins = 0, ties = 0;
    bootstrapDelta(finalTropical.perImageF, finalSobel.perImageF,
                   meanDelta, lo, hi, effectSize, wins, ties);

    std::ofstream summary(fs::path(config.outDir) / "summary.txt");
    summary << "H3 : impact de l'operateur de contours sur l'apprentissage\n";
    summary << "===========================================================\n\n";
    summary << "Protocole : regression logistique L2 (Adam), memes splits, memes pixels\n";
    summary << "d'entrainement a graine egale, memes hyperparametres. Seul l'operateur de\n";
    summary << "gradient change : Sobel " << config.sobelSupport << "x" << config.sobelSupport
            << " [" << sobelImplementationLabel(config) << "] vs tropical "
            << tropicalVariantLabel(config) << " [" << tropicalImplementationLabel(config);
    if (isTinyimgTropicalReference(config)) summary << ", reference TinyIMG";
    else summary << ", variante experimentale H3";
    summary << "].\n";
    summary << "Metrique locale H3::bsdsFmeasure : appariement un-a-un de cardinalite\n";
    summary << "maximale, annotation par annotation, compteurs cumules (pas l'evaluateur\n";
    summary << "officiel Berkeley), ";
    if (config.tau > 0.0)
        summary << "tau fixe = " << fmt(config.tau, 2) << " px";
    else
        summary << "tau = " << fmt(config.tauScale, 4) << " x diagonale de l'image";
    summary << ", marge = " << effectiveMargin << " px.\n";
    summary << "Entrainement : positifs = au moins " << config.minVotes
            << " annotations (le nombre total d'annotations varie selon l'image).\n";
    summary << "Test : " << finalSobel.nImages << " images BSDS500.\n\n";

    summary << "Resultat final (modele entraine sur " << config.trainSizes.back()
            << " images, graine " << config.seeds.front() << ")\n";
    summary << "--------------------------------------------------------------------\n";
    summary << std::left << std::setw(12) << "Operateur"
            << std::right << std::setw(10) << "Seuil"
            << std::setw(10) << "P_glob" << std::setw(10) << "R_glob"
            << std::setw(10) << "F_glob" << std::setw(10) << "F_img"
            << std::setw(12) << "F_cons" << "\n";
    summary << std::left << std::setw(12) << "Sobel"
            << std::right << std::setw(10) << fmt(finalThresholdSobel)
            << std::setw(10) << fmt(finalSobel.globalPrecision)
            << std::setw(10) << fmt(finalSobel.globalRecall)
            << std::setw(10) << fmt(finalSobel.globalF)
            << std::setw(10) << fmt(finalSobel.meanF)
            << std::setw(12) << fmt(finalSobel.meanConsensusF) << "\n";
    summary << std::left << std::setw(12) << "Tropical"
            << std::right << std::setw(10) << fmt(finalThresholdTropical)
            << std::setw(10) << fmt(finalTropical.globalPrecision)
            << std::setw(10) << fmt(finalTropical.globalRecall)
            << std::setw(10) << fmt(finalTropical.globalF)
            << std::setw(10) << fmt(finalTropical.meanF)
            << std::setw(12) << fmt(finalTropical.meanConsensusF) << "\n\n";

    summary << "Delta F_BSDS apparie par image (tropical - Sobel) = " << fmt(meanDelta)
            << " [IC 95% bootstrap : " << fmt(lo) << " ; " << fmt(hi) << "]\n";
    summary << "Taille d'effet d_z = " << fmt(effectSize)
            << " ; images ou tropical > Sobel : " << wins << " / "
            << finalSobel.perImageF.size() << " (egalites : " << ties << ")\n\n";

    summary << "Convergence (modele plein, graine " << config.seeds.front() << ")\n";
    summary << "Metriques de tache : e95 = premiere epoque a 95 % du meilleur score.\n";
    summary << "---------------------------------------------------------------------\n";
    summary << std::left << std::setw(12) << "Operateur"
            << std::right << std::setw(10) << "F1-95"
            << std::setw(10) << "AUC-95" << std::setw(10) << "AP-95"
            << std::setw(10) << "Ftau-95" << std::setw(12) << "loss-95"
            << std::setw(12) << "min loss" << "\n";
    summary << std::left << std::setw(12) << "Sobel"
            << std::right << std::setw(10) << convSobel.e95
            << std::setw(10) << convSobel.eAuc95
            << std::setw(10) << convSobel.eAp95
            << std::setw(10) << convSobel.eFtau95
            << std::setw(12) << convSobel.eLoss95
            << std::setw(12) << fmt(convSobel.minValLoss, 5) << "\n";
    summary << std::left << std::setw(12) << "Tropical"
            << std::right << std::setw(10) << convTropical.e95
            << std::setw(10) << convTropical.eAuc95
            << std::setw(10) << convTropical.eAp95
            << std::setw(10) << convTropical.eFtau95
            << std::setw(12) << convTropical.eLoss95
            << std::setw(12) << fmt(convTropical.minValLoss, 5) << "\n";
    summary << "\n(0 = cible non atteinte ; la perte de validation n'est pas\n";
    summary << "commensurable entre operateurs et reste secondaire.)\n\n";

    summary << "Courbe d'apprentissage (F_BSDS sur " << config.testCurveLimit
            << " images de test)\n";
    summary << "-------------------------------------------------------------\n";
    summary << std::left << std::setw(10) << "Images"
            << std::right << std::setw(12) << "Sobel" << std::setw(12) << "Tropical" << "\n";
    for (const CurvePoint& p : curveSobel) {
        double tropical = 0.0;
        for (const CurvePoint& q : curveTropical)
            if (q.images == p.images) tropical = q.f;
        summary << std::left << std::setw(10) << p.images
                << std::right << std::setw(12) << fmt(p.f)
                << std::setw(12) << fmt(tropical) << "\n";
    }
    summary << "\n";

    summary << "Robustesse multi-graines (modele plein, " << config.seedTestLimit
            << " images de test)\n";
    summary << "-------------------------------------------------------------\n";
    summary << "Sobel    : F = " << fmt(meanOf(seedF1Sobel)) << " +/- "
            << fmt(stddevOf(seedF1Sobel)) << " sur " << seedF1Sobel.size() << " graines\n";
    summary << "Tropical : F = " << fmt(meanOf(seedF1Tropical)) << " +/- "
            << fmt(stddevOf(seedF1Tropical)) << " sur " << seedF1Tropical.size() << " graines\n";
    summary << "Delta F (tropical - Sobel) par graine : ";
    for (std::size_t k = 0; k < seedDeltaF.size(); ++k) {
        if (k) summary << ", ";
        summary << fmt(seedDeltaF[k]);
    }
    summary << "\n\n";

    summary << "Cout (extraction)\n";
    summary << "-------------------------------------------------------------\n";
    summary << "Le cout 'operateur' isole le gradient ; le cout total inclut lecture\n";
    summary << "JPEG/MAT, echantillonnage, flou et statistiques.\n\n";
    summary << std::left << std::setw(12) << "Operateur"
            << std::right << std::setw(12) << "Pool (s)"
            << std::setw(14) << "Operateur (s)"
            << std::setw(16) << "Test total/img"
            << std::setw(18) << "Test operateur/img" << "\n";
    auto writeCostRow = [&](const char* name, const CostSummary& cost) {
        const double perImage = cost.testImages > 0
            ? cost.testSeconds / cost.testImages : 0.0;
        const double operatorPerImage = cost.testImages > 0
            ? cost.testOperatorSeconds / cost.testImages : 0.0;
        summary << std::left << std::setw(12) << name
                << std::right << std::setw(12) << fmt(cost.poolSeconds, 1)
                << std::setw(14) << fmt(cost.poolOperatorSeconds, 2)
                << std::setw(16) << fmt(perImage, 4)
                << std::setw(18) << fmt(operatorPerImage, 4) << "\n";
    };
    writeCostRow("Sobel", costSobel);
    writeCostRow("Tropical", costTropical);
    summary << "\n";

    summary << "Fichiers detailles :\n";
    summary << "  learning_curve_val.csv   : metriques pixel et F_tau de validation\n";
    summary << "  learning_curve_test.csv  : F_tau de test vs nombre d'images\n";
    summary << "  convergence.csv          : perte, F1, AUC, AP, F_tau par epoque\n";
    summary << "  final_test.csv           : resultat final par operateur\n";
    summary << "  per_image_test.csv       : F_BSDS et F_consensus par image\n";
    summary << "  seed_robustness.csv      : trois graines d'entrainement\n";
    summary << "  nyu_ood.csv              : transfert NYU (profondeur + labels)\n";
    summary << "  cost.csv                 : cout total et cout de l'operateur\n";
    summary << "  threshold_curve.csv      : balayage du seuil de validation\n";
    summary << "  convergence_targets.csv  : epoques pour atteindre des pertes cibles\n";

    std::cout << "\n=== RESUME ===\n";
    std::cout << "Sobel    : F_BSDS(global)=" << fmt(finalSobel.globalF)
              << " F_img=" << fmt(finalSobel.meanF)
              << " P=" << fmt(finalSobel.globalPrecision)
              << " R=" << fmt(finalSobel.globalRecall) << "\n";
    std::cout << "Tropical : F_BSDS(global)=" << fmt(finalTropical.globalF)
              << " F_img=" << fmt(finalTropical.meanF)
              << " P=" << fmt(finalTropical.globalPrecision)
              << " R=" << fmt(finalTropical.globalRecall) << "\n";
    std::cout << "Delta F = " << fmt(meanDelta)
              << " [" << fmt(lo) << " ; " << fmt(hi) << "]"
              << " d_z=" << fmt(effectSize) << "\n";
    std::cout << "Convergence e95 : F1=" << convSobel.e95 << "/" << convTropical.e95
              << " AUC=" << convSobel.eAuc95 << "/" << convTropical.eAuc95
              << " AP=" << convSobel.eAp95 << "/" << convTropical.eAp95
              << " Ftau=" << convSobel.eFtau95 << "/" << convTropical.eFtau95 << "\n";
    std::cout << "Resultats ecrits dans " << config.outDir << "\n";
}

}  // namespace h3
