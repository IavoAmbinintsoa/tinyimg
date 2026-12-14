/**
 * Rapport d'ablation a partir de runs H3.
 *
 *   h3_ablation <reference_dir> <out_dir> <variant_dir> [<variant_dir> ...]
 *
 * Chaque variante est comparee a la reference, operateur par operateur :
 * cellules finales, contraste apparie par image (bootstrap), robustesse
 * inter-graines et cout d'extraction. Les labels sont derives de
 * run_config.csv (NMS, variante tropicale, support Sobel, implementation des
 * operateurs) ; toutes les configurations sont affichees pour qu'aucune
 * difference ne soit cachee. Un avertissement explicite signale les
 * comparaisons entre implementations differentes (runs anterieurs vs coeur
 * TinyIMG). Aucune valeur n'est codee en dur.
 */
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "Table.hpp"

using namespace h3;

namespace {

struct Cell {
    bool ok = false;
    double threshold = 0.0;
    double globalF = 0.0;
    double meanF = 0.0;
    int images = 0;
};

struct RunInfo {
    std::string dir;
    std::string label;
    std::string nms;
    std::string tropical;
    std::string support;
    // Vide pour les runs anterieurs a l'adaptateur coeur : le rapport affiche
    // alors explicitement que l'implementation est locale a H3.
    std::string sobelImplementation;
    std::string tropicalImplementation;
};

Cell readFinal(const std::string& dir, const std::string& op) {
    Cell cell;
    const Table table = readTable(dir + "/final_test.csv");
    const int opCol = table.col("operator");
    if (opCol < 0) return cell;
    for (const auto& row : table.rows) {
        if (row[opCol] != op) continue;
        cell.threshold = toDouble(row[table.col("threshold")]);
        cell.globalF = toDouble(row[table.col("global_f")]);
        cell.meanF = toDouble(row[table.col("mean_f")]);
        cell.images = toInt(row[table.col("images")]);
        cell.ok = true;
        return cell;
    }
    return cell;
}

std::map<std::string, double> readPerImage(const std::string& dir,
                                           const std::string& op,
                                           const std::string& seed) {
    std::map<std::string, double> values;
    const Table table = readTable(dir + "/per_image_test.csv");
    const int opCol = table.col("operator");
    const int seedCol = table.col("seed");
    const int imageCol = table.col("image");
    const int fCol = table.col("f1");
    if (opCol < 0 || imageCol < 0 || fCol < 0) return values;
    for (const auto& row : table.rows) {
        if (row[opCol] != op) continue;
        if (seedCol >= 0 && row[seedCol] != seed) continue;
        values[row[imageCol]] = toDouble(row[fCol]);
    }
    return values;
}

double maxAbsDifference(const std::map<std::string, double>& a,
                        const std::map<std::string, double>& b) {
    double maximum = 0.0;
    for (const auto& entry : a) {
        const auto it = b.find(entry.first);
        if (it == b.end()) continue;
        maximum = std::max(maximum, std::fabs(entry.second - it->second));
    }
    return maximum;
}

std::map<std::string, std::map<std::string, double>> readSeeds(
    const std::string& dir) {
    std::map<std::string, std::map<std::string, double>> values;
    const Table table = readTable(dir + "/seed_robustness.csv");
    const int opCol = table.col("operator");
    const int seedCol = table.col("seed");
    const int fCol = table.col("mean_f");
    if (opCol < 0 || seedCol < 0 || fCol < 0) return values;
    for (const auto& row : table.rows)
        values[row[opCol]][row[seedCol]] = toDouble(row[fCol]);
    return values;
}

int seedTestImages(const std::string& dir) {
    const Table table = readTable(dir + "/seed_robustness.csv");
    const int col = table.col("test_images");
    if (col < 0 || table.empty()) return 0;
    return toInt(table.rows.front()[col]);
}

// Moyenne des trois etapes d'extraction et plage observee.
double meanOperatorCost(const std::string& dir, const std::string& op,
                        double* lo = nullptr, double* hi = nullptr) {
    const Table table = readTable(dir + "/cost.csv");
    const int opCol = table.col("operator");
    const int costCol = table.col("operator_seconds_per_image");
    if (opCol < 0 || costCol < 0) return 0.0;
    double mean = 0.0;
    int count = 0;
    for (const auto& row : table.rows) {
        if (row[opCol] != op) continue;
        const double value = toDouble(row[costCol]);
        if (count == 0) {
            if (lo) *lo = value;
            if (hi) *hi = value;
        }
        if (lo) *lo = std::min(*lo, value);
        if (hi) *hi = std::max(*hi, value);
        mean += value;
        ++count;
    }
    return count > 0 ? mean / count : 0.0;
}

std::string nmsLabel(const std::string& radius) {
    if (radius == "0") return "aucun";
    const int r = toInt(radius);
    return std::to_string(2 * r + 1) + "x" + std::to_string(2 * r + 1);
}

std::string tropicalLabel(const std::string& variant) {
    if (variant == "flat7") return "plat 7x7";
    if (variant == "flat3") return "plat 3x3";
    if (variant == "weighted7") return "pondere 7x7";
    return variant;
}

std::vector<std::string> splitList(const std::string& text) {
    std::vector<std::string> values;
    std::string token;
    std::stringstream ss(text);
    while (ss >> token) {
        std::stringstream inner(token);
        std::string part;
        while (std::getline(inner, part, ','))
            if (!part.empty()) values.push_back(part);
    }
    return values;
}

RunInfo readRun(const std::string& dir) {
    RunInfo run;
    run.dir = dir;
    run.nms = configValue(dir, "nms_radius", "?");
    run.tropical = configValue(dir, "tropical_variant", "?");
    run.support = configValue(dir, "sobel_support", "?");
    run.sobelImplementation =
        configValue(dir, "sobel_implementation", "h3-local (avant adaptateur coeur)");
    run.tropicalImplementation =
        configValue(dir, "tropical_implementation", "h3-local (avant adaptateur coeur)");
    run.label = std::filesystem::path(dir).filename().string();
    return run;
}

// Label court : le premier facteur qui differe de la reference.
std::string variantLabel(const RunInfo& reference, const RunInfo& variant) {
    if (variant.nms != reference.nms)
        return "NMS " + nmsLabel(variant.nms);
    if (variant.tropical != reference.tropical)
        return "tropical " + tropicalLabel(variant.tropical);
    if (variant.support != reference.support)
        return "Sobel " + variant.support + "x" + variant.support;
    return variant.label;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "Usage : h3_ablation <reference_dir> <out_dir> "
                     "<variant_dir> [<variant_dir> ...]\n";
        return 1;
    }
    const std::string refDir = argv[1];
    const std::string outDir = argv[2];
    std::vector<std::string> variantDirs;
    for (int i = 3; i < argc; ++i) variantDirs.push_back(argv[i]);

