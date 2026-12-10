#pragma once

#include <cstdint>
#include <vector>

namespace h3 {

struct LogisticConfig {
    double learningRate = 0.01;
    double l2 = 1e-3;
    int maxEpochs = 400;
    int evalEvery = 10;
    int patience = 60;       // en evaluations
    bool verbose = false;
    // Conserve les poids bruts a chaque evaluation : permet d'evaluer la
    // trajectoire (F_tau par epoque) sans reentrainer.
    bool recordSnapshots = false;
};

struct EpochRecord {
    int epoch = 0;
    double trainLoss = 0.0;
    double valLoss = 0.0;
    // F1 pixel au seuil fixe 0,5 (et non au meilleur seuil de l'epoque).
    double valF1 = 0.0;
    double valPrecision = 0.0;
    double valRecall = 0.0;
    double valAuc = 0.0;
    double valAp = 0.0;
};

struct EpochSnapshot {
    int epoch = 0;
    std::vector<double> weightsRaw;
    double biasRaw = 0.0;
};

struct TrainResult {
    int nFeatures = 0;
    std::vector<double> weights;   // espace standardise
    double bias = 0.0;
    std::vector<double> mean;
    std::vector<double> stddev;
    std::vector<double> weightsRaw;  // w / sigma
    double biasRaw = 0.0;
    std::vector<EpochRecord> history;
    std::vector<EpochSnapshot> snapshots;
    int bestEpoch = 0;
    double bestValF1 = 0.0;
    double finalTrainLoss = 0.0;
    double trainSeconds = 0.0;
};

class LogisticRegression {
public:
    // Entraine une regression logistique L2 avec Adam. Les colonnes de X sont
    // standardisees avec les statistiques de l'ensemble d'entrainement.
    TrainResult fit(const float* X, const std::uint8_t* y, int n, int d,
                    const float* valX, const std::uint8_t* valY, int nVal,
                    const LogisticConfig& config) const;

    static double sigmoid(double z);

    // Probabilite pour un vecteur de caracteristiques brut.
    static double predict(const TrainResult& model, const float* x);

    // Probabilite a partir d'un score deja calcule (biasRaw + wRaw . x).
    static double probabilityFromScore(double score);
};

}  // namespace h3
