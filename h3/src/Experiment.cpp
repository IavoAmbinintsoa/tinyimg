#include "h3/Experiment.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>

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

// ---------------------------------------------------------------------------
// Convergence
// ---------------------------------------------------------------------------

struct Convergence {
    int epochsTo90 = 0;
    int epochsTo95 = 0;
    int epochsTo99 = 0;
    int epochsToMinLoss = 0;
    int epochsToLoss95 = 0;
    double minLoss = 0.0;
    double initialLoss = 0.0;
};

Convergence convergenceOf(const TrainResult& model) {
    Convergence c;
    if (model.history.empty()) return c;

    // Vitesse d'optimisation : 95 % de la baisse de perte de validation.
    c.initialLoss = model.history.front().valLoss;
    c.minLoss = model.history.front().valLoss;
    for (const EpochRecord& r : model.history) c.minLoss = std::min(c.minLoss, r.valLoss);
    const double lossTarget = c.minLoss + 0.05 * std::max(1e-12, c.initialLoss - c.minLoss);

    for (const EpochRecord& r : model.history) {
        if (c.epochsTo90 == 0 && model.bestValF1 > 0.0 && r.valF1 >= 0.90 * model.bestValF1)
            c.epochsTo90 = r.epoch;
        if (c.epochsTo95 == 0 && model.bestValF1 > 0.0 && r.valF1 >= 0.95 * model.bestValF1)
            c.epochsTo95 = r.epoch;
        if (c.epochsTo99 == 0 && model.bestValF1 > 0.0 && r.valF1 >= 0.99 * model.bestValF1)
            c.epochsTo99 = r.epoch;
        if (c.epochsToMinLoss == 0 && r.trainLoss <= 1.005 * c.minLoss)
            c.epochsToMinLoss = r.epoch;
        if (c.epochsToLoss95 == 0 && r.valLoss <= lossTarget)
            c.epochsToLoss95 = r.epoch;
    }
    return c;
}

int firstEpochAtValLoss(const TrainResult& model, double target) {
    for (const EpochRecord& record : model.history)
        if (record.valLoss <= target) return record.epoch;
    return 0;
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
    return score;
}

// ---------------------------------------------------------------------------
// Inference
// ---------------------------------------------------------------------------

GrayImage predictProbability(const GrayImage& gray, const FeatureMaps& maps,
                             const TrainResult& model) {
    GrayImage probability(gray.width, gray.height, 0.0f);
    const std::size_t plane = static_cast<std::size_t>(gray.width) * gray.height;
    for (int y = 0; y < gray.height; ++y) {
        for (int x = 0; x < gray.width; ++x) {
            const std::size_t offset = static_cast<std::size_t>(y) * gray.width + x;
            double score = model.biasRaw;
            for (int f = 0; f < model.nFeatures; ++f)
                score += model.weightsRaw[static_cast<std::size_t>(f)]
                       * maps.data[static_cast<std::size_t>(f) * plane + offset];
            probability.data[offset] = static_cast<float>(LogisticRegression::sigmoid(score));
        }
    }
    return probability;
}

// ---------------------------------------------------------------------------
// Threshold calibration on validation images (metric F_tau)
// ---------------------------------------------------------------------------

struct PreparedImage {
    GrayImage thin;   // probabilite apres NMS
    TruthContext truth;
    std::string name;
};

std::vector<PreparedImage> prepareValidationImages(const std::vector<BsrItem>& items,
                                                   const FeatureExtractor& extractor,
                                                   const TrainResult& model,
                                                   int limit,
                                                   const ExperimentConfig& config) {
    std::vector<PreparedImage> prepared;
    const int count = (limit > 0) ? std::min(limit, static_cast<int>(items.size()))
                                  : static_cast<int>(items.size());
    for (int i = 0; i < count; ++i) {
        const BsrItem& item = items[static_cast<std::size_t>(i)];
        const RGBImage rgb = readJpeg(item.imagePath);
        const GrayImage gray = toGrayscale(rgb);
        const GroundTruth votes = readBsdsGroundTruth(item.groundTruthPath);
        if (gray.width != votes.width || gray.height != votes.height)
            continue;

        const FeatureMaps maps = extractor.compute(gray);
        const GrayImage probability = predictProbability(gray, maps, model);
        PreparedImage entry;
        entry.thin = nonMaximumSuppression(probability, gray, 1.0);
        entry.truth = prepareTruth(unionOfVotes(votes), config.tau, config.margin);
        entry.name = fs::path(item.imagePath).filename().string();
        prepared.push_back(std::move(entry));
    }
    return prepared;
}

