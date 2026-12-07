/**
 * Generic convolution : apply any kernel on a gray image.
 *
 *   Gray Image ──► convolve(image, kernel) ──► Float Image
 *
 * The result is a FloatImage because the values can be negative or > 255.
 * The border (radius pixels around the image) is ignored and stays at 0.
 */
#pragma once

#include <vector>
#include "image.h"
#include "kernel.h"

// Read a pixel as a number (works for a gray image and for a float image)
inline double valueOf(const GrayPixel& p) { return p.value; }
inline double valueOf(double v) { return v; }

//Gray Image (or Float Image) ──► convolve(image, kernel) ──► Float Image

template <typename T>
inline FloatImage convolve(const Image<T>& image, const Kernel& kernel)
{
    FloatImage result(image.getWidth(), image.getHeight());   // filled with 0

    int size = kernel.getSize();
    int radius = size / 2;
    const std::vector<double>& k = kernel.getValues();

    for (int y = radius; y < image.getHeight() - radius; y++) {
        for (int x = radius; x < image.getWidth() - radius; x++) {
            std::vector<T> n = image.neighborhood(x, y, size);

            double sum = 0.0;
            for (std::size_t i = 0; i < n.size(); i++) {
                sum += valueOf(n[i]) * k[i];
            }
            result.at(x, y) = sum;
        }
    }
    return result;
}
