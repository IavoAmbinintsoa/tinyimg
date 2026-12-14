#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "h3/Experiment.hpp"

namespace {

std::vector<int> parseIntList(const std::string& text) {
    std::vector<int> values;
    std::stringstream ss(text);
    std::string token;
    while (std::getline(ss, token, ',')) {
        if (!token.empty())
            values.push_back(std::stoi(token));
    }
    return values;
}

void printUsage() {
    std::cout
        << "Usage : h3_experiment [options]\n\n"
        << "  --bsr-root DIR        racine BSDS500 (defaut h3/data/BSR/BSDS500/data)\n"
        << "  --nyu FILE            fichier nyu_depth_v2_labeled.mat\n"
        << "  --out DIR             dossier de resultats (defaut h3/results)\n"
        << "  --train-sizes LIST    ex. 10,25,50,100,200\n"
        << "  --pos N               positifs echantillonnes par image (defaut 400)\n"
        << "  --neg N               negatifs echantillonnes par image (defaut 400)\n"
        << "  --max-epochs N        nombre maximal d'epoques (defaut 400)\n"
        << "  --eval-every N        periode d'evaluation (defaut 5)\n"
        << "  --lr X                pas d'Adam (defaut 0.02)\n"
        << "  --l2 X                regularisation L2 (defaut 1e-3)\n"
        << "  --test-curve-limit N  images de test pour les courbes (defaut 50)\n"
        << "  --test-final-limit N  images de test pour le modele final (0 = toutes)\n"
        << "  --nyu-limit N         images NYU (defaut 50)\n"
        << "  --threshold-images N  images de validation pour le seuil (defaut 25)\n"
        << "  --convergence-images N images fixes pour la trajectoire F_tau (defaut 10)\n"
        << "  --tau X               tolerance BSDS fixe en pixels (sinon echelle)\n"
        << "  --tau-scale X         tolerance BSDS = X x diagonale (defaut 0.0075)\n"
        << "  --sobel-support N     support de Sobel : 3 (defaut) ou 7\n"
        << "  --tropical-variant V  flat3 (coeur TinyIMG, defaut), flat7 ou weighted7 (experimental H3)\n"
        << "  --nms-radius N        rayon du Sobel du NMS : 1 (defaut), 3, 0 = aucun\n"
        << "  --nyu-depth-threshold X  seuil de discontinuite de profondeur (m/px)\n"
        << "  --seed-test-limit N   images de test pour les graines (defaut 100)\n"
        << "  --seeds LIST          graines separees par des virgules (defaut 12345,777,2024)\n"
        << "  --no-nyu              desactive l'evaluation NYU\n"
        << "  --seed N              graine (defaut 12345)\n"
        << "  --quick               petite configuration de mise au point\n"
        << "  --verbose             affiche la progression\n"
        << "  --help                affiche cette aide\n";
}

}  // namespace

int main(int argc, char** argv) {
    h3::ExperimentConfig config;
    bool quick = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc) {
                std::cerr << "Argument manquant apres " << arg << "\n";
                std::exit(1);
            }
            return argv[++i];
        };

        if (arg == "--help" || arg == "-h") {
            printUsage();
            return 0;
        } else if (arg == "--bsr-root") {
            config.bsrRoot = next();
        } else if (arg == "--nyu") {
            config.nyuPath = next();
        } else if (arg == "--out") {
            config.outDir = next();
        } else if (arg == "--train-sizes") {
            config.trainSizes = parseIntList(next());
        } else if (arg == "--pos") {
            config.positivesPerImage = std::stoi(next());
        } else if (arg == "--neg") {
            config.negativesPerImage = std::stoi(next());
        } else if (arg == "--max-epochs") {
            config.maxEpochs = std::stoi(next());
        } else if (arg == "--eval-every") {
            config.evalEvery = std::stoi(next());
        } else if (arg == "--lr") {
            config.learningRate = std::stod(next());
        } else if (arg == "--l2") {
            config.l2 = std::stod(next());
        } else if (arg == "--test-curve-limit") {
            config.testCurveLimit = std::stoi(next());
        } else if (arg == "--test-final-limit") {
            config.testFinalLimit = std::stoi(next());
        } else if (arg == "--nyu-limit") {
            config.nyuLimit = std::stoi(next());
        } else if (arg == "--no-nyu") {
            config.useNyu = false;
        } else if (arg == "--threshold-images") {
            config.thresholdImages = std::stoi(next());
        } else if (arg == "--convergence-images") {
            config.convergenceImages = std::stoi(next());
        } else if (arg == "--tau") {
            config.tau = std::stod(next());
        } else if (arg == "--tau-scale") {
            config.tauScale = std::stod(next());
        } else if (arg == "--sobel-support") {
            config.sobelSupport = std::stoi(next());
            if (config.sobelSupport != 3 && config.sobelSupport != 7) {
                std::cerr << "--sobel-support doit valoir 3 ou 7\n";
                return 1;
            }
        } else if (arg == "--tropical-variant") {
            config.tropicalVariant = next();
            if (config.tropicalVariant != "flat7"
                && config.tropicalVariant != "flat3"
                && config.tropicalVariant != "weighted7") {
                std::cerr << "--tropical-variant doit valoir flat7, flat3 ou weighted7\n";
                return 1;
            }
        } else if (arg == "--nms-radius") {
            config.nmsRadius = std::stoi(next());
            if (config.nmsRadius != 0 && config.nmsRadius != 1 && config.nmsRadius != 3) {
                std::cerr << "--nms-radius doit valoir 0, 1 ou 3\n";
                return 1;
            }
        } else if (arg == "--nyu-depth-threshold") {
            config.nyuDepthThreshold = std::stod(next());
        } else if (arg == "--seed-test-limit") {
            config.seedTestLimit = std::stoi(next());
        } else if (arg == "--seeds") {
            config.seeds.clear();
            std::stringstream ss(next());
            std::string token;
            while (std::getline(ss, token, ',')) {
                if (!token.empty())
                    config.seeds.push_back(static_cast<std::uint32_t>(std::stoul(token)));
            }
        } else if (arg == "--seed") {
            config.seeds.assign(1, static_cast<std::uint32_t>(std::stoul(next())));
        } else if (arg == "--quick") {
            quick = true;
        } else if (arg == "--verbose") {
            config.verbose = true;
        } else {
            std::cerr << "Option inconnue : " << arg << "\n";
            printUsage();
            return 1;
        }
    }

    if (quick) {
        config.trainSizes = {5, 10, 20, 40};
        config.positivesPerImage = 100;
        config.negativesPerImage = 100;
        config.poolPositivesPerImage = 200;
        config.poolNegativesPerImage = 200;
        config.maxEpochs = 120;
        config.evalEvery = 5;
        config.thresholdImages = 5;
        config.convergenceImages = 5;
        config.testCurveLimit = 10;
        config.testFinalLimit = 20;
        config.seedTestLimit = 10;
        config.seeds = {12345};
        config.nyuLimit = 5;
    }

    try {
        h3::runExperiment(config);
    } catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << "\n";
        return 1;
    }
    return 0;
}
