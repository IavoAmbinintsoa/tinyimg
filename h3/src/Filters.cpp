#include "h3/Filters.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace h3 {
namespace {

std::vector<float> gaussianKernel1D(double sigma) {
    const int radius = static_cast<int>(std::ceil(3.0 * sigma));
    std::vector<float> kernel(static_cast<std::size_t>(2 * radius + 1));
    double sum = 0.0;
    for (int i = -radius; i <= radius; ++i) {
        const double v = std::exp(-(i * i) / (2.0 * sigma * sigma));
        kernel[static_cast<std::size_t>(i + radius)] = static_cast<float>(v);
        sum += v;
    }
    for (float& v : kernel) v = static_cast<float>(v / sum);
    return kernel;
}

int kernelRadius(const std::vector<float>& kernel) {
    return static_cast<int>(kernel.size() / 2);
}

// Lissage triangulaire [1, 2, ..., r+1, ..., 2, 1], somme normalisee a 1.
std::vector<float> sobelSmoothing(int radius) {
    std::vector<float> kernel(static_cast<std::size_t>(2 * radius + 1));
    double sum = 0.0;
    for (int i = -radius; i <= radius; ++i) {
        const double v = radius + 1 - std::abs(i);
        kernel[static_cast<std::size_t>(i + radius)] = static_cast<float>(v);
        sum += v;
    }
    for (float& v : kernel) v = static_cast<float>(v / sum);
    return kernel;
}

// Derivee lineaire [-r, ..., -1, 0, 1, ..., r], normalisee pour que la somme
// des poids positifs vaille 0,5 : un echelon unitaire donne une composante 0,5.
std::vector<float> sobelDerivative(int radius) {
    std::vector<float> kernel(static_cast<std::size_t>(2 * radius + 1));
    double positiveSum = 0.0;
    for (int i = -radius; i <= radius; ++i) {
        kernel[static_cast<std::size_t>(i + radius)] = static_cast<float>(i);
        if (i > 0) positiveSum += i;
    }
    for (float& v : kernel) v = static_cast<float>(v / (2.0 * positiveSum));
    return kernel;
}

// Convolution 1-D valide : seuls les pixels ou le noyau tient entierement
// sont calcules, les autres restent a zero.
GrayImage convolve1D(const GrayImage& image, const std::vector<float>& kernel,
                     bool horizontal) {
    const int radius = kernelRadius(kernel);
    GrayImage result(image.width, image.height, 0.0f);
    if (horizontal) {
        for (int y = 0; y < image.height; ++y) {
            for (int x = radius; x < image.width - radius; ++x) {
                float sum = 0.0f;
                for (int k = -radius; k <= radius; ++k)
                    sum += image.at(x + k, y) * kernel[static_cast<std::size_t>(k + radius)];
                result.at(x, y) = sum;
            }
        }
    } else {
        for (int y = radius; y < image.height - radius; ++y) {
            for (int x = 0; x < image.width; ++x) {
                float sum = 0.0f;
                for (int k = -radius; k <= radius; ++k)
                    sum += image.at(x, y + k) * kernel[static_cast<std::size_t>(k + radius)];
                result.at(x, y) = sum;
            }
        }
    }
    return result;
}

}  // namespace

GrayImage gaussianBlur(const GrayImage& image, double sigma) {
    const std::vector<float> kernel = gaussianKernel1D(sigma);
    const int r = kernelRadius(kernel);
    GrayImage horizontal(image.width, image.height, 0.0f);
    GrayImage result(image.width, image.height, 0.0f);

    for (int y = 0; y < image.height; ++y)
        for (int x = r; x < image.width - r; ++x) {
            float sum = 0.0f;
            for (int k = -r; k <= r; ++k)
                sum += image.at(x + k, y) * kernel[static_cast<std::size_t>(k + r)];
            horizontal.at(x, y) = sum;
        }

    for (int y = r; y < image.height - r; ++y)
        for (int x = r; x < image.width - r; ++x) {
            float sum = 0.0f;
            for (int k = -r; k <= r; ++k)
                sum += horizontal.at(x, y + k) * kernel[static_cast<std::size_t>(k + r)];
            result.at(x, y) = sum;
        }
    return result;
}