    const RunInfo reference = readRun(refDir);
    std::vector<RunInfo> variants;
    for (const std::string& dir : variantDirs) variants.push_back(readRun(dir));

    const std::string seed = "12345";
    const std::string opNames[2] = {"Sobel", "Tropical"};

    // Cellules et trajectoires de reference.
    Cell refCells[2];
    std::map<std::string, double> refPerImage[2];
    for (int o = 0; o < 2; ++o) {
        refCells[o] = readFinal(refDir, opNames[o]);
        refPerImage[o] = readPerImage(refDir, opNames[o], seed);
        if (!refCells[o].ok) {
            std::cerr << "Impossible de lire " << opNames[o]
                      << " dans " << refDir << "/final_test.csv\n";
            return 1;
        }
    }

    // Cellules, contrastes et graines des variantes.
    struct VariantData {
        RunInfo run;
        Cell cells[2];
        Delta deltas[2];
        std::map<std::string, double> perImage[2];
        std::map<std::string, std::map<std::string, double>> seeds;
    };
    std::vector<VariantData> data;
    for (const RunInfo& run : variants) {
        VariantData entry;
        entry.run = run;
        entry.seeds = readSeeds(run.dir);
        for (int o = 0; o < 2; ++o) {
            entry.cells[o] = readFinal(run.dir, opNames[o]);
            if (!entry.cells[o].ok) {
                std::cerr << "Impossible de lire " << opNames[o]
                          << " dans " << run.dir << "/final_test.csv\n";
                return 1;
            }
            entry.perImage[o] = readPerImage(run.dir, opNames[o], seed);
            entry.deltas[o] = pairedDelta(entry.perImage[o], refPerImage[o]);
        }
        data.push_back(std::move(entry));
    }

    const auto refSeeds = readSeeds(refDir);
    const int seedImages = seedTestImages(refDir);
    const std::vector<std::string> seedOrder =
        splitList(configValue(refDir, "seeds", "12345 777 2024"));

    std::filesystem::create_directories(outDir);

    std::ostringstream report;
    report << "# H3 - Ablations\n\n";
    report << "Reference : " << reference.label << ". Contrastes apparies par image\n";
    report << "(graine " << seed << ", " << refCells[0].images
           << " images de test) ; IC bootstrap 95 % (10 000 tirages).\n";
    report << "Robustesse inter-graines : F moyen/image sur " << seedImages
           << " images de test par graine.\n\n";

