#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace h3 {

struct ExperimentConfig {
    std::string bsrRoot = "h3/data/BSR/BSDS500/data";
    std::string nyuPath = "/mnt/disk/Download/nyu_depth_v2_labeled.mat";
    std::string outDir = "h3/results";

    std::vector<int> trainSizes = {1, 2, 5, 10, 25, 50, 100, 200};
    int positivesPerImage = 400;
    int negativesPerImage = 400;
    int poolPositivesPerImage = 600;
    int poolNegativesPerImage = 600;
    int minVotes = 3;
    int negativeMargin = 3;

    int maxEpochs = 400;
    int evalEvery = 5;
    double learningRate = 0.02;
    double l2 = 1e-3;

    int thresholdImages = 25;    // images de validation pour calibrer le seuil
    int testCurveLimit = 50;     // images de test pour les courbes
    int testFinalLimit = 0;      // 0 = toutes les images de test
    int seedTestLimit = 100;     // images de test pour la robustesse multi-graines
    int nyuLimit = 50;
    bool useNyu = true;
    bool verbose = false;

    std::vector<std::uint32_t> seeds = {12345, 777, 2024};
    double tau = 4.3;
    int margin = 16;
};

struct ThresholdChoice {
    double threshold = 0.5;
    double precision = 0.0;
    double recall = 0.0;
    double f1 = 0.0;
};

struct TestSummary {
    int nImages = 0;
    double meanPrecision = 0.0;
    double meanRecall = 0.0;
    double meanF = 0.0;
    double seconds = 0.0;
    std::vector<double> perImageF;
    std::vector<std::string> imageNames;
};

void runExperiment(const ExperimentConfig& config);

}  // namespace h3
