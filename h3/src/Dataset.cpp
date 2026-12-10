#include "h3/Dataset.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>

#include "h3/Filters.hpp"
#include "h3/Jpeg.hpp"
#include "h3/MatGroundTruth.hpp"

namespace h3 {
namespace fs = std::filesystem;

std::vector<BsrItem> listBsrSplit(const std::string& bsrDataRoot, const std::string& split) {
    const fs::path imagesDir = fs::path(bsrDataRoot) / "images" / split;
    const fs::path gtDir = fs::path(bsrDataRoot) / "groundTruth" / split;
    if (!fs::exists(imagesDir) || !fs::exists(gtDir))
        throw std::runtime_error("Missing BSDS500 split directories: " + imagesDir.string());

    std::vector<std::string> stems;
    for (const auto& entry : fs::directory_iterator(imagesDir)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().extension() != ".jpg") continue;
        stems.push_back(entry.path().stem().string());
    }
    std::sort(stems.begin(), stems.end());

    std::vector<BsrItem> items;
    items.reserve(stems.size());
    for (const std::string& stem : stems) {
        const fs::path image = imagesDir / (stem + ".jpg");
        const fs::path gt = gtDir / (stem + ".mat");
        if (!fs::exists(image) || !fs::exists(gt)) continue;
        items.push_back({image.string(), gt.string()});
    }
    if (items.empty())
        throw std::runtime_error("No BSDS500 items found in " + imagesDir.string());
    return items;
}

SampleSet subsamplePerImage(const SampleSet& pool,
                            int positivesPerImage,
                            int negativesPerImage,
                            std::uint32_t seed) {
    SampleSet out;
    out.nFeatures = pool.nFeatures;
    out.offsets.push_back(0);

    std::vector<int> positives;
    std::vector<int> negatives;
    std::vector<int> chosen;
    for (int image = 0; image < pool.nImages(); ++image) {
        positives.clear();
        negatives.clear();
        const int begin = pool.offsets[static_cast<std::size_t>(image)];
        const int end = pool.offsets[static_cast<std::size_t>(image + 1)];
        for (int i = begin; i < end; ++i)
            (pool.y[static_cast<std::size_t>(i)] ? positives : negatives).push_back(i);

        std::mt19937 rng(seed + static_cast<std::uint32_t>(image) * 1000003u);
        std::shuffle(positives.begin(), positives.end(), rng);
        std::shuffle(negatives.begin(), negatives.end(), rng);
        if (static_cast<int>(positives.size()) > positivesPerImage)
            positives.resize(static_cast<std::size_t>(positivesPerImage));
        if (static_cast<int>(negatives.size()) > negativesPerImage)
            negatives.resize(static_cast<std::size_t>(negativesPerImage));

        chosen.clear();
        chosen.insert(chosen.end(), positives.begin(), positives.end());
        chosen.insert(chosen.end(), negatives.begin(), negatives.end());
        std::shuffle(chosen.begin(), chosen.end(), rng);

        for (int index : chosen) {
            const float* row = pool.row(index);
            out.X.insert(out.X.end(), row, row + pool.nFeatures);
            out.y.push_back(pool.y[static_cast<std::size_t>(index)]);
            out.imageIndex.push_back(image);
        }
        out.offsets.push_back(out.size());
    }
    return out;
}

SampleSet buildSampleSet(const std::vector<BsrItem>& items,
                         const FeatureExtractor& extractor,
                         int positivesPerImage,
                         int negativesPerImage,
                         int minVotes,
                         int negativeMargin,
                         std::uint32_t seed,
                         bool verbose) {
    SampleSet set;
    set.nFeatures = extractor.nFeatures();
    set.offsets.push_back(0);
    extractor.resetOperatorSeconds();

    const int margin = extractor.margin();
    std::vector<std::uint8_t> posFlags;
    std::vector<std::uint8_t> negFlags;
    std::vector<float> row(static_cast<std::size_t>(set.nFeatures));

    for (std::size_t imageIndex = 0; imageIndex < items.size(); ++imageIndex) {
        const BsrItem& item = items[imageIndex];
        const RGBImage rgb = readJpeg(item.imagePath);
        const GrayImage gray = toGrayscale(rgb);
        const GroundTruth truth = readBsdsGroundTruth(item.groundTruthPath);

        if (gray.width != truth.width || gray.height != truth.height)
            throw std::runtime_error("Image/GT size mismatch: " + item.imagePath);

        posFlags.assign(static_cast<std::size_t>(gray.width) * gray.height, 0);
        negFlags.assign(static_cast<std::size_t>(gray.width) * gray.height, 0);

        GrayImage nearUnion(gray.width, gray.height, 0.0f);
        for (std::size_t k = 0; k < truth.votes.size(); ++k)
            nearUnion.data[k] = truth.votes[k] > 0 ? 1.0f : 0.0f;
        nearUnion = boxMax(nearUnion, negativeMargin);

        for (int y = margin; y < gray.height - margin; ++y) {
            for (int x = margin; x < gray.width - margin; ++x) {
                const std::size_t k = static_cast<std::size_t>(y) * gray.width + x;
                if (truth.votes[k] >= minVotes)
                    posFlags[k] = 1;
                else if (nearUnion.data[k] == 0.0f)
                    negFlags[k] = 1;
            }
        }

        std::vector<int> positives;
        std::vector<int> negatives;
        positives.reserve(1024);
        negatives.reserve(4096);
        for (int y = margin; y < gray.height - margin; ++y) {
            for (int x = margin; x < gray.width - margin; ++x) {
                const std::size_t k = static_cast<std::size_t>(y) * gray.width + x;
                if (posFlags[k]) positives.push_back(static_cast<int>(k));
                if (negFlags[k]) negatives.push_back(static_cast<int>(k));
            }
        }

        std::mt19937 rng(seed + static_cast<std::uint32_t>(imageIndex) * 1000003u);
        std::shuffle(positives.begin(), positives.end(), rng);
        std::shuffle(negatives.begin(), negatives.end(), rng);
        if (static_cast<int>(positives.size()) > positivesPerImage)
            positives.resize(static_cast<std::size_t>(positivesPerImage));
        if (static_cast<int>(negatives.size()) > negativesPerImage)
            negatives.resize(static_cast<std::size_t>(negativesPerImage));

        const FeatureMaps maps = extractor.compute(gray);
        for (int label = 0; label <= 1; ++label) {
            const std::vector<int>& points = label ? positives : negatives;
            for (int k : points) {
                const int x = k % gray.width;
                const int y = k / gray.width;
                FeatureExtractor::gather(maps, x, y, row.data());
                bool finite = true;
                for (float v : row)
                    if (!std::isfinite(v)) { finite = false; break; }
                if (!finite) continue;
                set.X.insert(set.X.end(), row.begin(), row.end());
                set.y.push_back(static_cast<std::uint8_t>(label));
                set.imageIndex.push_back(static_cast<int>(imageIndex));
            }
        }
        set.offsets.push_back(set.size());

        if (verbose) {
            std::cout << "  [" << (imageIndex + 1) << "/" << items.size() << "] "
                      << fs::path(item.imagePath).filename().string()
                      << " pos=" << positives.size() << " neg=" << negatives.size()
                      << " total=" << set.size() << "\n";
        }
    }
    set.operatorSeconds = extractor.operatorSeconds();
    return set;
}

}  // namespace h3
