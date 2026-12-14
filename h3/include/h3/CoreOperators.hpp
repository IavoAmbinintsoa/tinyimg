/**
 * Adaptateur vers les operateurs du coeur de TinyIMG.
 *
 * H3 stocke ses images en float (`h3::GrayImage`) alors que le coeur
 * (`include/method/sobel.h`, `include/method/tropical.h`) travaille sur
 * `FloatImage` (double). Cet adaptateur ne fait que la conversion de type :
 * aucune formule d'operateur n'est reimplementee ici.
 *
 * Les variantes 7x7 restent des experiences H3 :
 *   - `sobelMagnitude7Experimental` (dans Filters.hpp) n'existe pas dans le
 *     coeur et ne doit pas etre presentee comme l'operateur de TinyIMG ;
 *   - `flat7x7Weights` / `weighted7x7Weights` utilisent bien le code du coeur
 *     (`Tropical::gradient`) mais ne sont pas la configuration du programme
 *     principal, qui utilise `Tropical::flat3x3()`.
 */
#pragma once

#include <array>

#include "h3/Types.hpp"
#include "include/utils/image.h"

namespace h3 {

using TropicalWeights = std::array<double, 4>;

// Conversions explicites entre les types H3 (float) et TinyIMG (double).
// Les valeurs et les bords sont preserves ; aucune normalisation n'est ajoutee.
FloatImage toCoreImage(const GrayImage& image);
GrayImage fromCoreImage(const FloatImage& image);

// Operateurs partages : appels directs a Sobel::magnitude, Sobel::direction
// et Tropical::gradient du coeur TinyIMG.
GrayImage coreSobelMagnitude(const GrayImage& image);
GrayImage coreSobelDirection(const GrayImage& image);  // angle en radians
GrayImage coreTropicalGradient(const GrayImage& image,
                               const TropicalWeights& weights);

// Configuration de reference du programme principal TinyIMG.
TropicalWeights flat3x3Weights();
// Variantes experimentales H3, executees par le meme code du coeur.
TropicalWeights flat7x7Weights();
TropicalWeights weighted7x7Weights();

}  // namespace h3
