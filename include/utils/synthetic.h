/**
 * Synthetic images with a known ground truth (H1, no external dataset).
 *
 * One image = a background + 4 shapes (disks and rotated rectangles),
 * each with its own gray level, a light illumination ramp, a small blur
 * (sigma 0.8, like a camera) and gaussian noise of random level in [4, 24].
 * Ground truth = pixels where the shape label changes (right or bottom neighbour).
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>
#include "image.h"
#include "gaussian.h"

struct Sample {
    GrayImage image;
    GrayImage truth;
    double noise;
};

inline Sample makeSample(unsigned seed, int size = 128)
{
    std::mt19937 rng(seed);
    auto uniform = [&](double a, double b) { return std::uniform_real_distribution<double>(a, b)(rng); };

    // 1. Label map : 0 = background, k = shape k (later shapes are on top)
    std::vector<int> label(size * size, 0);
    std::vector<double> level { uniform(30, 225) };
    for (int k = 1; k <= 4; k++) {
        double l;
        do { l = uniform(20, 235); } while (std::fabs(l - level[0]) < 30);
        level.push_back(l);

        const double cx = uniform(0.2, 0.8) * size, cy = uniform(0.2, 0.8) * size;
        const double a = uniform(0.08, 0.25) * size, b = uniform(0.08, 0.25) * size;
        const double angle = uniform(0, M_PI);
        const bool disk = uniform(0, 1) < 0.5;
        for (int y = 0; y < size; y++) {
            for (int x = 0; x < size; x++) {
                const double u = (x - cx) * std::cos(angle) + (y - cy) * std::sin(angle);
                const double v = -(x - cx) * std::sin(angle) + (y - cy) * std::cos(angle);
                const bool inside = disk ? (u * u + v * v <= a * a)
                                         : (std::fabs(u) <= a && std::fabs(v) <= b);
                if (inside) label[y * size + x] = k;
            }
        }
    }

    // 2. Intensity = level + illumination ramp, then blur, then noise
    const double rampX = uniform(-0.2, 0.2), rampY = uniform(-0.2, 0.2);
    FloatImage clean(size, size);
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++)
            clean.at(x, y) = level[label[y * size + x]] + rampX * x + rampY * y;
    const FloatImage blurred = gaussianBlur(clean, 0.8);

    Sample s { GrayImage(size, size), GrayImage(size, size), uniform(4, 24) };
    std::normal_distribution<double> noise(0.0, s.noise);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            // blurred is 0 on its 3 pixel border : keep the clean value there
            const bool border = x < 3 || y < 3 || x >= size - 3 || y >= size - 3;
            const double v = (border ? clean.at(x, y) : blurred.at(x, y)) + noise(rng);
            s.image.at(x, y).value = static_cast<uint8_t>(std::clamp(v + 0.5, 0.0, 255.0));

            const int l = label[y * size + x];
            const bool edge = (x + 1 < size && label[y * size + x + 1] != l) ||
                              (y + 1 < size && label[(y + 1) * size + x] != l);
            s.truth.at(x, y).value = edge ? 255 : 0;
        }
    }
    return s;
}
