#pragma once

#include <cstdint>
#include <vector>

#include "h3/Types.hpp"

namespace h3 {

// Tolerance officielle du benchmark BSDS500 : 0,0075 x diagonale de l'image.
double tauForImage(int width, int height, double scale = 0.0075);

// Dilatation binaire par un disque de rayon tau (approximation entiere).
BoundaryMap dilateDisk(const BoundaryMap& map, double tau);

// ---------------------------------------------------------------------------
// Metrique consensus (personnalisee, plusieurs-pour-un)
// ---------------------------------------------------------------------------

// Verite terrain preparee une seule fois : sa dilatation et son nombre de
// pixels servent a evaluer tous les seuils d'une image sans les recalculer.
struct TruthContext {
    BoundaryMap truth;
    BoundaryMap near;
    long long pixels = 0;
};

TruthContext prepareTruth(const BoundaryMap& truth, double tau, int margin);

// Mesure F "plusieurs-pour-un" utilisee par le pilote. Un pixel detecte est
// correct s'il tombe a moins de tau d'un pixel de verite, et un pixel de verite
// est retrouve si un pixel detecte tombe dans son disque. Plusieurs pixels
// peuvent donc correspondre au meme pixel de verite. Ce n'est PAS la metrique
// officielle BSDS ; elle est conservee pour comparer avec le pilote.
Score consensusFmeasurePrepared(const BoundaryMap& detected, const TruthContext& truth,
                                double tau, int margin);
Score consensusFmeasure(const BoundaryMap& detected, const BoundaryMap& truth,
                        double tau, int margin);

// Ancien nom, conserve pour les appelants historiques.
Score fmeasure(const BoundaryMap& detected, const BoundaryMap& truth, double tau, int margin);

// ---------------------------------------------------------------------------
// Metrique BSDS (appariement un-a-un, annotation par annotation)
// ---------------------------------------------------------------------------

struct MatchResult {
    long long nDetected = 0;
    long long nTruth = 0;
    long long matchedDetected = 0;
    long long matchedTruth = 0;
};

// Appariement biparti de cardinalite maximale entre les pixels des deux cartes,
// avec une arete si la distance euclidienne est <= tau. Chaque pixel est apparie
// au plus une fois : c'est la propriete qui manquait a la metrique consensus.
// La zone [margin, dimension - margin) est seule evaluee.
//
// Le benchmark Berkeley minimise un cout d'appariement avec un cout de rejet
// (outlier) superieur a tau ; la cardinalite maximale est donc le facteur qui
// determine precision et rappel, et l'appariement de cout minimal ne les change
// pas. On calcule cette cardinalite exactement par Hopcroft-Karp.
MatchResult matchBoundaries(const BoundaryMap& detected, const BoundaryMap& truth,
                            double tau, int margin);

// F_BSDS agregee sur toutes les annotations humaines d'une image : les
// compteurs sont sommes annotation par annotation, comme dans boundaryPRfast.
// Si `aggregate` est fourni, il recoit les compteurs de l'image, ce qui permet
// de calculer ensuite une precision/rappel globaux sur tout le jeu de test.
Score bsdsFmeasure(const BoundaryMap& detected,
                   const std::vector<BoundaryMap>& annotations,
                   double tau, int margin,
                   MatchResult* aggregate = nullptr);

// ---------------------------------------------------------------------------
// Metriques pixel a pixel sur un echantillon equilibre
// ---------------------------------------------------------------------------

BoundaryMap thresholdProbability(const GrayImage& probability, double threshold);

// Amincissement par suppression des non-maxima. La direction est derivee du
// gradient de l'image lissee. `radius` permet d'utiliser le meme noyau Sobel
// que l'operateur evalue (1 = 3x3, 3 = 7x7).
GrayImage nonMaximumSuppression(const GrayImage& probability, const GrayImage& gray,
                                double sigma, int radius = 1);

// F1 pixel-level sans tolerance (utilise pour choisir le seuil sur validation).
double sampleF1(const std::vector<double>& probabilities,
                const std::vector<std::uint8_t>& labels,
                double threshold,
                double* precisionOut = nullptr,
                double* recallOut = nullptr);

// AUC ROC calculee par rangs (ties = 0.5).
double sampleAuc(const std::vector<double>& probabilities,
                 const std::vector<std::uint8_t>& labels);

// Average precision (aire sous la courbe precision-rappel), ties groupees.
double sampleAveragePrecision(const std::vector<double>& probabilities,
                              const std::vector<std::uint8_t>& labels);

}  // namespace h3
