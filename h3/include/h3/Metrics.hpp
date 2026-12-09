#pragma once

#include <vector>

#include "h3/Types.hpp"

namespace h3 {

// Dilatation binaire par un disque de rayon tau (approximation entiere).
BoundaryMap dilateDisk(const BoundaryMap& map, double tau);

// Verite terrain preparee une seule fois : sa dilatation et son nombre de
// pixels servent a evaluer tous les seuils d'une image sans les recalculer.
struct TruthContext {
    BoundaryMap truth;
    BoundaryMap near;
    long long pixels = 0;
};

TruthContext prepareTruth(const BoundaryMap& truth, double tau, int margin);

// Mesure F de H1 : appariement "plusieurs-pour-un" avec tolerance tau.
// Les pixels a moins de `margin` du bord sont ignores.
Score fmeasurePrepared(const BoundaryMap& detected, const TruthContext& truth,
                       double tau, int margin);

Score fmeasure(const BoundaryMap& detected, const BoundaryMap& truth, double tau, int margin);

BoundaryMap thresholdProbability(const GrayImage& probability, double threshold);

// Amincissement par suppression des non-maxima. La direction utilisee est
// celle du gradient de Sobel de l'image lissee (identique pour les deux
// operateurs, comme dans H1).
GrayImage nonMaximumSuppression(const GrayImage& probability, const GrayImage& gray, double sigma);

// F1 pixel-level sans tolerance (utilise pour choisir le seuil sur validation).
double sampleF1(const std::vector<double>& probabilities,
                const std::vector<std::uint8_t>& labels,
                double threshold,
                double* precisionOut = nullptr,
                double* recallOut = nullptr);

// AUC ROC calculee par rangs (ties = 0.5).
double sampleAuc(const std::vector<double>& probabilities,
                 const std::vector<std::uint8_t>& labels);

}  // namespace h3
