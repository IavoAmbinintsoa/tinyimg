#include "include/utils/include.h"
#include "include/method/separable.h"
#include <algorithm>
#include <chrono>
#include <functional>
#include <iomanip>

/**
 * Benchmark H2 : on mesure UNIQUEMENT l'operateur de gradient, sur la meme image lissee.
 * (le lissage, le NMS et le seuillage sont communs aux deux methodes et ne sont pas mesures)
 */

struct TimingStats {
    double medianMs;
    double madMs;
};

struct BenchmarkCase {
    std::string name;
    std::function<FloatImage()> run;
};

double median(std::vector<double> values)
{
    std::sort(values.begin(), values.end());
    const std::size_t middle = values.size() / 2;
    if (values.size() % 2 == 0)
        return (values[middle - 1] + values[middle]) / 2.0;
    return values[middle];
}

// Median and median absolute deviation (MAD), with paired samples interleaved.
void measureGroup(const std::vector<BenchmarkCase>& cases, int runs, int pixels)
{
    std::vector<std::vector<double>> times(cases.size());
    for (auto& samples : times)
        samples.reserve(runs);

    volatile double sink = 0.0;

    for (int i = 0; i < 3; ++i) {
        for (const BenchmarkCase& benchmarkCase : cases) {
            const FloatImage result = benchmarkCase.run();
            sink = result.at(result.getWidth() / 2, result.getHeight() / 2);
        }
    }

    for (int i = 0; i < runs; ++i) {
        for (std::size_t orderIndex = 0; orderIndex < cases.size(); ++orderIndex) {
            const std::size_t caseIndex = i % 2 == 0
                ? orderIndex
                : cases.size() - 1 - orderIndex;
            const auto start = std::chrono::steady_clock::now();
            const FloatImage result = cases[caseIndex].run();
            const auto end = std::chrono::steady_clock::now();
            sink = result.at(result.getWidth() / 2, result.getHeight() / 2);
            times[caseIndex].push_back(
                std::chrono::duration<double, std::milli>(end - start).count());
        }
    }
    (void)sink;

    for (std::size_t caseIndex = 0; caseIndex < cases.size(); ++caseIndex) {
        const double center = median(times[caseIndex]);
        std::vector<double> deviations;
        deviations.reserve(times[caseIndex].size());
        for (double time : times[caseIndex])
            deviations.push_back(std::abs(time - center));
        const TimingStats timing{ center, median(deviations) };
        std::cout << std::left << std::setw(46) << cases[caseIndex].name
                  << std::right << std::fixed << std::setprecision(3)
                  << std::setw(8) << timing.medianMs << " +/- " << std::setw(7) << timing.madMs << " ms"
                  << std::setprecision(1) << std::setw(10) << timing.medianMs * 1e6 / pixels << " ns/pixel\n";
    }
}

GrayImage resizeNearest(const GrayImage& source, int scaleNumerator)
{
    const int width = std::max(1, source.getWidth() * scaleNumerator / 2);
    const int height = std::max(1, source.getHeight() * scaleNumerator / 2);
    GrayImage resized(width, height);
    for (int y = 0; y < height; ++y) {
        const int sourceY = y * source.getHeight() / height;
        for (int x = 0; x < width; ++x) {
            const int sourceX = x * source.getWidth() / width;
            resized.at(x, y) = source.at(sourceX, sourceY);
        }
    }
    return resized;
}

int runBenchmark(const std::string& input, int runs)
{
    const GrayImage original = PPM::grayscale(PPM::load(input));
    const std::vector<double> flat3x3Profile = { 0.0, 0.0 };
    const std::vector<double> weighted7x7Profile = { 0.0, -0.5, -1.0, -2.0 };
    const int scaleNumerators[] = { 1, 2, 4 };
    const char* scaleNames[] = { "demi-taille", "taille originale", "double-taille" };

    std::cout << runs << " executions par operateur; mediane +/- MAD (ecart absolu median)\n";
    std::cout << "Les tailles derivees sont redimensionnees au plus proche voisin.\n";

    for (int sizeIndex = 0; sizeIndex < 3; ++sizeIndex) {
        const GrayImage gray = resizeNearest(original, scaleNumerators[sizeIndex]);
        const FloatImage smooth = gaussianBlur(gray, 1.0);
        const int pixels = gray.getWidth() * gray.getHeight();

        std::cout << "\nImage " << scaleNames[sizeIndex] << ": "
                  << gray.getWidth() << "x" << gray.getHeight() << " (" << pixels << " pixels)\n";
        std::cout << "Generique vs generique (meme parcours direct, fenetre 3x3)\n";
        measureGroup({
            {"Sobel direct (12 coefficients non nuls)", [&] { return Sobel::magnitudeDirect(smooth); }},
            {"Tropical direct plat 3x3 (9 voisins)", [&] { return TropicalSep::gradientDirect(smooth, flat3x3Profile); }}
        }, runs, pixels);

        std::cout << "Optimise vs optimise (separabilite, support plat 3x3)\n";
        measureGroup({
            {"SobelSep::magnitude", [&] { return SobelSep::magnitude(smooth); }},
            {"TropicalSep::gradientPlat (rayon 1)", [&] { return TropicalSep::gradientPlat(smooth, 1); }}
        }, runs, pixels);

        std::cout << "Tropical pondere 7x7: meme profil, generique vs separable\n";
        measureGroup({
            {"Tropical direct pondere 7x7 (49 voisins)", [&] { return TropicalSep::gradientDirect(smooth, weighted7x7Profile); }},
            {"TropicalSep pondere 7x7", [&] { return TropicalSep::gradient(smooth, weighted7x7Profile); }}
        }, runs, pixels);
    }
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