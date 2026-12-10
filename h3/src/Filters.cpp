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

void sobelComponents(const GrayImage& image, int radius, GrayImage& gx, GrayImage& gy) {
    const int r = std::max(1, radius);
    const std::vector<float> smoothing = sobelSmoothing(r);
    const std::vector<float> derivative = sobelDerivative(r);

    // gx = derivee horizontale puis lissage vertical ; gy = l'inverse.
    const GrayImage dx = convolve1D(image, derivative, true);
    gx = convolve1D(dx, smoothing, false);
    const GrayImage dy = convolve1D(image, derivative, false);
    gy = convolve1D(dy, smoothing, true);
}

GrayImage sobelMagnitude(const GrayImage& image, int radius) {
    GrayImage gx, gy;
    sobelComponents(image, radius, gx, gy);
    GrayImage result(image.width, image.height, 0.0f);
    for (std::size_t k = 0; k < result.data.size(); ++k)
        result.data[k] = std::sqrt(gx.data[k] * gx.data[k] + gy.data[k] * gy.data[k]);
    return result;
}

GrayImage tropicalGradient(const GrayImage& image, const TropicalWeights& u) {
    // Le noyau tropical est separable : b(dx,dy) = u(|dx|) + u(|dy|), donc
    // delta et epsilon se calculent par deux passes 1-D (max puis max, min
    // puis min). Meme resultat que la boucle 2-D, cout O(r) au lieu de O(r^2).
    constexpr double off = -1e9;
    int r = 3;
    while (r > 0 && u[static_cast<std::size_t>(r)] <= off) --r;

    auto pass1D = [&](const GrayImage& source, bool horizontal, bool dilation) {
        GrayImage result(source.width, source.height, 0.0f);
        const float init = dilation ? -1e30f : 1e30f;
        if (horizontal) {
            for (int y = 0; y < source.height; ++y) {
                for (int x = r; x < source.width - r; ++x) {
                    float best = init;
                    for (int k = -r; k <= r; ++k) {
                        const double b = u[static_cast<std::size_t>(std::abs(k))];
                        if (b <= off) continue;
                        const float v = source.at(x + k, y);
                        const float candidate = dilation
                            ? static_cast<float>(v + b) : static_cast<float>(v - b);
                        best = dilation ? std::max(best, candidate)
                                        : std::min(best, candidate);
                    }
                    result.at(x, y) = best;
                }
            }
        } else {
            for (int y = r; y < source.height - r; ++y) {
                for (int x = r; x < source.width - r; ++x) {
                    float best = init;
                    for (int k = -r; k <= r; ++k) {
                        const double b = u[static_cast<std::size_t>(std::abs(k))];
                        if (b <= off) continue;
                        const float v = source.at(x, y + k);
                        const float candidate = dilation
                            ? static_cast<float>(v + b) : static_cast<float>(v - b);
                        best = dilation ? std::max(best, candidate)
                                        : std::min(best, candidate);
                    }
                    result.at(x, y) = best;
                }
            }
        }
        return result;
    };

    const GrayImage dilation = pass1D(pass1D(image, true, true), false, true);
    const GrayImage erosion = pass1D(pass1D(image, true, false), false, false);

    GrayImage result(image.width, image.height, 0.0f);
    for (int y = r; y < image.height - r; ++y)
        for (int x = r; x < image.width - r; ++x)
            result.at(x, y) = dilation.at(x, y) - erosion.at(x, y);
    return result;
}

TropicalWeights flat3x3Weights() {
    return {0.0, 0.0, -1e9, -1e9};
}

TropicalWeights flat7x7Weights() {
    return {0.0, 0.0, 0.0, 0.0};
}

TropicalWeights weighted7x7Weights() {
    // Variante ponderee historique du pilote. Elle n'est pas l'operateur
    // principal du papier : ses poids seront recalibres dans l'artefact.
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
