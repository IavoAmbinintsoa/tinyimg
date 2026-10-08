#pragma once

#include "include.h"

class Image {
    private:
        int width;
        int height;
        std::vector<Pixel> pixels;

    public:
        Image(int width, int height);

        int getWidth() const;
        int getHeight() const;

        std::vector<Pixel> neighborhood(int x,int y,int size) const;

        Pixel& at(int x, int y);
        const Pixel& at(int x, int y) const;
};