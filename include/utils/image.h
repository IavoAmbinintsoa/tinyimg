#pragma once

#include <vector>
#include "type.h"

/**
 * A generic image : the pixel type is a parameter.
 *   Image<Pixel>      -> RGB image
 *   Image<GrayPixel>  -> gray image (0..255)
 *   Image<double>     -> numerical image (can be negative or > 255)
 *
 * It's a template, so everything is defined in this header
 * (there is no image.cpp anymore).
 */
template <typename T>
class Image {
    private:
        int width;
        int height;
        std::vector<T> pixels;

    public:
        Image(int width, int height)
            : width(width), height(height), pixels(width * height)
        {
        }

        int getWidth() const { return width; }
        int getHeight() const { return height; }

        T& at(int x, int y) { return pixels[y * width + x]; }
        const T& at(int x, int y) const { return pixels[y * width + x]; }

        std::vector<T> neighborhood(int x, int y, int size) const
        {
            /**
             * the neighboor of the selected cell
             *  7 8 9
             *  4 5 6
             *  1 2 3
             *
             * The pixels are returned row by row, from the top left to the bottom right
             * (same order as a kernel), so for size = 3 the result is: 7 8 9 4 5 6 1 2 3
             */
            std::vector<T> neighboor;

            // The size must be odd so the pixel (x,y) is exactly at the center
            if (size <= 0 || size % 2 == 0)
                return neighboor;

            int radius = size / 2;

            // We ignore the border: the whole neighborhood must be inside the image
            if (x - radius < 0 || x + radius >= width ||
                y - radius < 0 || y + radius >= height)
                return neighboor;

            neighboor.reserve(size * size);
            for (int dy = -radius; dy <= radius; dy++) {
                for (int dx = -radius; dx <= radius; dx++) {
                    neighboor.push_back(at(x + dx, y + dy));
                }
            }
            return neighboor;
        }
};

using RGBImage   = Image<Pixel>;
using GrayImage  = Image<GrayPixel>;
using FloatImage = Image<double>;
