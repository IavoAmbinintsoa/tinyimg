#pragma once

#include <array>
#include <vector>

#include "h3/Types.hpp"

namespace h3 {

// Flou gaussien separable. Le bord (rayon) reste a 0, comme dans le
// pipeline du pilote : les experiences ignorent une marge interieure.
GrayImage gaussianBlur(const GrayImage& image, double sigma);

// Norme du gradient de Sobel. `radius` = 1 donne le noyau 3x3 classique,
// `radius` = 3 donne son extension separable 7x7 (lissage triangulaire et
// derivee lineaire), normalisee pour qu'un echelon unitaire donne 0,5.
GrayImage sobelMagnitude(const GrayImage& image, int radius = 1);

// Composantes gx et gy du meme gradient de Sobel. Partagees par la norme et
// par la suppression des non-maxima, afin d'utiliser exactement le meme
// operateur aux deux endroits.
void sobelComponents(const GrayImage& image, int radius, GrayImage& gx, GrayImage& gy);

using TropicalWeights = std::array<double, 4>;

// Gradient tropical (max,+) : delta_b(I) - epsilon_b(I). Le rayon effectif est
// deduit des poids : les poids -1e9 desactivent les pixels eloignes.
// u[0] = 0, u[i] <= 0.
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