ThresholdChoice chooseThreshold(const std::vector<PreparedImage>& prepared,
                                const ExperimentConfig& config,
                                std::vector<std::pair<double, double>>* curve = nullptr) {
    ThresholdChoice best;
    best.f1 = -1.0;
    if (prepared.empty()) return best;

    for (int step = 1; step <= 99; ++step) {
        const double threshold = 0.01 * step;
        double sumP = 0.0, sumR = 0.0, sumF = 0.0;
        for (const PreparedImage& image : prepared) {
            const BoundaryMap detected = thresholdProbability(image.thin, threshold);
            const Score score = fmeasurePrepared(detected, image.truth, config.tau, config.margin);
            sumP += score.precision;
            sumR += score.recall;
            sumF += score.f;
        }
        const double n = static_cast<double>(prepared.size());
        const double meanF = sumF / n;
        if (curve) curve->emplace_back(threshold, meanF);
        if (meanF > best.f1) {
            best.f1 = meanF;
            best.precision = sumP / n;
            best.recall = sumR / n;
            best.threshold = threshold;
        }
    }
    return best;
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
    for (int i = 0; i < count; ++i) {
        const BsrItem& item = items[static_cast<std::size_t>(i)];
        const RGBImage rgb = readJpeg(item.imagePath);
        const GrayImage gray = toGrayscale(rgb);
        const GroundTruth votes = readBsdsGroundTruth(item.groundTruthPath);
        if (gray.width != votes.width || gray.height != votes.height)
            continue;

        const FeatureMaps maps = extractor.compute(gray);
        const GrayImage probability = predictProbability(gray, maps, model);
        const GrayImage thinned = nonMaximumSuppression(probability, gray, 1.0);
        const BoundaryMap detected = thresholdProbability(thinned, threshold);
        const Score score = fmeasure(detected, unionOfVotes(votes), config.tau, config.margin);

        summary.meanPrecision += score.precision;
        summary.meanRecall += score.recall;
        summary.meanF += score.f;
        summary.perImageF.push_back(score.f);
        summary.imageNames.push_back(fs::path(item.imagePath).filename().string());
        ++summary.nImages;
    }
    if (summary.nImages > 0) {
        summary.meanPrecision /= summary.nImages;
        summary.meanRecall /= summary.nImages;
        summary.meanF /= summary.nImages;
    }
    summary.seconds = secondsSince(start);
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
    return dilateDisk(map, 1.0);
}

TestSummary evaluateNyu(const std::string& nyuPath,
                        const FeatureExtractor& extractor,
                        const TrainResult& model,
                        double threshold,
                        const ExperimentConfig& config,
                        int limit) {
    const auto start = Clock::now();
    TestSummary summary;
    NyuReader reader(nyuPath);
    const int count = (limit > 0) ? std::min(limit, reader.count()) : reader.count();
    for (int i = 0; i < count; ++i) {
        // Echantillonnage regulier sur tout le fichier pour eviter un biais
        // lie a l'ordre des scenes.
        const int index = (count == reader.count())
            ? i
            : static_cast<int>((static_cast<long long>(i) * reader.count()) / count);
        const RGBImage rgb = reader.readImage(index);
        const GrayImage gray = toGrayscale(rgb);
        const std::vector<std::uint16_t> labels = reader.readLabels(index);
        const BoundaryMap truth = nyuLabelBoundaries(labels, gray.width, gray.height);
        const FeatureMaps maps = extractor.compute(gray);
        const GrayImage probability = predictProbability(gray, maps, model);
        const GrayImage thinned = nonMaximumSuppression(probability, gray, 1.0);
        const BoundaryMap detected = thresholdProbability(thinned, threshold);
        const Score score = fmeasure(detected, truth, config.tau, config.margin);

        summary.meanPrecision += score.precision;
        summary.meanRecall += score.recall;
        summary.meanF += score.f;
        summary.perImageF.push_back(score.f);
        summary.imageNames.push_back("nyu_" + std::to_string(index));
        ++summary.nImages;
    }
    if (summary.nImages > 0) {
        summary.meanPrecision /= summary.nImages;
        summary.meanRecall /= summary.nImages;
        summary.meanF /= summary.nImages;
    }
    summary.seconds = secondsSince(start);
    return summary;
}

