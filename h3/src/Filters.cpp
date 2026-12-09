#include "h3/Filters.hpp"

#include <algorithm>
#include <cmath>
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

GrayImage sobelMagnitude(const GrayImage& image) {
    GrayImage result(image.width, image.height, 0.0f);
    for (int y = 1; y < image.height - 1; ++y) {
        for (int x = 1; x < image.width - 1; ++x) {
            const float gx =
                -image.at(x - 1, y - 1) + image.at(x + 1, y - 1)
                - 2.0f * image.at(x - 1, y) + 2.0f * image.at(x + 1, y)
                - image.at(x - 1, y + 1) + image.at(x + 1, y + 1);
            const float gy =
                -image.at(x - 1, y - 1) - 2.0f * image.at(x, y - 1) - image.at(x + 1, y - 1)
                + image.at(x - 1, y + 1) + 2.0f * image.at(x, y + 1) + image.at(x + 1, y + 1);
            result.at(x, y) = std::sqrt(gx * gx + gy * gy) / 8.0f;
        }
    }
    return result;
}

GrayImage tropicalGradient(const GrayImage& image, const TropicalWeights& u) {
    GrayImage result(image.width, image.height, 0.0f);
    constexpr int r = 3;
    constexpr double off = -1e9;
    for (int y = r; y < image.height - r; ++y) {
        for (int x = r; x < image.width - r; ++x) {
            float dilation = -1e18f;
            float erosion = 1e18f;
            for (int dy = -r; dy <= r; ++dy) {
                for (int dx = -r; dx <= r; ++dx) {
                    const double b = u[static_cast<std::size_t>(std::abs(dx))]
                                   + u[static_cast<std::size_t>(std::abs(dy))];
                    if (b <= off) continue;
                    const float v = image.at(x + dx, y + dy);
                    dilation = std::max(dilation, static_cast<float>(v + b));
                    erosion = std::min(erosion, static_cast<float>(v - b));
                }
            }
            result.at(x, y) = dilation - erosion;
        }
    }
    return result;
}

TropicalWeights flat3x3Weights() {
    return {0.0, 0.0, -1e9, -1e9};
}

TropicalWeights flat7x7Weights() {
    return {0.0, 0.0, 0.0, 0.0};
}

TropicalWeights weighted7x7Weights() {
    // Poids regles dans H1 sur les images synthetiques (tau = 4,3 px).
    return {0.0, -4.0, -1.5, -13.5};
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