void experimentalSobelComponents(const GrayImage& image, int radius, GrayImage& gx, GrayImage& gy) {
    const int r = std::max(1, radius);
    const std::vector<float> smoothing = sobelSmoothing(r);
    const std::vector<float> derivative = sobelDerivative(r);

    // gx = derivee horizontale puis lissage vertical ; gy = l'inverse.
    const GrayImage dx = convolve1D(image, derivative, true);
    gx = convolve1D(dx, smoothing, false);
    const GrayImage dy = convolve1D(image, derivative, false);
    gy = convolve1D(dy, smoothing, true);
}

GrayImage sobelMagnitude7Experimental(const GrayImage& image) {
    GrayImage gx, gy;
    experimentalSobelComponents(image, 3, gx, gy);
    GrayImage result(image.width, image.height, 0.0f);
    for (std::size_t k = 0; k < result.data.size(); ++k)
        result.data[k] = std::sqrt(gx.data[k] * gx.data[k] + gy.data[k] * gy.data[k]);
    return result;
}

GrayImage experimentalSobelDirection(const GrayImage& image, int radius) {
    GrayImage gx, gy;
    experimentalSobelComponents(image, radius, gx, gy);
    GrayImage result(image.width, image.height, 0.0f);
    for (int y = 0; y < image.height; ++y)
        for (int x = 0; x < image.width; ++x)
            result.at(x, y) = static_cast<float>(
                std::atan2(static_cast<double>(gy.at(x, y)),
                           static_cast<double>(gx.at(x, y))));
    return result;
}

GrayImage boxMean(const GrayImage& image, int r) {
    GrayImage horizontal(image.width, image.height, 0.0f);
    GrayImage result(image.width, image.height, 0.0f);
    const float norm = 1.0f / static_cast<float>(2 * r + 1);

    for (int y = 0; y < image.height; ++y)
        for (int x = r; x < image.width - r; ++x) {
            float sum = 0.0f;
            for (int k = -r; k <= r; ++k) sum += image.at(x + k, y);
            horizontal.at(x, y) = sum * norm;
        }
    for (int y = r; y < image.height - r; ++y)
        for (int x = r; x < image.width - r; ++x) {
            float sum = 0.0f;
            for (int k = -r; k <= r; ++k) sum += horizontal.at(x, y + k);
            result.at(x, y) = sum * norm;
        }
    return result;
}

GrayImage boxMax(const GrayImage& image, int r) {
    GrayImage horizontal(image.width, image.height, 0.0f);
    GrayImage result(image.width, image.height, 0.0f);

    for (int y = 0; y < image.height; ++y)
        for (int x = r; x < image.width - r; ++x) {
            float best = -1e30f;
            for (int k = -r; k <= r; ++k) best = std::max(best, image.at(x + k, y));
            horizontal.at(x, y) = best;
        }
    for (int y = r; y < image.height - r; ++y)
        for (int x = r; x < image.width - r; ++x) {
            float best = -1e30f;
            for (int k = -r; k <= r; ++k) best = std::max(best, horizontal.at(x, y + k));
            result.at(x, y) = best;
        }
    return result;
}

GrayImage boxStd(const GrayImage& image, int r) {
    GrayImage mean = boxMean(image, r);
    GrayImage squared(image.width, image.height, 0.0f);
    for (std::size_t k = 0; k < image.data.size(); ++k)
        squared.data[k] = image.data[k] * image.data[k];
    GrayImage meanSquared = boxMean(squared, r);

    GrayImage result(image.width, image.height, 0.0f);
    for (std::size_t k = 0; k < image.data.size(); ++k) {
        const float variance = meanSquared.data[k] - mean.data[k] * mean.data[k];
        result.data[k] = std::sqrt(std::max(0.0f, variance));
    }

    return result;
}

}  // namespace h3
