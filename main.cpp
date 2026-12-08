#include "include/utils/include.h"

int main(int argc, char** argv)
{
    if (argc < 3 || argc > 4) {
        std::cout << "Usage: " << argv[0]
                  << " <input.ppm> <output.ppm> [sobel|tropical]\n";
        return 1;
    }

    const std::string method = argc == 4 ? argv[3] : "sobel";
    if (method != "sobel" && method != "tropical") {
        std::cerr << "Error: method must be 'sobel' or 'tropical'\n";
        return 1;
    }

    try {
        const RGBImage rgb = PPM::load(argv[1]);
        const GrayImage gray = PPM::grayscale(rgb);
        const EdgeParams params{method == "tropical", 1.0, 0.2, Tropical::flat3x3()};
        const GrayImage edges = detectEdges(gray, params);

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

        std::cout << method << " detection saved to " << argv[2] << '\n';

    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}