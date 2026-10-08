#include "include/include.h"

int main() {
    Image img = PPM::load("data/input.ppm");
    std::cout << img.getWidth() << "x" << img.getHeight() << "\n";
    
}