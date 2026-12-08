/**
 * Gaussian smoothing (first step of the edge pipeline).
 *
 *   Image ──► gaussianBlur(image, sigma) ──► Float Image
 *
 * The kernel has radius ceil(3 sigma) and its values sum to 1.
 * Like convolve(), the border (radius pixels) stays at 0.
 */
#pragma once

#include <cmath>
#include <vector>
#include "image.h"
#include "kernel.h"
#include "convolution.h"

inline Kernel gaussianKernel(double sigma)
{
    const int radius = static_cast<int>(std::ceil(3.0 * sigma));
    const int size = 2 * radius + 1;
    std::vector<double> values;
    double sum = 0.0;
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            const double v = std::exp(-(dx * dx + dy * dy) / (2.0 * sigma * sigma));
            values.push_back(v);
            sum += v;
        }
    }
    for (double& v : values)
        v /= sum;
    return Kernel(size, values);
}

template <typename T>
inline FloatImage gaussianBlur(const Image<T>& image, double sigma)
{
    return convolve(image, gaussianKernel(sigma));
}
