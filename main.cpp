#include "include/include.h"

int main()
{
    // The example of the course : 3x3 image 10..90
    GrayImage img(3, 3);
    int v = 10;
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < 3; x++, v += 10)
            img.at(x, y).value = v;

    Kernel ones(3, {1, 1, 1,
                    1, 1, 1,
                    1, 1, 1});
    Kernel grad(3, {1, 0, -1,
                    1, 0, -1,
                    1, 0, -1});

    std::cout << "ones     at center : " << convolve(img, ones).at(1, 1) << "  (expected 450)\n";
    std::cout << "gradient at center : " << convolve(img, grad).at(1, 1) << "  (expected -60)\n";
    std::cout << "ones     at border : " << convolve(img, ones).at(0, 0) << "  (expected 0, ignored)\n";
    return 0;
}