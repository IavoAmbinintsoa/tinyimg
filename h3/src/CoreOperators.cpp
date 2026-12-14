#include "h3/CoreOperators.hpp"

#include "include/method/sobel.h"
#include "include/method/tropical.h"

namespace h3 {

FloatImage toCoreImage(const GrayImage& image) {
    FloatImage core(image.width, image.height);
    for (int y = 0; y < image.height; ++y)
        for (int x = 0; x < image.width; ++x)
            core.at(x, y) = image.at(x, y);
    return core;
}

GrayImage fromCoreImage(const FloatImage& image) {
    GrayImage result(image.getWidth(), image.getHeight(), 0.0f);
    for (int y = 0; y < image.getHeight(); ++y)
        for (int x = 0; x < image.getWidth(); ++x)
            result.at(x, y) = static_cast<float>(image.at(x, y));
    return result;
}

GrayImage coreSobelMagnitude(const GrayImage& image) {
    return fromCoreImage(Sobel::magnitude(toCoreImage(image)));
}

GrayImage coreSobelDirection(const GrayImage& image) {
    return fromCoreImage(Sobel::direction(toCoreImage(image)));
}

GrayImage coreTropicalGradient(const GrayImage& image,
                               const TropicalWeights& weights) {
    return fromCoreImage(Tropical::gradient(toCoreImage(image), weights));
}

TropicalWeights flat3x3Weights() {
    return Tropical::flat3x3();
}

TropicalWeights flat7x7Weights() {
    // Configuration plate 7x7 documentee par le coeur : tous les poids valent 0.
    return {0.0, 0.0, 0.0, 0.0};
}

TropicalWeights weighted7x7Weights() {
    // Variante historique du pilote H3 ; le code execute reste celui du coeur.
    return {0.0, -4.0, -1.5, -13.5};
}

}  // namespace h3
