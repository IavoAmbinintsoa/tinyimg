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
    int convergenceImages = 10;  // images fixes pour la trajectoire F_tau
    int testCurveLimit = 50;     // images de test pour les courbes
    int testFinalLimit = 0;      // 0 = toutes les images de test
    int seedTestLimit = 100;     // images de test pour la robustesse multi-graines
    int nyuLimit = 50;
    bool useNyu = true;
    bool verbose = false;

    std::vector<std::uint32_t> seeds = {12345, 777, 2024};
    // Tolerance BSDS : tau = tauScale x diagonale. Si `tau` > 0, cette valeur
    // fixe prend le dessus (utile pour reproduire un ancien run).
    double tauScale = 0.0075;
    double tau = 0.0;
    int margin = 18;
    // 3x3 (coeur TinyIMG) ou 7x7 (variante experimentale H3).
    int sobelSupport = 3;
    // Rayon du Sobel utilise par la suppression des non-maxima (1 = 3x3,
    // 3 = 7x7, 0 = pas de NMS). Le NMS est fixe dans l'experience principale.
    int nmsRadius = 1;
    // "flat3" (reference TinyIMG, programme principal), "flat7" ou
    // "weighted7" (variantes experimentales H3 executees par le coeur).
    std::string tropicalVariant = "flat3";
    // Seuil de discontinuite de profondeur NYU, en metres par pixel.
    double nyuDepthThreshold = 0.05;
};

struct ThresholdChoice {
    double threshold = 0.5;
    double precision = 0.0;     // precision BSDS globale
    double recall = 0.0;        // rappel BSDS global
    double f1 = 0.0;            // F_BSDS global (critere de selection)
    double meanImageF = 0.0;    // moyenne des F par image
    double consensusF1 = 0.0;   // metrique consensus du pilote
};

struct TestSummary {
    int nImages = 0;
    double meanPrecision = 0.0;
    double meanRecall = 0.0;
    double meanF = 0.0;          // moyenne des F par image
    double globalPrecision = 0.0;
    double globalRecall = 0.0;
    double globalF = 0.0;        // compteurs BSDS sommes sur les images
    double meanConsensusF = 0.0;
    double meanConsensusPrecision = 0.0;
    double meanConsensusRecall = 0.0;
    double seconds = 0.0;
    double operatorSeconds = 0.0;
    long long nDetected = 0;
    long long nTruth = 0;
    long long matchedDetected = 0;
    long long matchedTruth = 0;
    std::vector<double> perImageF;
    std::vector<double> perImageConsensusF;
    std::vector<std::string> imageNames;
};

void runExperiment(const ExperimentConfig& config);

}  // namespace h3
