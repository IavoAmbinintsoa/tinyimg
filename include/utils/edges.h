/**
 * The complete edge pipeline, identical for both methods :
 *
 *   smoothing (gauss sigma) ──► gradient operator ──► thinning (NMS) ──► threshold
 *                               Sobel  OR  Tropical
 *
 * Only the gradient operator changes. The thinning uses the gradient
 * direction of Sobel for both methods (the tropical gradient has no direction),
 * so the comparison is about the strength of the edge only.
 */
#pragma once

#include <algorithm>
#include <cmath>
#include "image.h"
#include "gaussian.h"
#include "../method/sobel.h"
#include "../method/tropical.h"

struct EdgeParams {
    bool tropical;          // false = Sobel, true = tropical gradient
    double sigma;           // gaussian smoothing
    double threshold;       // relative threshold in [0, 1] (fraction of the max)
    TropicalWeights u;      // only used when tropical = true
};

/**
 * Non-maximum suppression : keep a pixel only if it is larger than its two
 * neighbours along the gradient direction (4 directions : 0, 45, 90, 135 deg).
 */
inline FloatImage thin(const FloatImage& magnitude, const FloatImage& angle)
{
    FloatImage result(magnitude.getWidth(), magnitude.getHeight());
    for (int y = 1; y < magnitude.getHeight() - 1; y++) {
        for (int x = 1; x < magnitude.getWidth() - 1; x++) {
            double a = angle.at(x, y) * 180.0 / M_PI;
            if (a < 0) a += 180.0;
            int dx = 1, dy = 0;                          // ~0 deg
            if (a >= 22.5 && a < 67.5)        { dx = 1;  dy = 1; }
            else if (a >= 67.5 && a < 112.5)  { dx = 0;  dy = 1; }
            else if (a >= 112.5 && a < 157.5) { dx = -1; dy = 1; }
            const double m = magnitude.at(x, y);
            if (m >= magnitude.at(x + dx, y + dy) && m >= magnitude.at(x - dx, y - dy))
                result.at(x, y) = m;
        }
    }
    return result;
}

// Steps 1 to 3 : smoothing, operator, thinning (everything except the threshold)
inline FloatImage edgeStrength(const GrayImage& gray, const EdgeParams& p)
{
    const FloatImage smooth = gaussianBlur(gray, p.sigma);
    const FloatImage magnitude = p.tropical ? Tropical::gradient(smooth, p.u)
                                            : Sobel::magnitude(smooth);
    return thin(magnitude, Sobel::direction(smooth));
}

// Step 4 : edge (255) if strength >= threshold * max, otherwise 0
inline GrayImage applyThreshold(const FloatImage& strength, double threshold)
{
    double maxValue = 0.0;
    for (int y = 0; y < strength.getHeight(); y++)
        for (int x = 0; x < strength.getWidth(); x++)
            maxValue = std::max(maxValue, strength.at(x, y));

    GrayImage edges(strength.getWidth(), strength.getHeight());
    for (int y = 0; y < strength.getHeight(); y++)
        for (int x = 0; x < strength.getWidth(); x++)
            edges.at(x, y).value = (maxValue > 0 && strength.at(x, y) >= threshold * maxValue) ? 255 : 0;
    return edges;
}

inline GrayImage detectEdges(const GrayImage& gray, const EdgeParams& p)
{
    return applyThreshold(edgeStrength(gray, p), p.threshold);
}
