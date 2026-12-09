#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "h3/Types.hpp"

namespace h3 {

// Lecteur du fichier `nyu_depth_v2_labeled.mat` (MATLAB 7.3 / HDF5).
// Les dimensions HDF5 sont [N, C, W, H] pour les images et [N, W, H]
// pour les profondeurs et les labels ; les accesseurs renvoient des
// tableaux dans l'ordre image H x W.
class NyuReader {
public:
    explicit NyuReader(const std::string& path);
    ~NyuReader();

    NyuReader(const NyuReader&) = delete;
    NyuReader& operator=(const NyuReader&) = delete;

    int count() const { return static_cast<int>(count_); }
    int width() const { return static_cast<int>(width_); }
    int height() const { return static_cast<int>(height_); }

    RGBImage readImage(int index) const;
    std::vector<std::uint16_t> readLabels(int index) const;
    std::vector<float> readDepth(int index) const;

private:
    long long file_ = -1;
    long long images_ = -1;
    long long depths_ = -1;
    long long labels_ = -1;
    unsigned long long count_ = 0;
    unsigned long long width_ = 0;
    unsigned long long height_ = 0;
};

}  // namespace h3
