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

//Gray Image ──► convolve(image, kernel) ──► Float Image

inline FloatImage convolve(const GrayImage& image, const Kernel& kernel)
{
    FloatImage result(image.getWidth(), image.getHeight());   // filled with 0

    int size = kernel.getSize();
    int radius = size / 2;
    const std::vector<double>& k = kernel.getValues();

    for (int y = radius; y < image.getHeight() - radius; y++) {
        for (int x = radius; x < image.getWidth() - radius; x++) {
            std::vector<GrayPixel> n = image.neighborhood(x, y, size);

            double sum = 0.0;
            for (std::size_t i = 0; i < n.size(); i++) {
                sum += n[i].value * k[i];
            }
            result.at(x, y) = sum;
        }
    }
    return result;
}
