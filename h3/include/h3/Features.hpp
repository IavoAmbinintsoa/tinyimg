#pragma once

#include <string>
#include <vector>

#include "h3/CoreOperators.hpp"
#include "h3/Filters.hpp"
#include "h3/Types.hpp"

namespace h3 {

enum class Operator {
    Sobel,
    Tropical,
};

struct FeatureConfig {
    Operator op = Operator::Sobel;
    // Support de Sobel : 3 (coeur TinyIMG) ou 7 (variante experimentale H3).
    // Sans effet pour l'operateur tropical, dont le support est deduit des poids.
    int support = 3;
    std::vector<double> sigmas = {1.0, 2.0, 4.0};
    // Configuration de reference du programme principal TinyIMG : plat 3x3.
    // Les variantes flat7 et weighted7 restent des experiences H3.
    TropicalWeights tropicalWeights = flat3x3Weights();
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
    int operatorRadius() const { return operatorRadius_; }
    const FeatureConfig& config() const { return config_; }
    const std::vector<std::string>& names() const { return names_; }

    // Temps cumule passe dans l'operateur de gradient (hors flou et
    // statistiques), pour separer le cout de l'operateur du cout de bout en bout.
    double operatorSeconds() const { return operatorSeconds_; }
    void resetOperatorSeconds() const { operatorSeconds_ = 0.0; }

    FeatureMaps compute(const GrayImage& gray) const;

    // Copie le vecteur de caracteristiques du pixel (x, y) dans `out`.
    static void gather(const FeatureMaps& maps, int x, int y, float* out);

private:
    FeatureConfig config_;
    int nFeatures_ = 0;
    int margin_ = 0;
    int operatorRadius_ = 1;
    std::vector<std::string> names_;
    mutable double operatorSeconds_ = 0.0;
};

const char* operatorName(Operator op);

}  // namespace h3
