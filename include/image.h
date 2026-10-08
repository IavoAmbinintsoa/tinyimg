#pragma once

#include <vector>
#include "type.h"

class Image {
    private:
        int width;
        int height;
        std::vector<Pixel> pixels;

    public:
        Image(int width, int height);

        int getWidth() const;
        int getHeight() const;

        Pixel& at(int x, int y);
        const Pixel& at(int x, int y) const;
};