/**
 * Hypothese H1 (precision) : "Le gradient tropical trouve-t-il mieux les contours que Sobel ?"
 *
 *   Partie 1 : verifications numeriques des resultats mathematiques (a), (b), (c)
 *   Partie 2 : experience  40 images pour regler, 100 images (jamais vues) pour tester
 *
 * Compilation : g++ -std=c++17 -O2 h1.cpp -o h1
 * Execution   : ./h1            (ecrit aussi les fichiers .csv et des exemples .ppm dans results/h1)
 */
#include "include/utils/include.h"
#include <cstdio>
#include <random>

const int MARGIN = 16;   // ignore the border left at 0 by the filters (gauss radius 9 + 7)

// ----------------------------------------------------------------- Partie 1

double interiorMean(const FloatImage& img, int margin)
{
    double sum = 0; int n = 0;
    for (int y = margin; y < img.getHeight() - margin; y++)
        for (int x = margin; x < img.getWidth() - margin; x++) { sum += img.at(x, y); n++; }
    return sum / n;
}

void checkMath()
{
    std::printf("=== Partie 1 : verifications mathematiques ===\n");

    // (a) image affine I = 50 + 3x - 2y  ->  TG = 2 r ||g||_1 , Sobel/8 = ||g||_2
    FloatImage affine(32, 32);
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++) affine.at(x, y) = 50 + 3 * x - 2 * y;
    std::printf("(a) affine g=(3,-2) : TG plat 3x3 = %.4f (theorie 2*1*5 = 10)\n",
                Tropical::gradient(affine, Tropical::flat3x3()).at(16, 16));
    std::printf("                    TG plat 7x7 = %.4f (theorie 2*3*5 = 30)\n",
                Tropical::gradient(affine, { 0, 0, 0, 0 }).at(16, 16));
    std::printf("                    Sobel/8     = %.4f (theorie sqrt(13) = %.4f)\n",
                Sobel::magnitude(affine).at(16, 16), std::sqrt(13.0));

    // (b) bruit gaussien pur sigma = 10 : E[TG plat 3x3] = 2.97 sigma, E[Sobel/8] = 0.543 sigma
    const double sigma = 10.0;
    std::mt19937 rng(1);
    std::normal_distribution<double> gauss(0.0, sigma);
    FloatImage noise(512, 512);
    for (int y = 0; y < 512; y++)
        for (int x = 0; x < 512; x++) noise.at(x, y) = gauss(rng);
    const double tgNoise = interiorMean(Tropical::gradient(noise, Tropical::flat3x3()), 4) / sigma;
    const double sobelNoise = interiorMean(Sobel::magnitude(noise), 4) / sigma;
    std::printf("(b) bruit pur : E[TG plat]/sigma = %.3f (theorie 2.970), E[Sobel]/sigma = %.3f (theorie 0.543)\n",
                tgNoise, sobelNoise);

    // saut de hauteur h : reponse sur le saut / reponse moyenne au bruit
    const double h = 50.0;
    FloatImage step(32, 32);
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++) step.at(x, y) = x < 16 ? 0.0 : h;
    const double tgStep = Tropical::gradient(step, Tropical::flat3x3()).at(16, 16);
    const double sobelStep = Sobel::magnitude(step).at(16, 16);
    std::printf("    saut h=50 : TG plat = %.1f, Sobel/8 = %.1f\n", tgStep, sobelStep);
    std::printf("    contraste/bruit : TG plat = %.3f h/sigma (theorie 0.34), Sobel = %.3f h/sigma (theorie 0.92)\n",
                tgStep / h / tgNoise, sobelStep / h / sobelNoise);

    // (c) stabilite : |TG(I) - TG(J)| <= osc(I - J) <= 2 ||I - J||_inf
    std::uniform_real_distribution<double> uni(0, 255), small(-5, 5);
    FloatImage I(64, 64), J(64, 64);
    double lo = 1e9, hi = -1e9;
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            I.at(x, y) = uni(rng);
            J.at(x, y) = I.at(x, y) + small(rng);
            lo = std::min(lo, J.at(x, y) - I.at(x, y));
            hi = std::max(hi, J.at(x, y) - I.at(x, y));
        }
    const TropicalWeights u { 0, -3, -7, -12 };
    const FloatImage tI = Tropical::gradient(I, u), tJ = Tropical::gradient(J, u);
    double worst = 0;
    for (int y = 3; y < 61; y++)
        for (int x = 3; x < 61; x++) worst = std::max(worst, std::fabs(tI.at(x, y) - tJ.at(x, y)));
    std::printf("(c) max|TG(I)-TG(J)| = %.3f <= osc(I-J) = %.3f <= 2||I-J||inf = %.3f\n\n",
                worst, hi - lo, 2 * std::max(hi, -lo));
}

