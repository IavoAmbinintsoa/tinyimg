/**
 * Implementation of Sobel edge detection.
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "../utils/image.h"
#include "../utils/kernel.h"
#include "../utils/convolution.h"

class Sobel {
public:
    // Gx detecte les changements verticaux (contours horizontaux).
    static Kernel kernelX()
    {
        return Kernel(3, { -1, 0, 1,
                           -2, 0, 2,
                           -1, 0, 1 });
    }

    // Gy detecte les changements horizontaux (contours verticaux).
    static Kernel kernelY()
    {
        return Kernel(3, { -1, -2, -1,
                            0,  0,  0,
                            1,  2,  1 });
    }

    /**
     * H1 : norme du gradient de Sobel sur une image lissee (pas de clamp).
     * On divise par 8 : pour une image affine I = I0 + g.x on retrouve exactement ||g||_2.
     */
    static FloatImage magnitude(const FloatImage& source)
    {
        const FloatImage gx = convolve(source, kernelX());
        const FloatImage gy = convolve(source, kernelY());
        FloatImage result(source.getWidth(), source.getHeight());
        for (int y = 0; y < source.getHeight(); ++y)
            for (int x = 0; x < source.getWidth(); ++x)
                result.at(x, y) = std::hypot(gx.at(x, y), gy.at(x, y)) / 8.0;
        return result;
    }

    // Direct 3x3 traversal for benchmarks that compare arithmetic rather than neighborhood allocations.
    static void magnitudeDirectInto(const FloatImage& source, FloatImage& result)
    {
        constexpr int kx[3][3] = { {-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1} };
        constexpr int ky[3][3] = { {-1, -2, -1}, {0, 0, 0}, {1, 2, 1} };
        for (int y = 1; y < source.getHeight() - 1; ++y) {
            for (int x = 1; x < source.getWidth() - 1; ++x) {
                double gx = 0.0;
                double gy = 0.0;
                for (int dy = -1; dy <= 1; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        const double value = source.at(x + dx, y + dy);
                        const int weightX = kx[dy + 1][dx + 1];
                        const int weightY = ky[dy + 1][dx + 1];
                        if (weightX != 0)
                            gx += value * weightX;
                        if (weightY != 0)
                            gy += value * weightY;
                    }
                }
                result.at(x, y) = std::hypot(gx, gy) / 8.0;
            }
        }
    }

    static FloatImage magnitudeDirect(const FloatImage& source)
    {
        FloatImage result(source.getWidth(), source.getHeight());
        magnitudeDirectInto(source, result);
        return result;
    }

    // Sobel generique 3x3 : 2 convolutions completes (9 produits chacune, sans sauter 0 ni +/-1)
    // puis sqrt(gx^2 + gy^2). Les coefficients incluent le facteur 1/8.
    static void magnitudeGenericInto(const FloatImage& source, FloatImage& result)
    {
        const double kx[3][3] = {
            { -1.0 / 8.0,  0.0, 1.0 / 8.0 },
            { -2.0 / 8.0,  0.0, 2.0 / 8.0 },
            { -1.0 / 8.0,  0.0, 1.0 / 8.0 }
        };
        const double ky[3][3] = {
            { -1.0 / 8.0, -2.0 / 8.0, -1.0 / 8.0 },
            {  0.0,        0.0,        0.0       },
            {  1.0 / 8.0,  2.0 / 8.0,  1.0 / 8.0 }
        };
        for (int y = 1; y < source.getHeight() - 1; ++y) {
            for (int x = 1; x < source.getWidth() - 1; ++x) {
                double gx = 0.0;
                double gy = 0.0;
                for (int dy = -1; dy <= 1; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        const double value = source.at(x + dx, y + dy);
                        gx += value * kx[dy + 1][dx + 1];
                        gy += value * ky[dy + 1][dx + 1];
                    }
                }
                result.at(x, y) = std::sqrt(gx * gx + gy * gy);
            }
        }
    }

    static FloatImage magnitudeGeneric(const FloatImage& source)
    {
        FloatImage result(source.getWidth(), source.getHeight());
        magnitudeGenericInto(source, result);
        return result;
    }

    // H1 : direction du gradient (angle en radians), utilisee pour l'amincissement
    static FloatImage direction(const FloatImage& source)
    {
        const FloatImage gx = convolve(source, kernelX());
        const FloatImage gy = convolve(source, kernelY());
        FloatImage result(source.getWidth(), source.getHeight());
        for (int y = 0; y < source.getHeight(); ++y)
            for (int x = 0; x < source.getWidth(); ++x)
                result.at(x, y) = std::atan2(gy.at(x, y), gx.at(x, y));
        return result;
    }

    static GrayImage filter(const GrayImage& source)
    {
        const Kernel gx = kernelX();
        const Kernel gy = kernelY();

        // Atao convolution par rapport amle matrice roa etsy ambony dia mivoka ny contours
        // Fa ilay convolution misy pixel negatif nefa dia convertissena ho GrayScale daholo
        const FloatImage horizontal = convolve(source, gx);
        const FloatImage vertical = convolve(source, gy);

        GrayImage result(source.getWidth(), source.getHeight());

        for (int y = 0; y < source.getHeight(); ++y) {
            for (int x = 0; x < source.getWidth(); ++x) {
                const double gxValue = horizontal.at(x, y);
                const double gyValue = vertical.at(x, y);

                // La magnitude combine les deux contours :
                // magnitude = sqrt(Gx² + Gy²) source : wikipedia.

                const double magnitude = std::sqrt(
                    gxValue * gxValue + gyValue * gyValue
                );

                // clamp force la valeur dans [0, 255] , ny negative lasa 0 ny > 255 lasa 255
                const double clipped = std::clamp(magnitude, 0.0, 255.0);
                result.at(x, y).value = static_cast<uint8_t>(clipped);
            }
        }

        return result;
    }
};
