/**
 * Implementation of Sobel edge detection.
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "image.h"
#include "kernel.h"
#include "convolution.h"

class Sobel {
public:
    static GrayImage filter(const GrayImage& source)
    {
        // Ireto matrice reto hono tonga dia manao lissage no detection
        // Gx detecte les changements verticaux (contours horizontaux).
        // Gy detecte les changements horizontaux (contours verticaux).
        const std::vector<double> gxValues {
            -1, 0, 1,
            -2, 0, 2,
            -1, 0, 1
        };
        const std::vector<double> gyValues {
            -1, -2, -1,
             0,  0,  0,
             1,  2,  1
        };

        const Kernel gx(3, gxValues);
        const Kernel gy(3, gyValues);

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