// ----------------------------------------------------------------- Partie 2

// Mean F on a set, with the best threshold of the grid (or the given threshold if fixed >= 0)
double evaluate(const std::vector<Sample>& set, EdgeParams& p, double tau, bool chooseThreshold,
                std::vector<Score>* perImage = nullptr)
{
    std::vector<FloatImage> strength;
    for (const Sample& s : set) strength.push_back(edgeStrength(s.image, p));

    double bestF = -1, bestT = p.threshold;
    for (int i = 1; i <= 30; i++) {
        const double t = chooseThreshold ? 0.02 * i : p.threshold;
        double sum = 0;
        std::vector<Score> scores;
        for (std::size_t k = 0; k < set.size(); k++) {
            scores.push_back(fmeasure(applyThreshold(strength[k], t), set[k].truth, tau, MARGIN));
            sum += scores.back().f;
        }
        if (sum / set.size() > bestF) {
            bestF = sum / set.size(); bestT = t;
            if (perImage) *perImage = scores;
        }
        if (!chooseThreshold) break;
    }
    p.threshold = bestT;
    return bestF;
}

// Tuning on the training set : sigma (grid), threshold (grid), weights u (pattern search)
EdgeParams tune(const std::vector<Sample>& train, EdgeParams p, bool tuneWeights, double tau)
{
    EdgeParams best = p;
    double bestF = -1;
    for (double sigma : { 0.5, 1.0, 1.5, 2.0, 2.8 }) {
        p.sigma = sigma;
        if (tuneWeights) p.u = { 0, -2, -6, -12 };
        double f = evaluate(train, p, tau, true);
        // pattern search : try u[i] +- step, keep any improvement, halve the step otherwise
        for (double stepSize = 4; tuneWeights && stepSize >= 0.5; ) {
            bool improved = false;
            for (int i = 1; i <= 3; i++)
                for (double sign : { -1.0, 1.0 }) {
                    EdgeParams q = p;
                    q.u[i] = std::min(0.0, q.u[i] + sign * stepSize);
                    if (q.u[i] == p.u[i]) continue;
                    const double fq = evaluate(train, q, tau, true);
                    if (fq > f + 1e-9) { f = fq; p = q; improved = true; }
                }
            if (!improved) stepSize /= 2;
        }
        if (f > bestF) { bestF = f; best = p; }
    }
    return best;
}

// 95 % bootstrap interval of the mean of the differences d (paired, per image)
void bootstrap(const std::vector<double>& d, double& lo, double& hi)
{
    std::mt19937 rng(7);
    std::uniform_int_distribution<std::size_t> pick(0, d.size() - 1);
    std::vector<double> means;
    for (int b = 0; b < 2000; b++) {
        double sum = 0;
        for (std::size_t i = 0; i < d.size(); i++) sum += d[pick(rng)];
        means.push_back(sum / d.size());
    }
    std::sort(means.begin(), means.end());
    lo = means[50]; hi = means[1949];
}

void saveGray(const GrayImage& g, const std::string& file)
{
    RGBImage out(g.getWidth(), g.getHeight());
    for (int y = 0; y < g.getHeight(); y++)
        for (int x = 0; x < g.getWidth(); x++) {
            const uint8_t v = g.at(x, y).value;
            out.at(x, y) = { v, v, v };
        }
    PPM::save(out, file);
}