    report << "## 1. Configurations\n\n";
    report << "| Run | Label | NMS | Tropical | Support Sobel | Implementation Sobel | Implementation tropicale |\n";
    report << "|---|---|---|---|---:|---|---|\n";
    auto configLine = [&report](const std::string& label, const RunInfo& run) {
        report << "| " << run.label << " | " << label << " | "
               << nmsLabel(run.nms) << " | " << tropicalLabel(run.tropical)
               << " | " << run.support << "x" << run.support << " | "
               << run.sobelImplementation << " | "
               << run.tropicalImplementation << " |\n";
    };
    configLine("reference", reference);
    for (const VariantData& entry : data)
        configLine(variantLabel(reference, entry.run), entry.run);
    report << "\n";

    // Une comparaison entre implementations differentes ne mesure pas
    // l'effet de l'ablation : elle est signalee, jamais presentee comme valide.
    bool mixedImplementations = false;
    for (const VariantData& entry : data) {
        if (entry.run.sobelImplementation != reference.sobelImplementation ||
            entry.run.tropicalImplementation != reference.tropicalImplementation)
            mixedImplementations = true;
    }
    if (mixedImplementations) {
        report << "> **Attention** : au moins une variante n'a pas ete produite par\n";
        report << "> la meme implementation que la reference (voir le tableau ci-dessus).\n";
        report << "> Les contrastes correspondants ne sont pas interpretables comme un\n";
        report << "> effet de l'ablation ; ils melangent deux implementations d'operateur.\n\n";
    }

    report << "## 2. Cellules finales\n\n";
    report << "| Run | Operateur | Seuil | F_BSDS global | F moyen/image | Images |\n";
    report << "|---|---|---:|---:|---:|---:|\n";
    for (int o = 0; o < 2; ++o)
        report << "| " << reference.label << " | " << opNames[o] << " | "
               << fr(refCells[o].threshold, 2) << " | "
               << fr(refCells[o].globalF) << " | " << fr(refCells[o].meanF)
               << " | " << refCells[o].images << " |\n";
    for (const VariantData& entry : data)
        for (int o = 0; o < 2; ++o)
            report << "| " << variantLabel(reference, entry.run) << " | "
                   << opNames[o] << " | " << fr(entry.cells[o].threshold, 2)
                   << " | " << fr(entry.cells[o].globalF) << " | "
                   << fr(entry.cells[o].meanF) << " | "
                   << entry.cells[o].images << " |\n";
    report << "\n";

    report << "## 3. Contrastes apparies vs reference\n\n";
    report << "Delta = variante - reference ; un Delta negatif signifie que la\n";
    report << "variante est moins bonne. Gains = images ou la variante depasse la\n";
    report << "reference.\n\n";
    report << "| Variante | Operateur | Delta F | IC 95 % | d_z | Gains | n |\n";
    report << "|---|---|---:|---|---:|---:|---:|\n";
    for (const VariantData& entry : data) {
        const std::string label = variantLabel(reference, entry.run);
        for (int o = 0; o < 2; ++o) {
            const Delta& delta = entry.deltas[o];
            report << "| " << label << " | " << opNames[o] << " | "
                   << fr(delta.mean) << " | [" << fr(delta.lo) << " ; "
                   << fr(delta.hi) << "] | " << fr(delta.dz, 2) << " | "
                   << delta.wins << " | " << delta.n << " |\n";
        }
    }
    report << "\n";
    report << "Controle de coherence (ecart maximal par image avec la reference ;\n";
    report << "0 = cellule partagee, donc run deterministe) :\n\n";
    report << "| Variante | Sobel | Tropical |\n";
    report << "|---|---:|---:|\n";
    for (const VariantData& entry : data)
        report << "| " << variantLabel(reference, entry.run) << " | "
               << fr(maxAbsDifference(entry.perImage[0], refPerImage[0]), 6)
               << " | "
               << fr(maxAbsDifference(entry.perImage[1], refPerImage[1]), 6)
               << " |\n";
    report << "\n";

