#include "h3/Features.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <sstream>
#include <stdexcept>

namespace h3 {

const char* operatorName(Operator op) {
    return op == Operator::Sobel ? "Sobel" : "Tropical";
}

FeatureExtractor::FeatureExtractor(FeatureConfig config) : config_(std::move(config)) {
    if (config_.op == Operator::Sobel && config_.support != 3 && config_.support != 7)
        throw std::invalid_argument("Sobel support must be 3 or 7");

    int maxRadius = 0;
    for (double sigma : config_.sigmas)
        maxRadius = std::max(maxRadius, static_cast<int>(std::ceil(3.0 * sigma)));

    if (config_.op == Operator::Sobel) {
        operatorRadius_ = std::max(1, config_.support / 2);
    } else {
        operatorRadius_ = 0;
        for (int i = 0; i < 4; ++i)
            if (config_.tropicalWeights[static_cast<std::size_t>(i)] > -1e8)
                operatorRadius_ = i;
    }

    // Marge commune aux deux operateurs : rayon du flou + support maximal
    // (7x7, rayon 3) + statistiques 7x7 (rayon 3). Elle ne depend pas de
    // l'operateur evalue, ce qui garde la zone d'evaluation identique.
    margin_ = maxRadius + 3 + 3;
    nFeatures_ = static_cast<int>(config_.sigmas.size()) * 6 + 3;

    std::ostringstream oss;
    for (std::size_t s = 0; s < config_.sigmas.size(); ++s) {
        const std::string prefix = "s" + std::to_string(s) + "_";
        names_.push_back(prefix + "g");
        names_.push_back(prefix + "mean3");
        names_.push_back(prefix + "max3");
        names_.push_back(prefix + "mean7");
        names_.push_back(prefix + "max7");
        names_.push_back(prefix + "std7");
    }
    names_.push_back("gray");
    names_.push_back("gray_mean7");
    names_.push_back("gray_std7");
}

FeatureMaps FeatureExtractor::compute(const GrayImage& gray) const {
    FeatureMaps maps;
    maps.width = gray.width;
    maps.height = gray.height;
    maps.nFeatures = nFeatures_;
    maps.data.assign(static_cast<std::size_t>(nFeatures_) * gray.width * gray.height, 0.0f);

    int f = 0;
    for (double sigma : config_.sigmas) {
        const GrayImage smooth = gaussianBlur(gray, sigma);
        const auto operatorStart = std::chrono::steady_clock::now();
        const GrayImage gradient = config_.op == Operator::Sobel
            ? (config_.support == 3 ? coreSobelMagnitude(smooth)
                                    : sobelMagnitude7Experimental(smooth))
            : coreTropicalGradient(smooth, config_.tropicalWeights);
        operatorSeconds_ += std::chrono::duration<double>(
            std::chrono::steady_clock::now() - operatorStart).count();
        const GrayImage mean3 = boxMean(gradient, 1);
        const GrayImage max3 = boxMax(gradient, 1);
        const GrayImage mean7 = boxMean(gradient, 3);
        const GrayImage max7 = boxMax(gradient, 3);
        const GrayImage std7 = boxStd(gradient, 3);

        for (int y = 0; y < gray.height; ++y) {
            for (int x = 0; x < gray.width; ++x) {
                maps.at(f + 0, x, y) = gradient.at(x, y);
                maps.at(f + 1, x, y) = mean3.at(x, y);
                maps.at(f + 2, x, y) = max3.at(x, y);
                maps.at(f + 3, x, y) = mean7.at(x, y);
                maps.at(f + 4, x, y) = max7.at(x, y);
                maps.at(f + 5, x, y) = std7.at(x, y);
            }
        }
        f += 6;
    }

    const GrayImage mean7 = boxMean(gray, 3);
    const GrayImage std7 = boxStd(gray, 3);
    for (int y = 0; y < gray.height; ++y) {
        for (int x = 0; x < gray.width; ++x) {
            maps.at(f + 0, x, y) = gray.at(x, y);
            maps.at(f + 1, x, y) = mean7.at(x, y);
            maps.at(f + 2, x, y) = std7.at(x, y);
        }
    }
    return maps;
}

void FeatureExtractor::gather(const FeatureMaps& maps, int x, int y, float* out) {
    const std::size_t plane = static_cast<std::size_t>(maps.width) * maps.height;
    const std::size_t offset = static_cast<std::size_t>(y) * maps.width + x;
    for (int f = 0; f < maps.nFeatures; ++f)
        out[f] = maps.data[static_cast<std::size_t>(f) * plane + offset];
}

}  // namespace h3
