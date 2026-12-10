#include "h3/MatGroundTruth.hpp"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

#include <matio.h>

namespace h3 {

GroundTruth readBsdsGroundTruth(const std::string& path) {
    mat_t* mat = Mat_Open(path.c_str(), MAT_ACC_RDONLY);
    if (!mat)
        throw std::runtime_error("Cannot open MAT file: " + path);

    matvar_t* cell = Mat_VarRead(mat, "groundTruth");
    if (!cell || cell->class_type != MAT_C_CELL || cell->dims[0] != 1) {
        if (cell) Mat_VarFree(cell);
        Mat_Close(mat);
        throw std::runtime_error("Unexpected groundTruth cell in: " + path);
    }

    GroundTruth truth;
    const std::size_t nAnnotations = cell->dims[1];
    for (std::size_t i = 0; i < nAnnotations; ++i) {
        matvar_t* entry = Mat_VarGetCell(cell, i);
        if (!entry || entry->class_type != MAT_C_STRUCT)
            continue;
        matvar_t* boundaries = Mat_VarGetStructFieldByName(entry, "Boundaries", 0);
        if (!boundaries || boundaries->class_type != MAT_C_UINT8 || boundaries->dims[0] == 0)
            continue;

        const int h = static_cast<int>(boundaries->dims[0]);
        const int w = static_cast<int>(boundaries->dims[1]);
        if (truth.votes.empty()) {
            truth.width = w;
            truth.height = h;
            truth.votes.assign(static_cast<std::size_t>(w) * h, 0);
        }
        if (h != truth.height || w != truth.width)
            continue;  // annotation de taille inattendue : ignoree

        // MATLAB stocke les matrices en column-major : data[x * h + y].
        const auto* data = static_cast<const std::uint8_t*>(boundaries->data);
        BoundaryMap annotation(w, h, 0);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                if (data[static_cast<std::size_t>(x) * h + y]) {
                    ++truth.votes[static_cast<std::size_t>(y) * w + x];
                    annotation.at(x, y) = 1;
                }
            }
        }
        truth.annotations.push_back(std::move(annotation));
        ++truth.nAnnotations;
    }

    Mat_VarFree(cell);
    Mat_Close(mat);
    if (truth.votes.empty())
        throw std::runtime_error("No Boundaries annotation in: " + path);
    return truth;
}

BoundaryMap thresholdVotes(const GroundTruth& truth, int minVotes) {
    BoundaryMap map(truth.width, truth.height);
    for (std::size_t k = 0; k < truth.votes.size(); ++k)
        map.data[k] = truth.votes[k] >= minVotes ? 1 : 0;
    return map;
}

BoundaryMap unionOfVotes(const GroundTruth& truth) {
    BoundaryMap map(truth.width, truth.height);
    for (std::size_t k = 0; k < truth.votes.size(); ++k)
        map.data[k] = truth.votes[k] > 0 ? 1 : 0;
    return map;
}

}  // namespace h3
