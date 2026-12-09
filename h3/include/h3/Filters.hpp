#pragma once

#include <array>
#include <vector>

#include "h3/Types.hpp"

namespace h3 {

// Flou gaussien separable. Le bord (rayon) reste a 0, comme dans le
// pipeline H1 : les experiences ignorent une marge interieure.
GrayImage gaussianBlur(const GrayImage& image, double sigma);

// Norme du gradient de Sobel, divisee par 8 (convention H1).
GrayImage sobelMagnitude(const GrayImage& image);

using TropicalWeights = std::array<double, 4>;

// Gradient tropical (max,+) : delta_b(I) - epsilon_b(I), fenetre 7x7.
// u[0] = 0, u[i] <= 0 ; les poids -1e9 desactivent les pixels eloignes.
GrayImage tropicalGradient(const GrayImage& image, const TropicalWeights& u);

TropicalWeights flat3x3Weights();
TropicalWeights flat7x7Weights();
TropicalWeights weighted7x7Weights();

// Filtres de fenetre carree (r = rayon), calcules uniquement lorsque la
// fenetre complete est dans l'image.
GrayImage boxMean(const GrayImage& image, int radius);
GrayImage boxMax(const GrayImage& image, int radius);
GrayImage boxStd(const GrayImage& image, int radius);

}  // namespace h3
