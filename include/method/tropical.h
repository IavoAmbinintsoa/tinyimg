/**
 * Tropical (max-plus) gradient : it replaces the Sobel kernel.
 *
 *   dilation  delta_b(I)(x) = max_y [ I(x - y) + b(y) ]    (tropical convolution)
 *   erosion   eps_b(I)(x)   = min_y [ I(x + y) - b(y) ]    (its dual)
 *   TG = delta_b - eps_b                                    (only +, max, min)
 *
 * Window 7x7 (radius 3), separable weights b(y1, y2) = u[|y1|] + u[|y2|],
 * with u[0] = 0 and u[1], u[2], u[3] <= 0  ->  3 parameters.
 *
 *   flat 3x3 (Beucher gradient) : u = { 0, 0, OFF, OFF }
 *   flat 7x7                    : u = { 0, 0, 0, 0 }
 *
 * The border (3 pixels) stays at 0.
 */
#pragma once

#include <algorithm>
#include <array>
#include <cstdlib>
#include "../utils/image.h"

using TropicalWeights = std::array<double, 4>;

class Tropical {
public:
    static constexpr int RADIUS = 3;
    static constexpr double OFF = -1e9;   // "minus infinity" : the pixel is not used

    static TropicalWeights flat3x3() { return { 0, 0, OFF, OFF }; }

    static FloatImage gradient(const FloatImage& image, const TropicalWeights& u)
    {
        FloatImage result(image.getWidth(), image.getHeight());
        const int r = RADIUS;
        for (int y = r; y < image.getHeight() - r; y++) {
            for (int x = r; x < image.getWidth() - r; x++) {
                double dilation = -1e18;
                double erosion = 1e18;
                for (int dy = -r; dy <= r; dy++) {
                    for (int dx = -r; dx <= r; dx++) {
                        const double b = u[std::abs(dx)] + u[std::abs(dy)];
                        if (b <= OFF)
                            continue;
                        // b is symmetric, so I(x - y) and I(x + y) visit the same pixels
                        const double v = image.at(x + dx, y + dy);
                        dilation = std::max(dilation, v + b);
                        erosion = std::min(erosion, v - b);
                    }
                }
                result.at(x, y) = dilation - erosion;
            }
        }
        return result;
    }

    // ------------------------------------------------------------------
    // Version "meme squelette que convolve()" : sert a comparer a Sobel a egalite.
    // Meme parcours (neighborhood), meme fenetre (size x size), memes bords.
    // Seul le semi-anneau change :  sum += v * k   devient   best = max(best, v + b)
    // ------------------------------------------------------------------

    // Poids b(dx,dy) dans l'ordre de neighborhood() : ligne par ligne, haut-gauche -> bas-droite
    static std::vector<double> weights(const TropicalWeights& u, int size)
    {
        const int radius = size / 2;
        std::vector<double> b;
        for (int dy = -radius; dy <= radius; dy++)
            for (int dx = -radius; dx <= radius; dx++)
                b.push_back(u[std::abs(dx)] + u[std::abs(dy)]);
        return b;
    }

    // Dilatation (max,+) : equivalent tropical de convolve(image, kernel)
    static FloatImage dilate(const FloatImage& image, const TropicalWeights& u, int size = 3)
    {
        FloatImage result(image.getWidth(), image.getHeight());   // rempli de 0
        const int radius = size / 2;
        const std::vector<double> b = weights(u, size);

        for (int y = radius; y < image.getHeight() - radius; y++) {
            for (int x = radius; x < image.getWidth() - radius; x++) {
                std::vector<double> n = image.neighborhood(x, y, size);

                double best = -1e18;                         // neutre du max
                for (std::size_t i = 0; i < n.size(); i++) {
                    best = std::max(best, n[i] + b[i]);
                }
                result.at(x, y) = best;
            }
        }
        return result;
    }

    // Erosion (min,+) : la dualite de la dilatation
    static FloatImage erode(const FloatImage& image, const TropicalWeights& u, int size = 3)
    {
        FloatImage result(image.getWidth(), image.getHeight());
        const int radius = size / 2;
        const std::vector<double> b = weights(u, size);

        for (int y = radius; y < image.getHeight() - radius; y++) {
            for (int x = radius; x < image.getWidth() - radius; x++) {
                std::vector<double> n = image.neighborhood(x, y, size);

                double best = 1e18;                          // neutre du min
                for (std::size_t i = 0; i < n.size(); i++) {
                    best = std::min(best, n[i] - b[i]);
                }
                result.at(x, y) = best;
            }
        }
        return result;
    }

    // Gradient = dilatation - erosion : 2 passes, comme Sobel (Gx puis Gy), puis une combinaison
    static FloatImage gradientSameSkeleton(const FloatImage& image, const TropicalWeights& u, int size = 3)
    {
        const FloatImage dilation = dilate(image, u, size);
        const FloatImage erosion = erode(image, u, size);

        FloatImage result(image.getWidth(), image.getHeight());
        for (int y = 0; y < image.getHeight(); ++y)
            for (int x = 0; x < image.getWidth(); ++x)
                result.at(x, y) = dilation.at(x, y) - erosion.at(x, y);
        return result;
    }
};
