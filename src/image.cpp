#include "../include/image.h"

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