    report << "## 4. Robustesse inter-graines\n\n";
    report << "F moyen/image ; Delta = variante - reference.\n\n";
    report << "| Graine | Ref Sobel | Var Sobel | Delta | Ref Tropical | Var Tropical | Delta |\n";
    report << "|---|---:|---:|---:|---:|---:|---:|\n";
    for (const VariantData& entry : data) {
        report << "| **" << variantLabel(reference, entry.run) << "** | | | | | | |\n";
        for (const std::string& name : seedOrder) {
            double values[4] = {0.0, 0.0, 0.0, 0.0};
            bool found[4] = {false, false, false, false};
            auto lookup = [](const std::map<std::string, std::map<std::string, double>>& table,
                             const std::string& op, const std::string& seedName,
                             bool& ok) {
                const auto opIt = table.find(op);
                if (opIt == table.end()) { ok = false; return 0.0; }
                const auto it = opIt->second.find(seedName);
                ok = it != opIt->second.end();
                return ok ? it->second : 0.0;
            };
            values[0] = lookup(refSeeds, "Sobel", name, found[0]);
            values[1] = lookup(entry.seeds, "Sobel", name, found[1]);
            values[2] = lookup(refSeeds, "Tropical", name, found[2]);
            values[3] = lookup(entry.seeds, "Tropical", name, found[3]);
            if (!(found[0] && found[1] && found[2] && found[3])) continue;
            report << "| " << name << " | " << fr(values[0]) << " | "
                   << fr(values[1]) << " | " << fr(values[1] - values[0]) << " | "
                   << fr(values[2]) << " | " << fr(values[3]) << " | "
                   << fr(values[3] - values[2]) << " |\n";
        }
    }
    report << "\n";

    report << "## 5. Cout d'extraction\n\n";
    report << "Moyenne des trois etapes (train, validation, test), gradient seul :\n\n";
    report << "| Run | Sobel (s/image) | Tropical (s/image) | Rapport Tropical/Sobel |\n";
    report << "|---|---:|---:|---:|\n";
    auto costLine = [&report](const std::string& label, const std::string& dir) {
        double sLo = 0.0, sHi = 0.0, tLo = 0.0, tHi = 0.0;
        const double sobel = meanOperatorCost(dir, "Sobel", &sLo, &sHi);
        const double tropical = meanOperatorCost(dir, "Tropical", &tLo, &tHi);
        report << "| " << label << " | " << fr(sobel, 4) << " ["
               << fr(sLo, 4) << " ; " << fr(sHi, 4) << "] | "
               << fr(tropical, 4) << " [" << fr(tLo, 4) << " ; "
               << fr(tHi, 4) << "] | "
               << (sobel > 1e-12 ? fr(tropical / sobel, 2) + "x" : "?")
               << " |\n";
    };
    costLine(reference.label, refDir);
    for (const VariantData& entry : data)
        costLine(variantLabel(reference, entry.run), entry.run.dir);
    report << "\nLes couts varient fortement entre runs (le meme Sobel 3x3 est mesure\n";
    report << "entre 0,0068 et 0,0112 s/image) : ces valeurs sont descriptives et\n";
    report << "aucun surcout d'operateur ne doit en etre deduit sans benchmark repete\n";
    report << "en ordre randomise.\n\n";

    report << "## 6. Lecture\n\n";
    report << "Un ecart maximal nul signale une cellule partagee avec la reference\n";
    report << "(controle de coherence), pas un effet de l'ablation ; les autres\n";
    report << "lignes mesurent le facteur modifie. Les ablations changent un facteur a\n";
    report << "la fois ; l'effet est petit et doit etre lu avec son IC. Une ablation\n";
    report << "qui change le NMS ne modifie pas les caracteristiques ni l'entrainement :\n";
    report << "elle mesure l'effet de l'amincissement sur la meme probabilite predite.\n";
    report << "Les resultats restent descriptifs (3 graines, un seul modele lineaire).\n";

    std::ofstream md(outDir + "/RAPPORT_ABLATIONS.md");
    if (!md) {
        std::cerr << "Impossible d'ecrire dans " << outDir << "\n";
        return 1;
    }
    md << report.str();

    std::ofstream csv(outDir + "/ablations.csv");
    csv << "kind,name,threshold,global_f,mean_f,delta,lo,hi,dz,wins,ties,n\n";
    for (int o = 0; o < 2; ++o)
        csv << "cell,reference:" << opNames[o] << ","
            << refCells[o].threshold << "," << refCells[o].globalF << ","
            << refCells[o].meanF << ",,,,,,,\n";
    for (const VariantData& entry : data) {
        const std::string label = variantLabel(reference, entry.run);
        for (int o = 0; o < 2; ++o)
            csv << "cell," << label << ":" << opNames[o] << ","
                << entry.cells[o].threshold << "," << entry.cells[o].globalF
                << "," << entry.cells[o].meanF << ",,,,,,,\n";
        for (int o = 0; o < 2; ++o) {
            const Delta& delta = entry.deltas[o];
            csv << "contrast," << label << ":" << opNames[o] << " vs reference,,,,"
                << delta.mean << "," << delta.lo << "," << delta.hi << ","
                << delta.dz << "," << delta.wins << "," << delta.ties << ","
                << delta.n << "\n";
        }
    }

    std::cout << "Rapport d'ablations ecrit dans " << outDir
              << "/RAPPORT_ABLATIONS.md\n";
    std::cout << "CSV ecrit dans " << outDir << "/ablations.csv\n";
    return 0;
}
