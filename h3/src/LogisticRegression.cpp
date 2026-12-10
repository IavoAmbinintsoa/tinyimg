#include "h3/LogisticRegression.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>

#include "h3/Metrics.hpp"

namespace h3 {
namespace {

double binaryLoss(double score, int label) {
    // log(1 + exp(-score)) pour y=1, log(1 + exp(score)) pour y=0
    const double z = label ? -score : score;
    if (z > 0.0) return z + std::log1p(std::exp(-z));
    return std::log1p(std::exp(z));
}

void computeRawWeights(const std::vector<double>& weights, double bias,
                       const std::vector<double>& mean,
                       const std::vector<double>& stddev,
                       std::vector<double>& weightsRaw, double& biasRaw) {
    const std::size_t d = weights.size();
    weightsRaw.assign(d, 0.0);
    biasRaw = bias;
    for (std::size_t j = 0; j < d; ++j) {
        weightsRaw[j] = weights[j] / stddev[j];
        biasRaw -= weights[j] * mean[j] / stddev[j];
    }
}

}  // namespace

double LogisticRegression::sigmoid(double z) {
    if (z >= 0.0) {
        const double e = std::exp(-z);
        return 1.0 / (1.0 + e);
    }
    const double e = std::exp(z);
    return e / (1.0 + e);
}

double LogisticRegression::probabilityFromScore(double score) {
    return sigmoid(score);
}

double LogisticRegression::predict(const TrainResult& model, const float* x) {
    double score = model.biasRaw;
    for (int j = 0; j < model.nFeatures; ++j)
        score += model.weightsRaw[static_cast<std::size_t>(j)] * x[j];
    return sigmoid(score);
}

TrainResult LogisticRegression::fit(const float* X, const std::uint8_t* y, int n, int d,
                                    const float* valX, const std::uint8_t* valY, int nVal,
                                    const LogisticConfig& config) const {
    if (n <= 0 || d <= 0)
        throw std::invalid_argument("LogisticRegression: empty training set");

    const auto start = std::chrono::steady_clock::now();
    TrainResult result;
    result.nFeatures = d;
    result.mean.assign(static_cast<std::size_t>(d), 0.0);
    result.stddev.assign(static_cast<std::size_t>(d), 1.0);

    for (int i = 0; i < n; ++i) {
        const float* row = X + static_cast<std::size_t>(i) * d;
        for (int j = 0; j < d; ++j) result.mean[static_cast<std::size_t>(j)] += row[j];
    }
    for (double& v : result.mean) v /= n;

    for (int i = 0; i < n; ++i) {
        const float* row = X + static_cast<std::size_t>(i) * d;
        for (int j = 0; j < d; ++j) {
            const double delta = row[j] - result.mean[static_cast<std::size_t>(j)];
            result.stddev[static_cast<std::size_t>(j)] += delta * delta;
        }
    }
    for (double& v : result.stddev) {
        v = std::sqrt(v / n);
        if (!std::isfinite(v) || v < 1e-8) v = 1.0;
    }

    std::vector<float> Z(static_cast<std::size_t>(n) * d);
    for (int i = 0; i < n; ++i) {
        const float* row = X + static_cast<std::size_t>(i) * d;
        float* out = Z.data() + static_cast<std::size_t>(i) * d;
        for (int j = 0; j < d; ++j)
            out[j] = static_cast<float>((row[j] - result.mean[static_cast<std::size_t>(j)])
                                        / result.stddev[static_cast<std::size_t>(j)]);
    }

    std::vector<double> w(static_cast<std::size_t>(d), 0.0);
    double b = 0.0;
    std::vector<double> mW(static_cast<std::size_t>(d), 0.0);
    std::vector<double> vW(static_cast<std::size_t>(d), 0.0);
    double mB = 0.0, vB = 0.0;

    const double beta1 = 0.9;
    const double beta2 = 0.999;
    const double eps = 1e-8;
    double bestValLoss = std::numeric_limits<double>::infinity();
    double bestValLossForF1 = std::numeric_limits<double>::infinity();
    int badEvaluations = 0;
    std::vector<double> valProb(static_cast<std::size_t>(nVal), 0.0);

    for (int epoch = 1; epoch <= config.maxEpochs; ++epoch) {
        std::vector<double> gradW(static_cast<std::size_t>(d), 0.0);
        double gradB = 0.0;
        double loss = 0.0;

        for (int i = 0; i < n; ++i) {
            const float* row = Z.data() + static_cast<std::size_t>(i) * d;
            double score = b;
            for (int j = 0; j < d; ++j) score += w[static_cast<std::size_t>(j)] * row[j];
            const double p = sigmoid(score);
            const double g = p - y[i];
            loss += binaryLoss(score, y[i]);
            for (int j = 0; j < d; ++j)
                gradW[static_cast<std::size_t>(j)] += g * row[j];
            gradB += g;
        }
        loss /= n;
        for (int j = 0; j < d; ++j) {
            gradW[static_cast<std::size_t>(j)] /= n;
            gradW[static_cast<std::size_t>(j)] += config.l2 * w[static_cast<std::size_t>(j)];
            loss += 0.5 * config.l2 * w[static_cast<std::size_t>(j)] * w[static_cast<std::size_t>(j)];
        }
        gradB /= n;

        const double bc1 = 1.0 - std::pow(beta1, epoch);
        const double bc2 = 1.0 - std::pow(beta2, epoch);
        for (int j = 0; j < d; ++j) {
            mW[static_cast<std::size_t>(j)] = beta1 * mW[static_cast<std::size_t>(j)]
                                             + (1.0 - beta1) * gradW[static_cast<std::size_t>(j)];
            vW[static_cast<std::size_t>(j)] = beta2 * vW[static_cast<std::size_t>(j)]
                                             + (1.0 - beta2) * gradW[static_cast<std::size_t>(j)]
                                               * gradW[static_cast<std::size_t>(j)];
            const double mHat = mW[static_cast<std::size_t>(j)] / bc1;
            const double vHat = vW[static_cast<std::size_t>(j)] / bc2;
            w[static_cast<std::size_t>(j)] -= config.learningRate * mHat / (std::sqrt(vHat) + eps);
        }
        mB = beta1 * mB + (1.0 - beta1) * gradB;
        vB = beta2 * vB + (1.0 - beta2) * gradB * gradB;
        b -= config.learningRate * (mB / bc1) / (std::sqrt(vB / bc2) + eps);

        if (epoch % config.evalEvery == 0 || epoch == 1 || epoch == config.maxEpochs) {
            EpochRecord record;
            record.epoch = epoch;
            record.trainLoss = loss;

            if (nVal > 0 && valX && valY) {
                double valLoss = 0.0;
                for (int i = 0; i < nVal; ++i) {
                    const float* row = valX + static_cast<std::size_t>(i) * d;
                    double score = b;
                    for (int j = 0; j < d; ++j) {
                        const double z = (row[j] - result.mean[static_cast<std::size_t>(j)])
                                       / result.stddev[static_cast<std::size_t>(j)];
                        score += w[static_cast<std::size_t>(j)] * z;
                    }
                    valProb[static_cast<std::size_t>(i)] = sigmoid(score);
                    valLoss += binaryLoss(score, valY[i]);
                }
                valLoss /= nVal;
                record.valLoss = valLoss;
                const std::vector<std::uint8_t> labels(valY, valY + nVal);
                record.valF1 = sampleF1(valProb, labels, 0.5,
                                        &record.valPrecision, &record.valRecall);
                record.valAuc = sampleAuc(valProb, labels);
                record.valAp = sampleAveragePrecision(valProb, labels);

                // Selection : meilleur F1 pixel au seuil 0,5 ; a egalite, la
                // perte de validation la plus basse departage (le F1 sature
                // souvent des les premieres epoques).
                const bool betterF1 = record.valF1 > result.bestValF1 + 1e-12;
                const bool tieWithLowerLoss =
                    std::fabs(record.valF1 - result.bestValF1) <= 1e-12
                    && valLoss < bestValLossForF1 - 1e-12;
                if (betterF1 || tieWithLowerLoss) {
                    result.bestValF1 = record.valF1;
                    result.bestEpoch = epoch;
                    result.weights = w;
                    result.bias = b;
                    bestValLossForF1 = valLoss;
                }
                if (valLoss < bestValLoss - 1e-6) {
                    bestValLoss = valLoss;
                    badEvaluations = 0;
                } else {
                    ++badEvaluations;
                }
            } else {
                result.bestEpoch = epoch;
                result.weights = w;
                result.bias = b;
            }

            if (config.recordSnapshots) {
                EpochSnapshot snapshot;
                snapshot.epoch = epoch;
                computeRawWeights(w, b, result.mean, result.stddev,
                                  snapshot.weightsRaw, snapshot.biasRaw);
                result.snapshots.push_back(std::move(snapshot));
            }

            result.history.push_back(record);
            if (config.verbose)
                std::cout << "    epoch " << epoch << " loss=" << loss
                          << " valLoss=" << record.valLoss << " valF1=" << record.valF1 << "\n";

            if (config.patience > 0 && badEvaluations >= config.patience)
                break;
        }
    }

    if (result.weights.empty()) {
        result.weights = w;
        result.bias = b;
        result.bestEpoch = config.maxEpochs;
    }
    result.finalTrainLoss = result.history.empty() ? 0.0 : result.history.back().trainLoss;
    computeRawWeights(result.weights, result.bias, result.mean, result.stddev,
                      result.weightsRaw, result.biasRaw);

    const auto end = std::chrono::steady_clock::now();
    result.trainSeconds = std::chrono::duration<double>(end - start).count();
    return result;
}

}  // namespace h3
