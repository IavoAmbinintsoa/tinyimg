#include "include/utils/include.h"
#include "include/method/separable.h"
#include <algorithm>
#include <chrono>
#include <functional>
#include <iomanip>
#include <numeric>
#include <random>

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
    const FloatImage* resultBuffer;
    std::function<void()> run;
};

double checksumImage(const FloatImage& image)
{
    double sum = 0.0;
    for (int y = 0; y < image.getHeight(); ++y)
        for (int x = 0; x < image.getWidth(); ++x)
            sum += image.at(x, y);
    return sum;
}

double median(std::vector<double> values)
{
    std::sort(values.begin(), values.end());
    const std::size_t middle = values.size() / 2;
    if (values.size() % 2 == 0)
        return (values[middle - 1] + values[middle]) / 2.0;
    return values[middle];
}

// Median and median absolute deviation (MAD), with shuffled execution order per run.
void measureGroup(const std::vector<BenchmarkCase>& cases, int runs, int pixels)
{
    std::vector<std::vector<double>> times(cases.size());
    for (auto& samples : times)
        samples.reserve(runs);

    volatile double sink = 0.0;

    // Chauffe (5 iterations)
    for (int i = 0; i < 5; ++i) {
        for (const BenchmarkCase& benchmarkCase : cases) {
            benchmarkCase.run();
            sink += checksumImage(*benchmarkCase.resultBuffer);
        }
    }

    std::vector<std::size_t> order(cases.size());
    std::iota(order.begin(), order.end(), 0);
    std::mt19937 rng(42);

    for (int i = 0; i < runs; ++i) {
        std::shuffle(order.begin(), order.end(), rng);
        for (std::size_t caseIndex : order) {
            const auto start = std::chrono::steady_clock::now();
            cases[caseIndex].run();
            const auto end = std::chrono::steady_clock::now();
            sink += checksumImage(*cases[caseIndex].resultBuffer);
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

int runBenchmark(const std::string& input, int runs, bool nativeSize)
{
    const GrayImage original = PPM::grayscale(PPM::load(input));
    const std::vector<double> flat3x3Profile = { 0.0, 0.0 };
    const std::vector<double> weighted3x3Profile = { 0.0, -0.5 };
    const std::vector<double> weighted7x7Profile = { 0.0, -0.5, -1.0, -2.0 };
    const int scaleNumerators[] = { 1, 2, 4 };
    const char* scaleNames[] = { "demi-taille", "taille originale", "double-taille" };

    std::cout << runs << " executions par operateur; mediane +/- MAD (ecart absolu median)\n";
    if (nativeSize)
        std::cout << "Mesure a la taille native de chaque image (tampons prealloues).\n";
    else
        std::cout << "Les tailles derivees sont redimensionnees au plus proche voisin (tampons prealloues).\n";

    const int sizeCount = nativeSize ? 1 : 3;
    for (int sizeIndex = 0; sizeIndex < sizeCount; ++sizeIndex) {
        const GrayImage gray = nativeSize ? original : resizeNearest(original, scaleNumerators[sizeIndex]);
        const FloatImage smooth = gaussianBlur(gray, 1.0);
        const int w = gray.getWidth();
        const int h = gray.getHeight();
        const int pixels = w * h;

        // Tampons prealloues hors zone chronometree
        FloatImage buf1(w, h), buf2(w, h), buf3(w, h);
        FloatImage res3x3(w, h), res7x7(w, h);

        const char* sizeName = nativeSize ? "taille native" : scaleNames[sizeIndex];
        std::cout << "\nImage " << sizeName << ": "
                  << w << "x" << h << " (" << pixels << " pixels)\n";

        std::cout << "1) Generique vs generique (3x3, aucune simplification)\n";
        measureGroup({
            {"Sobel generique 3x3", &res3x3, [&] { Sobel::magnitudeGenericInto(smooth, res3x3); }},
            {"Tropical pondere generique 3x3", &res3x3, [&] { TropicalSep::gradientGeneric3x3Into(smooth, weighted3x3Profile, res3x3); }},
            {"Tropical plat generique 3x3", &res3x3, [&] { TropicalSep::gradientGeneric3x3Into(smooth, flat3x3Profile, res3x3); }}
        }, runs, pixels);

        std::cout << "2) Directes simplifiees (3x3, variantes existantes)\n";
        measureGroup({
            {"Sobel::magnitudeDirect (directe simplifiee)", &res3x3, [&] { Sobel::magnitudeDirectInto(smooth, res3x3); }},
            {"Tropical plat directe simplifiee 3x3", &res3x3, [&] { TropicalSep::gradientPlatDirectInto(smooth, 1, res3x3); }},
            {"Tropical direct plat 3x3 (existant)", &res3x3, [&] { TropicalSep::gradientDirectInto(smooth, flat3x3Profile, res3x3); }}
        }, runs, pixels);

        std::cout << "3) Optimise vs optimise (separable + simplifie, 3x3)\n";
        measureGroup({
            {"SobelSep::magnitude", &res3x3, [&] { SobelSep::magnitudeInto(smooth, buf1, buf2, res3x3); }},
            {"TropicalSep pondere 3x3", &res3x3, [&] { TropicalSep::gradientInto(smooth, weighted3x3Profile, buf1, buf2, buf3, res3x3); }},
            {"TropicalSep::gradientPlat 3x3", &res3x3, [&] { TropicalSep::gradientPlatInto(smooth, 1, buf1, buf2, buf3, res3x3); }}
        }, runs, pixels);

        std::cout << "4) Fenetre 7x7 (pondere & plat, direct vs separable)\n";
        measureGroup({
            {"Tropical direct pondere 7x7 (existant)", &res7x7, [&] { TropicalSep::gradientDirectInto(smooth, weighted7x7Profile, res7x7); }},
            {"TropicalSep pondere 7x7", &res7x7, [&] { TropicalSep::gradientInto(smooth, weighted7x7Profile, buf1, buf2, buf3, res7x7); }},
            {"Tropical plat directe simplifiee 7x7", &res7x7, [&] { TropicalSep::gradientPlatDirectInto(smooth, 3, res7x7); }},
            {"TropicalSep::gradientPlat 7x7", &res7x7, [&] { TropicalSep::gradientPlatInto(smooth, 3, buf1, buf2, buf3, res7x7); }}
        }, runs, pixels);
    }
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 3 || argc > 4) {
        std::cout << "Usage: " << argv[0] << " <input.ppm> <output.ppm> [sobel|tropical]\n"
                  << "       " << argv[0] << " <input.ppm> bench [runs]\n"
                  << "       " << argv[0] << " <input.ppm> bench-native [runs]\n";
        return 1;
    }

    try {
        // Mode benchmark H2 : bench-native measures an input at its supplied dimensions.
        const std::string mode = argv[2];
        if (mode == "bench" || mode == "bench-native") {
            const int runs = argc == 4 ? std::stoi(argv[3]) : 60;
            if (runs <= 0) {
                std::cerr << "Error: runs must be positive\n";
                return 1;
            }
            return runBenchmark(argv[1], runs, mode == "bench-native");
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