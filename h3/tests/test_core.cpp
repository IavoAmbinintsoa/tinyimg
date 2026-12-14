// Tests unitaires des briques H3 : operateurs, appariement BSDS, metriques
// pixel et regression logistique. Aucune dependance externe.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "h3/CoreOperators.hpp"
#include "h3/Filters.hpp"
#include "h3/LogisticRegression.hpp"
#include "h3/Metrics.hpp"
#include "h3/Types.hpp"
#include "include/method/sobel.h"
#include "include/method/tropical.h"

namespace {

int failures = 0;

void expect(bool condition, const std::string& message) {
    if (condition) return;
    std::cerr << "ECHEC : " << message << "\n";
    ++failures;
}

void expectNear(double actual, double expected, double tolerance,
                const std::string& message) {
    if (std::fabs(actual - expected) <= tolerance) return;
    std::cerr << "ECHEC : " << message << " (attendu " << expected
              << ", obtenu " << actual << ")\n";
    ++failures;
}

h3::GrayImage stepImage(int width, int height, int boundary) {
    h3::GrayImage image(width, height, 0.0f);
    for (int y = 0; y < height; ++y)
        for (int x = boundary; x < width; ++x)
            image.at(x, y) = 1.0f;
    return image;
}

void testTau() {
    expectNear(h3::tauForImage(30, 40), 0.375, 1e-12,
               "tauForImage suit 0,0075 x diagonale");
    expectNear(h3::tauForImage(30, 40, 0.01), 0.5, 1e-12,
               "tauForImage accepte une autre echelle");
}

void testMatching() {
    h3::BoundaryMap detected(16, 16, 0);
    h3::BoundaryMap truth(16, 16, 0);
    detected.at(5, 5) = 1;
    truth.at(5, 5) = 1;
    h3::MatchResult exact = h3::matchBoundaries(detected, truth, 1.5, 0);
    expect(exact.nDetected == 1 && exact.nTruth == 1, "comptage des pixels");
    expect(exact.matchedDetected == 1 && exact.matchedTruth == 1,
           "appariement exact");

    h3::BoundaryMap shifted(16, 16, 0);
    shifted.at(7, 5) = 1;
    h3::MatchResult far = h3::matchBoundaries(shifted, truth, 1.5, 0);
    expect(far.matchedDetected == 0, "pixel hors de tau non apparie");

    detected.at(6, 5) = 1;  // deux detections pour un seul pixel de verite
    h3::MatchResult oneToOne = h3::matchBoundaries(detected, truth, 1.5, 0);
    expect(oneToOne.nDetected == 2 && oneToOne.matchedDetected == 1,
           "appariement un-a-un : une seule detection appariee");
    expect(oneToOne.nTruth == 1 && oneToOne.matchedTruth == 1,
           "rappel complet malgre deux detections");

    h3::BoundaryMap outside(16, 16, 0);
    outside.at(1, 1) = 1;
    h3::BoundaryMap outsideTruth(16, 16, 0);
    outsideTruth.at(1, 1) = 1;
    h3::MatchResult margined = h3::matchBoundaries(outside, outsideTruth, 1.5, 4);
    expect(margined.nDetected == 0 && margined.nTruth == 0,
           "la marge exclut les bords");
}

void testBsdsAggregation() {
    h3::BoundaryMap detected(16, 16, 0);
    detected.at(5, 5) = 1;
    detected.at(9, 9) = 1;

    h3::BoundaryMap annotationA(16, 16, 0);
    annotationA.at(5, 5) = 1;  // detecte
    h3::BoundaryMap annotationB(16, 16, 0);
    annotationB.at(5, 5) = 1;
    annotationB.at(9, 9) = 1;  // un seul des deux detecte

    const h3::Score score = h3::bsdsFmeasure(
        detected, {annotationA, annotationB}, 1.5, 0);
    // Detection : 2 pixels, 2 annotations -> 4 comparaisons, 3 appariees.
    expectNear(score.precision, 0.75, 1e-12, "precision agregee BSDS");
    // Verite : 1 + 2 = 3 pixels, 3 appariees.
    expectNear(score.recall, 1.0, 1e-12, "rappel agrege BSDS");
    expectNear(score.f, 2.0 * 0.75 / 1.75, 1e-12, "F agrege BSDS");
}

void testSampleMetrics() {
    const std::vector<double> probabilities = {0.9, 0.1, 0.8, 0.2};
    const std::vector<std::uint8_t> labels = {1, 0, 0, 1};
    double precision = 0.0, recall = 0.0;
    const double f1 = h3::sampleF1(probabilities, labels, 0.5, &precision, &recall);
    expectNear(precision, 0.5, 1e-12, "precision pixel");
    expectNear(recall, 0.5, 1e-12, "rappel pixel");
    expectNear(f1, 0.5, 1e-12, "F1 pixel");

    const std::vector<double> ranked = {0.8, 0.4, 0.35, 0.1};
    const std::vector<std::uint8_t> rankedLabels = {1, 1, 0, 0};
    expectNear(h3::sampleAuc(ranked, rankedLabels), 1.0, 1e-12, "AUC parfaite");
    expectNear(h3::sampleAveragePrecision(ranked, rankedLabels), 1.0, 1e-12,
               "AP parfaite");
    expectNear(h3::sampleAuc({0.5, 0.5}, {0, 1}), 0.5, 1e-12,
               "AUC avec ex aequo");
}

void testOperators() {
    const int width = 24, height = 16, boundary = 12;
    const h3::GrayImage image = stepImage(width, height, boundary);

    // Sobel 3x3 : operateur du coeur TinyIMG.
    const h3::GrayImage sobel3 = h3::coreSobelMagnitude(image);
    expectNear(sobel3.at(11, 8), 0.5, 1e-5, "Sobel 3x3 : echelon unitaire -> 0,5");
    expectNear(sobel3.at(5, 8), 0.0, 1e-6, "Sobel 3x3 nul loin du contour");

    // Sobel 7x7 : variante experimentale H3, absente du coeur.
    const h3::GrayImage sobel7 = h3::sobelMagnitude7Experimental(image);
    expectNear(sobel7.at(11, 8), 0.5, 1e-5, "Sobel 7x7 : meme normalisation");
    expectNear(sobel7.at(5, 8), 0.0, 1e-6, "Sobel 7x7 nul loin du contour");

    const h3::GrayImage tropical = h3::coreTropicalGradient(image, h3::flat7x7Weights());
    expectNear(tropical.at(11, 8), 1.0, 1e-5,
               "tropical plat 7x7 : fenetre a cheval -> amplitude 1");
    expectNear(tropical.at(4, 8), 0.0, 1e-5,
               "tropical plat 7x7 : fenetre uniforme -> 0");

    const h3::GrayImage flat3 = h3::coreTropicalGradient(image, h3::flat3x3Weights());
    expectNear(flat3.at(11, 8), 1.0, 1e-5, "tropical plat 3x3 : amplitude 1");
    // Le coeur calcule toujours la fenetre 7x7 (rayon 3) : meme avec des
    // poids plats 3x3, le bord de 3 pixels reste nul.
    expectNear(flat3.at(2, 8), 0.0, 0.0, "tropical plat 3x3 : bord de 3 px du coeur");
}

// Compare l'adaptateur H3 aux fonctions du coeur TinyIMG sur des images
// synthetiques, avec une tolerance de conversion double -> float.
void testCoreAdapter() {
    h3::GrayImage image(23, 17, 0.0f);
    for (int y = 0; y < image.height; ++y)
        for (int x = 0; x < image.width; ++x)
            image.at(x, y) = static_cast<float>((x * 37 + y * 101) % 251) / 250.0f;

    const FloatImage coreInput = h3::toCoreImage(image);
    const h3::GrayImage roundTrip = h3::fromCoreImage(coreInput);
    for (int y = 0; y < image.height; ++y)
        for (int x = 0; x < image.width; ++x)
            expectNear(roundTrip.at(x, y), image.at(x, y), 0.0,
                       "conversion H3 -> coeur -> H3 exacte");

    const h3::GrayImage sobel = h3::coreSobelMagnitude(image);
    const FloatImage sobelReference = Sobel::magnitude(coreInput);
    for (int y = 0; y < image.height; ++y)
        for (int x = 0; x < image.width; ++x)
            expectNear(sobel.at(x, y), sobelReference.at(x, y), 1e-6,
                       "adaptateur Sobel = Sobel::magnitude");

    const h3::GrayImage direction = h3::coreSobelDirection(image);
    const FloatImage directionReference = Sobel::direction(coreInput);
    for (int y = 0; y < image.height; ++y)
        for (int x = 0; x < image.width; ++x)
            expectNear(direction.at(x, y), directionReference.at(x, y), 1e-6,
                       "adaptateur direction = Sobel::direction");

    expect(h3::flat3x3Weights() == Tropical::flat3x3(),
           "poids plat 3x3 identiques a Tropical::flat3x3()");

    for (const h3::TropicalWeights& weights :
         {h3::flat3x3Weights(), h3::flat7x7Weights(), h3::weighted7x7Weights()}) {
        const h3::GrayImage adapted = h3::coreTropicalGradient(image, weights);
        const FloatImage reference = Tropical::gradient(coreInput, weights);
        for (int y = 0; y < image.height; ++y)
            for (int x = 0; x < image.width; ++x)
                expectNear(adapted.at(x, y), reference.at(x, y), 1e-5,
                           "adaptateur tropical = Tropical::gradient");

        // Reference 2-D independante, sur la zone interieure du coeur (rayon 3).
        const int r = 3;
        for (int y = r; y < image.height - r; ++y) {
            for (int x = r; x < image.width - r; ++x) {
                double dilation = -1e18, erosion = 1e18;
                for (int dy = -r; dy <= r; ++dy) {
                    for (int dx = -r; dx <= r; ++dx) {
                        const double b = weights[static_cast<std::size_t>(std::abs(dx))]
                                       + weights[static_cast<std::size_t>(std::abs(dy))];
                        if (b <= -1e9) continue;
                        const double v = image.at(x + dx, y + dy);
                        dilation = std::max(dilation, v + b);
                        erosion = std::min(erosion, v - b);
                    }
                }
                expectNear(adapted.at(x, y), dilation - erosion, 1e-4,
                           "tropical du coeur = reference 2-D");
            }
        }
    }
}

void testLogistic() {
    // Probleme lineairement separable : x1 + x2 > 1.
    const float X[] = {
        0.0f, 0.0f,
        0.0f, 1.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
    };
    const std::uint8_t y[] = {0, 1, 1, 1};
    h3::LogisticConfig config;
    config.maxEpochs = 200;
    config.evalEvery = 10;
    config.learningRate = 0.05;
    config.l2 = 1e-4;
    config.patience = 0;
    config.recordSnapshots = true;
    h3::LogisticRegression regression;
    const h3::TrainResult model = regression.fit(
        X, y, 4, 2, X, y, 4, config);

    expect(model.nFeatures == 2, "nombre de caracteristiques");
    expect(model.history.size() >= 10, "historique d'evaluation rempli");
    expect(model.snapshots.size() == model.history.size(),
           "un instantane par evaluation");
    expect(!model.history.empty() && model.history.back().valAuc > 0.9,
           "AUC d'entrainement elevee");
    expect(!model.history.empty() && model.history.back().valF1 >= 0.99,
           "F1 au seuil 0,5 apres convergence");

    double correct = 0.0;
    for (int i = 0; i < 4; ++i) {
        const double p = h3::LogisticRegression::predict(model, &X[2 * i]);
        if ((p >= 0.5) == (y[i] != 0)) correct += 1.0;
    }
    expectNear(correct, 4.0, 1e-12, "classification parfaite du jouet");
}

}  // namespace

int main() {
    testTau();
    testMatching();
    testBsdsAggregation();
    testSampleMetrics();
    testOperators();
    testCoreAdapter();
    testLogistic();

    if (failures != 0) {
        std::cerr << failures << " test(s) en echec\n";
        return EXIT_FAILURE;
    }
    std::cout << "Tous les tests H3 passent\n";
    return EXIT_SUCCESS;
}
