#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "h3/Features.hpp"
#include "h3/Types.hpp"

namespace h3 {

struct BsrItem {
    std::string imagePath;
    std::string groundTruthPath;
};

// Liste triee des images et annnotations d'un split BSDS500
// (`train`, `val`, `test`).
std::vector<BsrItem> listBsrSplit(const std::string& bsrDataRoot, const std::string& split);

struct SampleSet {
    int nFeatures = 0;
    std::vector<float> X;          // n x nFeatures
    std::vector<std::uint8_t> y;   // 0/1
    std::vector<int> imageIndex;   // image d'origine de chaque ligne
    std::vector<int> offsets;      // offsets[i] = premiere ligne de l'image i
    // Temps cumule dans l'operateur de gradient pendant la construction.
    double operatorSeconds = 0.0;

    int size() const { return static_cast<int>(y.size()); }
    int nImages() const { return static_cast<int>(offsets.size()) - 1; }
    const float* row(int i) const { return X.data() + static_cast<std::size_t>(i) * nFeatures; }
};

// Construit un echantillon equilibre (positifs/negatifs) a partir d'images
// BSDS500. Les coordonnees tirees ne dependent pas de l'operateur : les deux
// modeles voient donc exactement les memes pixels a graine egale.
SampleSet buildSampleSet(const std::vector<BsrItem>& items,
                         const FeatureExtractor& extractor,
                         int positivesPerImage,
                         int negativesPerImage,
                         int minVotes,
                         int negativeMargin,
                         std::uint32_t seed,
                         bool verbose = false);

// Tire un sous-echantillon equilibre par image dans un pool deja construit.
// Les caracteristiques ne sont pas recalculees : c'est ce qui permet de faire
// varier la graine d'entrainement sans repayer l'extraction.
SampleSet subsamplePerImage(const SampleSet& pool,
                            int positivesPerImage,
                            int negativesPerImage,
                            std::uint32_t seed);

}  // namespace h3
