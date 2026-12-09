#pragma once

#include <string>
#include <vector>

#include "h3/Filters.hpp"
#include "h3/Types.hpp"

namespace h3 {

enum class Operator {
    Sobel,
    Tropical,
};

struct FeatureConfig {
    Operator op = Operator::Sobel;
    std::vector<double> sigmas = {1.0, 2.0, 4.0};
    TropicalWeights tropicalWeights = weighted7x7Weights();
};

struct FeatureMaps {
    int width = 0;
    int height = 0;
    int nFeatures = 0;
    // Layout : data[f * width * height + y * width + x]
    std::vector<float> data;

    float at(int feature, int x, int y) const {
        return data[static_cast<std::size_t>(feature) * width * height
                    + static_cast<std::size_t>(y) * width + x];
    }
    float& at(int feature, int x, int y) {
        return data[static_cast<std::size_t>(feature) * width * height
                    + static_cast<std::size_t>(y) * width + x];
    }
};

class FeatureExtractor {
public:
    explicit FeatureExtractor(FeatureConfig config);

    int nFeatures() const { return nFeatures_; }
    int margin() const { return margin_; }
    const FeatureConfig& config() const { return config_; }
    const std::vector<std::string>& names() const { return names_; }

    FeatureMaps compute(const GrayImage& gray) const;

    // Copie le vecteur de caracteristiques du pixel (x, y) dans `out`.
    static void gather(const FeatureMaps& maps, int x, int y, float* out);

private:
    FeatureConfig config_;
    int nFeatures_ = 0;
    int margin_ = 0;
    std::vector<std::string> names_;
};

const char* operatorName(Operator op);

}  // namespace h3
