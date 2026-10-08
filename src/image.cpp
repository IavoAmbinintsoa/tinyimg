#include <stdexcept>
#include "image.h"

Image::Image(int width, int height)
    : width(width), height(height), pixels(width * height)
{
}

int Image::getWidth() const
{
    return width;
}

int Image::getHeight() const
{
    return height;
}

Pixel& Image::at(int x, int y)
{
    return pixels[y * width + x];
}

const Pixel& Image::at(int x, int y) const
{
    return pixels[y * width + x];
}

std::vector<Pixel> Image::neighborhood(int x, int y, int size) const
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
    std::vector<Pixel> neighboor;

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