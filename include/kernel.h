/**
 * A kernel is a small square matrix of numbers (3x3, 5x5, ...)
 * used by the convolution.
 */
#pragma once

#include <stdexcept>
#include <vector>

class Kernel {
    private:
        int size;
        std::vector<double> values;   // row by row, top left to bottom right

    public:
        Kernel(int size, const std::vector<double>& values)
            : size(size), values(values)
        {
            if (size <= 0 || size % 2 == 0)
                throw std::invalid_argument("Kernel: the size must be odd");
            if (static_cast<int>(values.size()) != size * size)
                throw std::invalid_argument("Kernel: wrong number of values");
        }

        int getSize() const { return size; }
        double at(int x, int y) const { return values[y * size + x]; }
        const std::vector<double>& getValues() const { return values; }
};
