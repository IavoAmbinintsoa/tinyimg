// Sonde déterministe des opérateurs partagés sur une marche et une ligne.
#include <iomanip>
#include <iostream>
#include <string>

#include "h3/CoreOperators.hpp"
#include "h3/Filters.hpp"

int main() {
    constexpr int width = 96;
    constexpr int height = 64;
    constexpr int edgeX = width / 2;
    constexpr int row = height / 2;

    std::cout << "profile,sigma,offset_pixels,sobel_response,tropical_response\n";
    std::cout << std::setprecision(9);

    for (const std::string profile : {"step", "line"}) {
        h3::GrayImage input(width, height, 0.0f);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const bool on = profile == "step" ? x >= edgeX : x == edgeX;
                if (on) input.at(x, y) = 255.0f;
            }
        }

        for (double sigma : {1.0, 2.0, 4.0}) {
            const h3::GrayImage smooth = h3::gaussianBlur(input, sigma);
            const h3::GrayImage sobel = h3::coreSobelMagnitude(smooth);
            const h3::GrayImage tropical = h3::coreTropicalGradient(
                smooth, h3::flat3x3Weights());
            for (int offset = -18; offset <= 18; ++offset) {
                const int x = edgeX + offset;
                std::cout << profile << ',' << sigma << ',' << offset << ','
                          << sobel.at(x, row) << ',' << tropical.at(x, row) << '\n';
            }
        }
    }
}