// ---------------------------------------------------------------------------
// Statistics
// ---------------------------------------------------------------------------

void bootstrapDelta(const std::vector<double>& tropical,
                    const std::vector<double>& sobel,
                    double& meanDelta, double& lo, double& hi, int& wins, int& ties) {
    const std::size_t n = std::min(tropical.size(), sobel.size());
    meanDelta = 0.0;
    lo = hi = 0.0;
    wins = ties = 0;
    if (n == 0) return;

    std::vector<double> differences(n);
    for (std::size_t i = 0; i < n; ++i) {
        differences[i] = tropical[i] - sobel[i];
        meanDelta += differences[i];
        if (differences[i] > 1e-12) ++wins;
        else if (std::fabs(differences[i]) <= 1e-12) ++ties;
    }
    meanDelta /= n;

    std::mt19937 rng(7);
    std::uniform_int_distribution<std::size_t> pick(0, n - 1);
    std::vector<double> means;
    means.reserve(2000);
    for (int b = 0; b < 2000; ++b) {
        double sum = 0.0;
        for (std::size_t i = 0; i < n; ++i) sum += differences[pick(rng)];
        means.push_back(sum / n);
    }
    std::sort(means.begin(), means.end());
    lo = means[50];
    hi = means[1949];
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
              "epochs_to_99,epochs_to_min_loss,epochs_to_loss_95,train_seconds,threshold,"
              "val_pixel_precision,val_pixel_recall,val_pixel_f1,val_auc,val_f1_tau,"
              "val_precision_tau,val_recall_tau,train_loss\n";

    std::ofstream testCsv(fs::path(config.outDir) / "learning_curve_test.csv");
    testCsv << "operator,seed,train_images,test_images,mean_precision,mean_recall,mean_f,seconds\n";

    std::ofstream convergenceCsv(fs::path(config.outDir) / "convergence.csv");
    convergenceCsv << "operator,seed,train_images,epoch,train_loss,val_loss,val_f1\n";

    std::ofstream targetCsv(fs::path(config.outDir) / "convergence_targets.csv");
    targetCsv << "operator,seed,train_images,target_val_loss,epoch\n";

    std::ofstream finalCsv(fs::path(config.outDir) / "final_test.csv");
    finalCsv << "operator,seed,images,threshold,mean_precision,mean_recall,mean_f,seconds\n";

    std::ofstream perImageCsv(fs::path(config.outDir) / "per_image_test.csv");
    perImageCsv << "operator,seed,image,f1\n";

    std::ofstream nyuCsv(fs::path(config.outDir) / "nyu_ood.csv");
    nyuCsv << "operator,seed,images,threshold,mean_precision,mean_recall,mean_f,seconds\n";

    std::ofstream seedCsv(fs::path(config.outDir) / "seed_robustness.csv");
    seedCsv << "operator,seed,train_images,epochs_to_90,epochs_to_95,epochs_to_99,"
               "epochs_to_loss_95,train_seconds,threshold,test_images,mean_precision,"
               "mean_recall,mean_f\n";

    std::ofstream costCsv(fs::path(config.outDir) / "cost.csv");
    costCsv << "operator,stage,images,seconds,seconds_per_image\n";

    std::ofstream thresholdCsv(fs::path(config.outDir) / "threshold_curve.csv");
    thresholdCsv << "operator,seed,train_images,threshold,mean_f\n";

    // Resultats conserves pour le resume final.
    TestSummary finalSobel, finalTropical;
    double finalThresholdSobel = 0.5, finalThresholdTropical = 0.5;
    std::vector<double> seedDeltaF;
    std::vector<double> seedF1Sobel, seedF1Tropical;
    std::vector<std::vector<double>> seedPerImageSobel, seedPerImageTropical;
    std::vector<std::vector<std::vector<double>>> allSeedImages(2);  // 0=Sobel, 1=Tropical
    struct CurvePoint { int images; double f; };
    std::vector<CurvePoint> curveSobel, curveTropical;
    struct ConvergenceSummary {
        int e90 = 0, e95 = 0, e99 = 0, eLoss95 = 0;
        int targetEpochs[6] = {0, 0, 0, 0, 0, 0};
        double minValLoss = 0.0;
        double trainLoss = 0.0, seconds = 0.0;
    };
    ConvergenceSummary convSobel, convTropical;

    for (Operator op : {Operator::Sobel, Operator::Tropical}) {
        const std::string opName = operatorName(op);
        std::cout << "\n=== Operateur " << opName << " ===\n";

        FeatureConfig featureConfig;
        featureConfig.op = op;
        featureConfig.sigmas = {1.0, 2.0, 4.0};
        featureConfig.tropicalWeights = weighted7x7Weights();
        const FeatureExtractor extractor(featureConfig);
        std::cout << "Caracteristiques : " << extractor.nFeatures()
                  << " (marge " << extractor.margin() << " px)\n";

        std::cout << "Extraction des caracteristiques d'entrainement (pool)...\n";
        auto start = Clock::now();
        const SampleSet pool = buildSampleSet(
            trainItems, extractor, config.poolPositivesPerImage, config.poolNegativesPerImage,
            config.minVotes, config.negativeMargin, poolSeed, config.verbose);
        const double poolSeconds = secondsSince(start);
        std::cout << "  " << pool.size() << " pixels sur " << pool.nImages()
                  << " images en " << fmt(poolSeconds, 1) << " s\n";
        costCsv << opName << ",train_pool," << pool.nImages() << ',' << fmt(poolSeconds)
                << ',' << fmt(poolSeconds / std::max(1, pool.nImages()), 4) << '\n';

        std::cout << "Extraction des caracteristiques de validation...\n";
        start = Clock::now();
        const SampleSet val = buildSampleSet(
            valItems, extractor, config.positivesPerImage, config.negativesPerImage,
            config.minVotes, config.negativeMargin, poolSeed + 1u, config.verbose);
        const double valSeconds = secondsSince(start);
        std::cout << "  " << val.size() << " pixels sur " << val.nImages()
                  << " images en " << fmt(valSeconds, 1) << " s\n";
        costCsv << opName << ",val_pool," << val.nImages() << ',' << fmt(valSeconds)
                << ',' << fmt(valSeconds / std::max(1, val.nImages()), 4) << '\n';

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

            std::cout << "  entrainement " << nImages << " images ("
                      << nSamples << " pixels)...\n";
            LogisticConfig logistic;
            logistic.maxEpochs = config.maxEpochs;
            logistic.evalEvery = config.evalEvery;
            logistic.learningRate = config.learningRate;
            logistic.l2 = config.l2;
            logistic.patience = 0;
            logistic.verbose = config.verbose;

            LogisticRegression regression;
            TrainResult model = regression.fit(
                trainPool.X.data(), trainPool.y.data(), nSamples, trainPool.nFeatures,
                val.X.data(), val.y.data(), val.size(), logistic);

            const Convergence convergence = convergenceOf(model);
            const SampleScore sampleScore = scoreSample(model, val);

            start = Clock::now();
            const std::vector<PreparedImage> prepared = prepareValidationImages(
                valItems, extractor, model, config.thresholdImages, config);
            std::vector<std::pair<double, double>> sweep;
            const ThresholdChoice threshold = chooseThreshold(prepared, config, &sweep);
            const double thresholdSeconds = secondsSince(start);

            if (requested == config.trainSizes.back()) {
                for (const auto& entry : sweep)
                    thresholdCsv << opName << ',' << mainSeed << ',' << nImages << ','
                                 << fmt(entry.first, 2) << ',' << fmt(entry.second, 6) << '\n';
            }

            valCsv << opName << ',' << mainSeed << ',' << nImages << ',' << nSamples << ','
                   << model.bestEpoch << ',' << convergence.epochsTo90 << ','
                   << convergence.epochsTo95 << ',' << convergence.epochsTo99 << ','
                   << convergence.epochsToMinLoss << ',' << convergence.epochsToLoss95 << ','
                   << fmt(model.trainSeconds) << ',' << fmt(threshold.threshold) << ','
                   << fmt(sampleScore.precision) << ',' << fmt(sampleScore.recall) << ','
                   << fmt(sampleScore.f1) << ',' << fmt(sampleScore.auc) << ','
                   << fmt(threshold.f1) << ',' << fmt(threshold.precision) << ','
                   << fmt(threshold.recall) << ',' << fmt(model.finalTrainLoss, 6) << '\n';

            for (const EpochRecord& record : model.history)
                convergenceCsv << opName << ',' << mainSeed << ',' << nImages << ','
                               << record.epoch << ',' << fmt(record.trainLoss, 6) << ','
                               << fmt(record.valLoss, 6) << ',' << fmt(record.valF1, 6) << '\n';

            for (double target : {0.60, 0.55, 0.50, 0.47, 0.45, 0.44}) {
                int reached = 0;
                for (const EpochRecord& record : model.history) {
                    if (record.valLoss <= target) { reached = record.epoch; break; }
                }
                targetCsv << opName << ',' << mainSeed << ',' << nImages << ','
                          << fmt(target, 2) << ',' << reached << '\n';
            }

            std::cout << "    bestEpoch=" << model.bestEpoch
                      << " valF1(pixel)=" << fmt(sampleScore.f1)
                      << " valF1(tau)=" << fmt(threshold.f1)
                      << " seuil=" << fmt(threshold.threshold)
                      << " e95=" << convergence.epochsTo95
                      << " eLoss95=" << convergence.epochsToLoss95
                      << " train=" << fmt(model.trainSeconds, 2) << " s"
                      << " seuil_cal=" << fmt(thresholdSeconds, 2) << " s\n";

            if (config.testCurveLimit != 0) {
                const TestSummary test = evaluateBsr(
                    testItems, extractor, model, threshold.threshold, config, config.testCurveLimit);
                testCsv << opName << ',' << mainSeed << ',' << nImages << ',' << test.nImages
                        << ',' << fmt(test.meanPrecision) << ',' << fmt(test.meanRecall) << ','
                        << fmt(test.meanF) << ',' << fmt(test.seconds) << '\n';
                std::cout << "    test (" << test.nImages << " images) F=" << fmt(test.meanF)
                          << " P=" << fmt(test.meanPrecision)
                          << " R=" << fmt(test.meanRecall) << '\n';
                (op == Operator::Sobel ? curveSobel : curveTropical)
                    .push_back({nImages, test.meanF});
            }

            fullModel = std::move(model);
            fullTrainImages = nImages;
            fullThreshold = threshold.threshold;

            if (requested == config.trainSizes.back()) {
                ConvergenceSummary summaryRecord;
                summaryRecord.e90 = convergence.epochsTo90;
                summaryRecord.e95 = convergence.epochsTo95;
                summaryRecord.e99 = convergence.epochsTo99;
                summaryRecord.eLoss95 = convergence.epochsToLoss95;
                summaryRecord.trainLoss = fullModel.finalTrainLoss;
                summaryRecord.minValLoss = convergence.minLoss;
                summaryRecord.seconds = fullModel.trainSeconds;
                const double targets[6] = {0.60, 0.55, 0.50, 0.47, 0.45, 0.44};
                for (int t = 0; t < 6; ++t)
                    summaryRecord.targetEpochs[t] = firstEpochAtValLoss(fullModel, targets[t]);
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
            testItems, extractor, fullModel, fullThreshold, config, config.testFinalLimit);
        finalCsv << opName << ',' << mainSeed << ',' << test.nImages << ','
                 << fmt(fullThreshold) << ',' << fmt(test.meanPrecision) << ','
                 << fmt(test.meanRecall) << ',' << fmt(test.meanF) << ','
                 << fmt(test.seconds) << '\n';
        for (std::size_t i = 0; i < test.perImageF.size(); ++i)
            perImageCsv << opName << ',' << mainSeed << ',' << test.imageNames[i] << ','
                        << fmt(test.perImageF[i], 6) << '\n';
        std::cout << "  F=" << fmt(test.meanF) << " P=" << fmt(test.meanPrecision)
                  << " R=" << fmt(test.meanRecall) << " (" << test.nImages << " images, "
                  << fmt(test.seconds, 1) << " s)\n";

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
            const Convergence convergence = convergenceOf(model);

            double seedThreshold = fullThreshold;
            if (k != 0) {
                start = Clock::now();
                const std::vector<PreparedImage> prepared = prepareValidationImages(
                    valItems, extractor, model, config.thresholdImages, config);
                seedThreshold = chooseThreshold(prepared, config).threshold;
            }

            const TestSummary seedTest = evaluateBsr(
                testItems, extractor, model, seedThreshold, config, config.seedTestLimit);
            seedCsv << opName << ',' << seed << ',' << fullTrainImages << ','
                    << convergence.epochsTo90 << ',' << convergence.epochsTo95 << ','
                    << convergence.epochsTo99 << ',' << convergence.epochsToLoss95 << ','
                    << fmt(model.trainSeconds) << ',' << fmt(seedThreshold) << ','
                    << seedTest.nImages << ',' << fmt(seedTest.meanPrecision) << ','
                    << fmt(seedTest.meanRecall) << ',' << fmt(seedTest.meanF) << '\n';
            std::cout << "    graine " << seed << " : F=" << fmt(seedTest.meanF)
                      << " seuil=" << fmt(seedThreshold)
                      << " e95=" << convergence.epochsTo95 << '\n';

            (op == Operator::Sobel ? seedF1Sobel : seedF1Tropical).push_back(seedTest.meanF);
            (op == Operator::Sobel ? seedPerImageSobel : seedPerImageTropical)
                .push_back(seedTest.perImageF);
        }

        if (op == Operator::Sobel) allSeedImages[0] = seedPerImageSobel;
        else allSeedImages[1] = seedPerImageTropical;

        // NYU : transfert hors distribution.
        if (config.useNyu) {
            if (!fs::exists(config.nyuPath)) {
                std::cout << "  NYU absent (" << config.nyuPath << "), evaluation ignoree\n";
            } else {
                std::cout << "Evaluation OOD sur NYU Depth V2 (" << config.nyuLimit << " images)...\n";
                const TestSummary nyu = evaluateNyu(
                    config.nyuPath, extractor, fullModel, fullThreshold, config, config.nyuLimit);
                nyuCsv << opName << ',' << mainSeed << ',' << nyu.nImages << ','
                       << fmt(fullThreshold) << ',' << fmt(nyu.meanPrecision) << ','
                       << fmt(nyu.meanRecall) << ',' << fmt(nyu.meanF) << ','
                       << fmt(nyu.seconds) << '\n';
                std::cout << "  NYU F=" << fmt(nyu.meanF) << " P=" << fmt(nyu.meanPrecision)
                          << " R=" << fmt(nyu.meanRecall) << '\n';
            }
        }
    }

    // -----------------------------------------------------------------------
    // Resume
    // -----------------------------------------------------------------------

    const std::size_t commonSeedSets = std::min(allSeedImages[0].size(), allSeedImages[1].size());
    for (std::size_t k = 0; k < commonSeedSets; ++k) {
        double delta = 0.0, lo = 0.0, hi = 0.0;
        int wins = 0, ties = 0;
        bootstrapDelta(allSeedImages[1][k], allSeedImages[0][k], delta, lo, hi, wins, ties);
        seedDeltaF.push_back(delta);
    }

    double meanDelta = 0.0, lo = 0.0, hi = 0.0;
    int wins = 0, ties = 0;
    bootstrapDelta(finalTropical.perImageF, finalSobel.perImageF, meanDelta, lo, hi, wins, ties);

    std::ofstream summary(fs::path(config.outDir) / "summary.txt");
    summary << "H3 : impact de l'operateur de contours sur l'apprentissage\n";
    summary << "===========================================================\n\n";
    summary << "Protocole : regression logistique L2 (Adam), memes splits, memes pixels\n";
    summary << "d'entrainement a graine egale, memes hyperparametres. Seul l'operateur de\n";
    summary << "gradient (Sobel 3x3 vs tropical pondere 7x7) change.\n";
    summary << "Test : " << finalSobel.nImages << " images BSDS500, tolerance tau="
            << config.tau << " px, marge=" << config.margin << " px.\n\n";

    summary << "Resultat final (modele entraine sur " << config.trainSizes.back()
            << " images, graine " << config.seeds.front() << ")\n";
    summary << "--------------------------------------------------------------------\n";
    summary << std::left << std::setw(12) << "Operateur"
            << std::right << std::setw(10) << "Seuil"
            << std::setw(10) << "P" << std::setw(10) << "R" << std::setw(10) << "F1" << "\n";
    summary << std::left << std::setw(12) << "Sobel"
            << std::right << std::setw(10) << fmt(finalThresholdSobel)
            << std::setw(10) << fmt(finalSobel.meanPrecision)
            << std::setw(10) << fmt(finalSobel.meanRecall)
            << std::setw(10) << fmt(finalSobel.meanF) << "\n";
    summary << std::left << std::setw(12) << "Tropical"
            << std::right << std::setw(10) << fmt(finalThresholdTropical)
            << std::setw(10) << fmt(finalTropical.meanPrecision)
            << std::setw(10) << fmt(finalTropical.meanRecall)
            << std::setw(10) << fmt(finalTropical.meanF) << "\n\n";

    summary << "Delta F (tropical - Sobel) = " << fmt(meanDelta)
            << " [IC 95% bootstrap : " << fmt(lo) << " ; " << fmt(hi) << "]\n";
    summary << "Images ou tropical > Sobel : " << wins << " / "
            << finalSobel.perImageF.size() << " (egalites : " << ties << ")\n\n";

    summary << "Convergence (modele plein, graine " << config.seeds.front() << ")\n";
    summary << "Vitesse = premiere epoque ou la perte de validation atteint la cible.\n";
    summary << "-------------------------------------------------------------\n";
    summary << std::left << std::setw(12) << "Operateur"
            << std::right << std::setw(10) << "<=0.50"
            << std::setw(10) << "<=0.47"
            << std::setw(10) << "<=0.45"
            << std::setw(10) << "<=0.44"
            << std::setw(14) << "perte val min" << "\n";
    const int targetIndex[4] = {2, 3, 4, 5};
    summary << std::left << std::setw(12) << "Sobel";
    for (int i = 0; i < 4; ++i) summary << std::right << std::setw(10) << convSobel.targetEpochs[targetIndex[i]];
    summary << std::setw(14) << fmt(convSobel.minValLoss, 5) << "\n";
    summary << std::left << std::setw(12) << "Tropical";
    for (int i = 0; i < 4; ++i) summary << std::right << std::setw(10) << convTropical.targetEpochs[targetIndex[i]];
    summary << std::setw(14) << fmt(convTropical.minValLoss, 5) << "\n";
    summary << "\n(reperes absolus de perte de validation ; 0 = cible non atteinte)\n";
    summary << "e95 de la baisse de perte : Sobel=" << convSobel.eLoss95
            << ", Tropical=" << convTropical.eLoss95 << " epoques\n\n";

    summary << "Courbe d'apprentissage (F_tau sur " << config.testCurveLimit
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

    summary << "Fichiers detailles :\n";
    summary << "  learning_curve_val.csv   : F1 pixel et F_tau de validation\n";
    summary << "  learning_curve_test.csv  : F_tau de test vs nombre d'images\n";
    summary << "  convergence.csv          : perte et F1 par epoque\n";
    summary << "  final_test.csv           : resultat final par operateur\n";
    summary << "  per_image_test.csv       : F1 par image\n";
    summary << "  seed_robustness.csv      : trois graines d'entrainement\n";
    summary << "  nyu_ood.csv              : transfert sur NYU Depth V2\n";
    summary << "  cost.csv                 : cout d'extraction des caracteristiques\n";
    summary << "  threshold_curve.csv      : balayage du seuil de validation\n";
    summary << "  convergence_targets.csv  : epoques pour atteindre des pertes cibles\n";

    std::cout << "\n=== RESUME ===\n";
    std::cout << "Sobel    : F=" << fmt(finalSobel.meanF)
              << " P=" << fmt(finalSobel.meanPrecision)
              << " R=" << fmt(finalSobel.meanRecall) << "\n";
    std::cout << "Tropical : F=" << fmt(finalTropical.meanF)
              << " P=" << fmt(finalTropical.meanPrecision)
              << " R=" << fmt(finalTropical.meanRecall) << "\n";
    std::cout << "Delta F = " << fmt(meanDelta)
              << " [" << fmt(lo) << " ; " << fmt(hi) << "]\n";
    std::cout << "Convergence e95 : Sobel=" << convSobel.e95
              << " Tropical=" << convTropical.e95 << "\n";
    std::cout << "Resultats ecrits dans " << config.outDir << "\n";
}

}  // namespace h3
