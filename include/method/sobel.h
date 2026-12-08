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
