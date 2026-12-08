/**
 * This gonna store all the type we used
 */
#pragma once

#include <cstdint>

/**
 * We define a pixel as a 3 number RGB (Red, Green,Blue)
 */
struct Pixel {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

/**
 * We define a grayPixel as one value between [0,255]
 */
struct GrayPixel {
    uint8_t value;
};