#pragma once

#include "h3/Types.hpp"

namespace h3 {

// Flou gaussien separable. Le bord (rayon) reste a 0, comme dans le
// pipeline du pilote : les experiences ignorent une marge interieure.
GrayImage gaussianBlur(const GrayImage& image, double sigma);

// Filtres de fenetre carree (r = rayon), calcules uniquement lorsque la
// fenetre complete est dans l'image.
GrayImage boxMean(const GrayImage& image, int radius);
GrayImage boxMax(const GrayImage& image, int radius);
GrayImage boxStd(const GrayImage& image, int radius);

// ---------------------------------------------------------------------------
// Variantes EXPERIMENTALES H3, absentes du coeur de TinyIMG.
// Elles ne doivent jamais etre presentees comme l'operateur de TinyIMG.
// ---------------------------------------------------------------------------

// Extension separable 7x7 du Sobel (lissage triangulaire, derivee lineaire),
// normalisee pour qu'un echelon unitaire donne 0,5.
GrayImage sobelMagnitude7Experimental(const GrayImage& image);

// Composantes gx/gy de la meme variante 7x7, utilisees par l'ablation NMS 7x7.
void experimentalSobelComponents(const GrayImage& image, int radius,
                                 GrayImage& gx, GrayImage& gy);

// Direction (angle en radians) de la variante 7x7 experimentale.
GrayImage experimentalSobelDirection(const GrayImage& image, int radius);

}  // namespace h3
