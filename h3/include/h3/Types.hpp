/**
 * H3 : impact de l'operateur de contours sur l'apprentissage.
 *
 * Types de base partages par l'experience. Le projet H3 est volontairement
 * autonome : il ne depend pas de l'architecture de `src/` afin de pouvoir
 * compiler et reproduire l'experience sans modifier le reste du depot.
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace h3 {

struct RGBImage {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> data;  // RGB, ligne par ligne

    RGBImage() = default;
    RGBImage(int w, int h) : width(w), height(h),
        data(static_cast<std::size_t>(w) * h * 3, 0) {}

    bool empty() const { return width <= 0 || height <= 0 || data.empty(); }
    std::uint8_t* pixel(int x, int y) { return &data[(static_cast<std::size_t>(y) * width + x) * 3]; }
    const std::uint8_t* pixel(int x, int y) const { return &data[(static_cast<std::size_t>(y) * width + x) * 3]; }
};

struct GrayImage {
    int width = 0;
    int height = 0;
    std::vector<float> data;  // une valeur par pixel

    GrayImage() = default;
    GrayImage(int w, int h, float value = 0.0f) : width(w), height(h),
        data(static_cast<std::size_t>(w) * h, value) {}

    bool empty() const { return width <= 0 || height <= 0 || data.empty(); }
    std::size_t size() const { return data.size(); }

    float& at(int x, int y) { return data[static_cast<std::size_t>(y) * width + x]; }
    float at(int x, int y) const { return data[static_cast<std::size_t>(y) * width + x]; }

    bool inside(int x, int y) const {
        return x >= 0 && y >= 0 && x < width && y < height;
    }
};

struct BoundaryMap {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> data;  // 0 ou 1

    BoundaryMap() = default;
    BoundaryMap(int w, int h, std::uint8_t value = 0) : width(w), height(h),
        data(static_cast<std::size_t>(w) * h, value) {}

    bool empty() const { return width <= 0 || height <= 0 || data.empty(); }
    std::uint8_t& at(int x, int y) { return data[static_cast<std::size_t>(y) * width + x]; }
    std::uint8_t at(int x, int y) const { return data[static_cast<std::size_t>(y) * width + x]; }
};

struct GroundTruth {
    int width = 0;
    int height = 0;
    // Nombre d'annotateurs ayant marque le pixel comme contour. Le nombre
    // d'annotations varie d'une image BSDS500 a l'autre (il n'est pas fixe a 6).
    std::vector<std::uint8_t> votes;
    // Une carte binaire par annotation humaine, dans l'ordre du fichier MAT.
    // Elle sert a l'evaluation officielle BSDS (appariement annotation par
    // annotation), tandis que `votes` sert a l'echantillonnage d'entrainement.
    std::vector<BoundaryMap> annotations;
    int nAnnotations = 0;

    bool empty() const { return width <= 0 || height <= 0 || votes.empty(); }
    std::uint8_t& at(int x, int y) { return votes[static_cast<std::size_t>(y) * width + x]; }
    std::uint8_t at(int x, int y) const { return votes[static_cast<std::size_t>(y) * width + x]; }
};

struct Score {
    double precision = 0.0;
    double recall = 0.0;
    double f = 0.0;
};

inline float clamp01(float v) {
    return std::max(0.0f, std::min(1.0f, v));
}

inline int clampInt(int v, int lo, int hi) {
    return std::max(lo, std::min(hi, v));
}

}  // namespace h3