void experiment(double tau, const std::vector<Sample>& train, const std::vector<Sample>& test)
{
    std::printf("=== Partie 2 : tau = %.1f px (tout regle sur l'entrainement) ===\n", tau);
    const char* names[3] = { "Sobel", "Tropical plat 3x3", "Tropical pondere 7x7" };
    EdgeParams params[3] = {
        tune(train, { false, 1, 0.1, { 0, 0, 0, 0 } }, false, tau),
        tune(train, { true, 1, 0.1, Tropical::flat3x3() }, false, tau),
        tune(train, { true, 1, 0.1, { 0, 0, 0, 0 } }, true, tau),
    };

    std::vector<Score> scores[3];
    double meanF[3];
    for (int m = 0; m < 3; m++) meanF[m] = evaluate(test, params[m], tau, false, &scores[m]);

    const std::string csv = "results/h1/test_tau" + std::to_string(int(tau * 10)) + ".csv";
    std::FILE* out = std::fopen(csv.c_str(), "w");
    std::fprintf(out, "image,noise,F_sobel,F_flat,F_weighted\n");
    for (std::size_t k = 0; k < test.size(); k++)
        std::fprintf(out, "%zu,%.2f,%.4f,%.4f,%.4f\n", k, test[k].noise,
                     scores[0][k].f, scores[1][k].f, scores[2][k].f);
    std::fclose(out);

    std::printf("%-22s %5s %6s %-28s %6s %6s  %s\n", "Operateur", "sigma", "seuil", "u (u1,u2,u3)", "P", "R", "F_tau  dF vs Sobel [IC 95%]");
    for (int m = 0; m < 3; m++) {
        double P = 0, R = 0;
        std::vector<double> diff, diffLow, diffHigh;
        for (std::size_t k = 0; k < test.size(); k++) {
            P += scores[m][k].precision / test.size();
            R += scores[m][k].recall / test.size();
            const double d = scores[m][k].f - scores[0][k].f;
            diff.push_back(d);
            (test[k].noise < 14 ? diffLow : diffHigh).push_back(d);
        }
        char weights[64] = "-";
        if (params[m].tropical)
            std::snprintf(weights, sizeof weights, "(%.1f, %.1f, %.1f)",
                          params[m].u[1], params[m].u[2] <= Tropical::OFF ? -INFINITY : params[m].u[2],
                          params[m].u[3] <= Tropical::OFF ? -INFINITY : params[m].u[3]);
        std::printf("%-22s %5.1f %6.2f %-28s %6.3f %6.3f  %.3f", names[m], params[m].sigma,
                    params[m].threshold, weights, P, R, meanF[m]);
        if (m > 0) {
            double lo, hi, loL, hiL, loH, hiH;
            bootstrap(diff, lo, hi); bootstrap(diffLow, loL, hiL); bootstrap(diffHigh, loH, hiH);
            auto mean = [](const std::vector<double>& v) { double s = 0; for (double x : v) s += x; return s / v.size(); };
            std::printf("  %+.3f [%+.3f ; %+.3f]   bruit<14: %+.3f [%+.3f ; %+.3f]  bruit>=14: %+.3f [%+.3f ; %+.3f]",
                        mean(diff), lo, hi, mean(diffLow), loL, hiL, mean(diffHigh), loH, hiH);
        }
        std::printf("\n");
    }
    std::printf("\n");

    // examples (first test image) for the report
    if (tau < 3) {
        saveGray(test[0].image, "results/h1/example_input.ppm");
        saveGray(test[0].truth, "results/h1/example_truth.ppm");
        const char* files[3] = { "sobel", "flat", "weighted" };
        for (int m = 0; m < 3; m++)
            saveGray(detectEdges(test[0].image, params[m]), std::string("results/h1/example_") + files[m] + ".ppm");
    }
}

int main()
{
    checkMath();

    // 40 training images (seeds 1..40) and 100 disjoint test images (seeds 1001..1100)
    std::vector<Sample> train, test;
    for (unsigned i = 1; i <= 40; i++) train.push_back(makeSample(i));
    for (unsigned i = 1001; i <= 1100; i++) test.push_back(makeSample(i));

    experiment(4.3, train, test);
    experiment(2.0, train, test);
    return 0;
}
