/**
 * Precision of an edge map (H1).
 *
 *   P = part of the detected pixels at distance <= tau of an annotated pixel
 *   R = part of the annotated pixels at distance <= tau of a detected pixel
 *   F = 2PR / (P + R),   error = 1 - F
 *
 * "Many-to-one" matching (simpler than the official BSDS matching).
 * Edge maps are gray images : 255 = edge, 0 = background.
 * Pixels closer than `margin` to the border are ignored (the filters leave a 0 border).
 */
#pragma once

#include <cmath>
#include "image.h"

struct Score {
    double precision;
    double recall;
    double f;
};

// Is there an edge pixel of `map` in the disk of radius tau around (x, y) ?
inline bool hasEdgeNear(const GrayImage& map, int x, int y, double tau)
{
    const int r = static_cast<int>(tau);
    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            const int nx = x + dx, ny = y + dy;
            if (dx * dx + dy * dy > tau * tau) continue;
            if (nx < 0 || ny < 0 || nx >= map.getWidth() || ny >= map.getHeight()) continue;
            if (map.at(nx, ny).value) return true;
        }
    }
    return false;
}

inline Score fmeasure(const GrayImage& detected, const GrayImage& truth, double tau, int margin)
{
    int nDetected = 0, nGoodDetected = 0, nTruth = 0, nFoundTruth = 0;
    for (int y = margin; y < truth.getHeight() - margin; y++) {
        for (int x = margin; x < truth.getWidth() - margin; x++) {
            if (detected.at(x, y).value) {
                nDetected++;
                if (hasEdgeNear(truth, x, y, tau)) nGoodDetected++;
            }
            if (truth.at(x, y).value) {
                nTruth++;
                if (hasEdgeNear(detected, x, y, tau)) nFoundTruth++;
            }
        }
    }
    const double P = nDetected ? double(nGoodDetected) / nDetected : 0.0;
    const double R = nTruth ? double(nFoundTruth) / nTruth : 0.0;
    const double F = (P + R > 0) ? 2 * P * R / (P + R) : 0.0;
    return { P, R, F };
}
