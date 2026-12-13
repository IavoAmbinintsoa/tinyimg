#include "include/utils/include.h"
#include "include/method/separable.h"
#include <algorithm>
#include <chrono>
#include <iomanip>

/**
 * Benchmark H2 : on mesure UNIQUEMENT l'operateur de gradient, sur la meme image lissee.
 * (le lissage, le NMS et le seuillage sont communs aux deux methodes et ne sont pas mesures)
 */

// Mediane (en ms) de `runs` executions de f(), apres 3 executions d'echauffement
template <typename F>
double medianMs(F f, int runs)
{
    volatile double sink = 0.0;   // empeche le compilateur de supprimer le calcul

    for (int i = 0; i < 3; ++i) {
        const FloatImage r = f();
        sink = r.at(r.getWidth() / 2, r.getHeight() / 2);
    }

    std::vector<double> times;
    for (int i = 0; i < runs; ++i) {
        const auto start = std::chrono::steady_clock::now();
        const FloatImage r = f();
        const auto end = std::chrono::steady_clock::now();
        sink = r.at(r.getWidth() / 2, r.getHeight() / 2);
        times.push_back(std::chrono::duration<double, std::milli>(end - start).count());
    }
    (void)sink;
    std::sort(times.begin(), times.end());
    return times[times.size() / 2];
}

void printRow(const std::string& name, double ms, int pixels)
{
    std::cout << std::left << std::setw(46) << name
              << std::right << std::fixed << std::setprecision(3) << std::setw(9) << ms << " ms"
              << std::setprecision(1) << std::setw(10) << ms * 1e6 / pixels << " ns/pixel\n";
}

int runBenchmark(const std::string& input, int runs)
{
    const GrayImage gray = PPM::grayscale(PPM::load(input));
    const FloatImage smooth = gaussianBlur(gray, 1.0);   // meme image lissee pour tout le monde
    const TropicalWeights u = Tropical::flat3x3();
    const int pixels = gray.getWidth() * gray.getHeight();

    std::cout << "image " << gray.getWidth() << "x" << gray.getHeight()
              << ", " << runs << " executions, mediane\n\n";

    std::cout << "Generique vs generique (fenetre 3x3)\n";
    printRow("Sobel::magnitude (2 convolve 3x3 + hypot)",
             medianMs([&] { return Sobel::magnitude(smooth); }, runs), pixels);
    printRow("Tropical::gradientSameSkeleton (3x3)",
             medianMs([&] { return Tropical::gradientSameSkeleton(smooth, u, 3); }, runs), pixels);

    std::cout << "\nOptimise vs optimise (separabilite, fenetre 3x3)\n";
    printRow("SobelSep::magnitude (separable)",
             medianMs([&] { return SobelSep::magnitude(smooth); }, runs), pixels);
    printRow("TropicalSep::gradient (3x3)",
             medianMs([&] { return TropicalSep::gradient(smooth, {u[0], u[1]}); }, runs), pixels);

    std::cout << "\nComparaison tropicale sur fenetre 7x7 plate\n";
    // Reference du depot : parcours 7x7, mais seuls 9 pixels sont actifs avec u.
    printRow("Tropical::gradient du depot (fenetre 7x7)",
             medianMs([&] { return Tropical::gradient(smooth, u); }, runs), pixels);
    // Comparaison directe/separable avec le meme support plat 7x7.
    printRow("Tropical::gradient (7x7 plat)",
             medianMs([&] { return Tropical::gradient(smooth, {0.0, 0.0, 0.0, 0.0}); }, runs), pixels);
    printRow("TropicalSep::gradient (7x7 plat)",
             medianMs([&] { return TropicalSep::gradient(smooth, {0.0, 0.0, 0.0, 0.0}); }, runs), pixels);
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 3 || argc > 4) {
        std::cout << "Usage: " << argv[0] << " <input.ppm> <output.ppm> [sobel|tropical]\n"
                  << "       " << argv[0] << " <input.ppm> bench [runs]\n";
        return 1;
    }

    try {
        // Mode benchmark H2 : ./tinyimg data/input.ppm bench 40
        if (std::string(argv[2]) == "bench") {
            const int runs = argc == 4 ? std::stoi(argv[3]) : 40;
            if (runs <= 0) {
                std::cerr << "Error: runs must be positive\n";
                return 1;
            }
            return runBenchmark(argv[1], runs);
        }

        const std::string method = argc == 4 ? argv[3] : "sobel";
        if (method != "sobel" && method != "tropical") {
            std::cerr << "Error: method must be 'sobel' or 'tropical'\n";
            return 1;
        }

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