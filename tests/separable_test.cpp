/**
 * Test 1 : les versions separables donnent-elles le MEME resultat que les versions du depot ?
 *
 * Compilation (depuis la racine du depot) :
 *   g++ -O2 -std=c++17 tests/separable_test.cpp -o test_separable
 * Utilisation :
 *   ./test_separable                                      (images aleatoires seulement)
 *   ./test_separable data/input_1.ppm data/input2.ppm data/input3.ppm
 */
#include "../include/utils/include.h"
#include "../include/method/separable.h"
#include <cstdio>
#include <random>

int nbErreurs = 0;

FloatImage imageAleatoire(int w, int h, unsigned graine)
{
    std::mt19937 generateur(graine);
    std::uniform_real_distribution<double> loi(0.0, 255.0);
    FloatImage image(w, h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            image.at(x, y) = loi(generateur);
    return image;
}

// Plus grand ecart entre deux images.
// marge = nombre de pixels de bord que l'on ignore (0 = on compare toute l'image)
double ecartMax(const FloatImage& a, const FloatImage& b, int marge)
{
    double pire = 0.0;
    for (int y = marge; y < a.getHeight() - marge; y++)
        for (int x = marge; x < a.getWidth() - marge; x++)
            pire = std::max(pire, std::abs(a.at(x, y) - b.at(x, y)));
    return pire;
}

void verifier(const std::string& nom, const FloatImage& a, const FloatImage& b,
              double tolerance, int marge = 0)
{
    const double ecart = ecartMax(a, b, marge);
    const bool ok = ecart <= tolerance;
    std::printf("  %-52s ecart max = %.3e   %s\n", nom.c_str(), ecart, ok ? "OK" : "ERREUR");
    if (!ok)
        nbErreurs++;
}

void tester(const FloatImage& image, const std::string& nomImage)
{
    std::printf("\nImage : %s (%dx%d)\n", nomImage.c_str(), image.getWidth(), image.getHeight());

    // --- Sobel ---
    verifier("Sobel generique  = Sobel::magnitude",
             Sobel::magnitudeGeneric(image), Sobel::magnitude(image), 1e-9);
    verifier("Sobel separable  = Sobel::magnitude",
             SobelSep::magnitude(image), Sobel::magnitude(image), 1e-9);
    verifier("Sobel direct     = Sobel::magnitude",
             Sobel::magnitudeDirect(image), Sobel::magnitude(image), 1e-9);

    // --- Tropical : plusieurs profils de poids u ---
    const std::vector<double> plat3x3   = { 0, 0, Tropical::OFF, Tropical::OFF };
    const std::vector<double> plat3x3Direct = { 0, 0 };
    const std::vector<double> pondere3x3    = { 0, -0.5 };
    const std::vector<double> plat7x7   = { 0, 0, 0, 0 };
    const std::vector<double> pondere   = { 0, -0.5, -1.0, -2.0 };
    const TropicalWeights plat3x3Depot  = Tropical::flat3x3();
    const TropicalWeights plat7x7Depot  = { 0, 0, 0, 0 };
    const TropicalWeights pondereDepot  = { 0, -0.5, -1.0, -2.0 };

    verifier("Tropical generique plat 3x3 = direct",
             TropicalSep::gradientGeneric3x3(image, plat3x3Direct),
             TropicalSep::gradientDirect(image, plat3x3Direct), 0.0);
    verifier("Tropical generique pondere 3x3 = direct",
             TropicalSep::gradientGeneric3x3(image, pondere3x3),
             TropicalSep::gradientDirect(image, pondere3x3), 0.0);
    verifier("Tropical separable pondere 3x3 = generique",
             TropicalSep::gradient(image, pondere3x3),
             TropicalSep::gradientGeneric3x3(image, pondere3x3), 1e-9);

    // Verification des versions sans allocation (*Into) sur image entiere (bords inclus)
    {
        const int w = image.getWidth();
        const int h = image.getHeight();
        FloatImage b1(w, h), b2(w, h), b3(w, h), res(w, h);
        Sobel::magnitudeGenericInto(image, res);
        verifier("Sobel::magnitudeGenericInto = magnitudeGeneric",
                 res, Sobel::magnitudeGeneric(image), 0.0);
        SobelSep::magnitudeInto(image, b1, b2, res);
        verifier("SobelSep::magnitudeInto = magnitude",
                 res, SobelSep::magnitude(image), 0.0);
        TropicalSep::gradientInto(image, pondere3x3, b1, b2, b3, res);
        verifier("TropicalSep::gradientInto 3x3 = gradient",
                 res, TropicalSep::gradient(image, pondere3x3), 0.0);
    }

    verifier("Tropical separable plat 3x3 = Tropical::gradient",
             TropicalSep::gradient(image, plat3x3), Tropical::gradient(image, plat3x3Depot), 0.0);
    verifier("Tropical direct plat 3x3 = generic same-skeleton",
             TropicalSep::gradientDirect(image, plat3x3Direct),
             Tropical::gradientSameSkeleton(image, plat3x3Depot, 3), 0.0);
    verifier("Tropical separable plat 7x7 = Tropical::gradient",
             TropicalSep::gradient(image, plat7x7), Tropical::gradient(image, plat7x7Depot), 0.0);
    verifier("Tropical separable pondere 7x7 = Tropical::gradient",
             TropicalSep::gradient(image, pondere), Tropical::gradient(image, pondereDepot), 1e-9);

    // La version directe (sans allocation) doit aussi etre identique a celle du depot
    verifier("Tropical direct pondere 7x7 = Tropical::gradient",
             TropicalSep::gradientDirect(image, pondere), Tropical::gradient(image, pondereDepot), 1e-9);

    // --- Cas plat sans addition de poids (rayon 1 = 3x3, rayon 3 = 7x7) ---
    // Attention au bord : Tropical::gradient laisse TOUJOURS 3 pixels de bord a 0 (RADIUS = 3),
    // meme en 3x3. Notre rayon 1 ne laisse que 1 pixel. On compare donc l'interieur (marge 3).
    verifier("Plat direct r=1   = Tropical::gradient plat 3x3 (marge 3)",
             TropicalSep::gradientPlatDirect(image, 1), Tropical::gradient(image, plat3x3Depot), 0.0, 3);
    verifier("Plat separable r=1 = Tropical::gradient plat 3x3 (marge 3)",
             TropicalSep::gradientPlat(image, 1), Tropical::gradient(image, plat3x3Depot), 0.0, 3);
    verifier("Plat separable r=1 = Plat direct r=1 (image entiere)",
             TropicalSep::gradientPlat(image, 1), TropicalSep::gradientPlatDirect(image, 1), 0.0);
    verifier("Plat separable r=3 = Tropical::gradient plat 7x7",
             TropicalSep::gradientPlat(image, 3), Tropical::gradient(image, plat7x7Depot), 0.0);

    // --- Un rayon plus grand que 3 (impossible avec TropicalWeights) ---
    const std::vector<double> plat11x11 = { 0, 0, 0, 0, 0, 0 };
    verifier("Tropical separable plat 11x11 = Plat direct r=5",
             TropicalSep::gradient(image, plat11x11), TropicalSep::gradientPlatDirect(image, 5), 0.0);
}

int main(int argc, char** argv)
{
    tester(imageAleatoire(61, 47, 1), "aleatoire 61x47");
    tester(imageAleatoire(200, 150, 2), "aleatoire 200x150");

    for (int argument = 1; argument < argc; ++argument) {
        const GrayImage gray = PPM::grayscale(PPM::load(argv[argument]));
        tester(gaussianBlur(gray, 1.0), std::string(argv[argument]) + " (lissee)");
    }

    std::printf("\n%s\n", nbErreurs == 0 ? "TOUT EST OK" : "IL Y A DES ERREURS");
    return nbErreurs == 0 ? 0 : 1;
}