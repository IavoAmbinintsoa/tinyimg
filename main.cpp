#include "include/include.h"

/**
 * Seule le filtrage gaussienne qui consiste a flouter un peut l'image pour eviter les bruits
 */
int main(int argc, char** argv)
{
    if (argc != 3) {
        std::cout << "Usage: " << argv[0]
                  << " <input.ppm> <output.ppm>\n";
        return 1;
    }

    try {
        const RGBImage rgb = PPM::load(argv[1]);

        const GrayImage gray = PPM::grayscale(rgb);

        const GrayImage edges = Sobel::filter(gray);

        RGBImage output(edges.getWidth(), edges.getHeight());
        for (int y = 0; y < edges.getHeight(); ++y) {
            for (int x = 0; x < edges.getWidth(); ++x) {
                const uint8_t value = edges.at(x, y).value;
                output.at(x, y).r = value;
                output.at(x, y).g = value;
                output.at(x, y).b = value;
            }
        }

        PPM::save(output, argv[2]);

        std::cout << "Sobel detection saved to " << argv[2] << '\n';

    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}