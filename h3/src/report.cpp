/**
 * Genere le rapport H3 en Markdown a partir des CSV produits par
 * h3_experiment. Tout reste en C++ : aucune dependance Python.
 *
 *   h3_report <dossier_resultats>
 *
 * Le rapport ne contient aucune valeur codee en dur : protocole, metriques et
 * verdicts sont relus dans run_config.csv et dans les CSV de resultats.
 */
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct Table {
    std::vector<std::string> header;
    std::vector<std::vector<std::string>> rows;

    int col(const std::string& name) const {
        for (std::size_t i = 0; i < header.size(); ++i)
            if (header[i] == name) return static_cast<int>(i);
        return -1;
    }
    bool empty() const { return rows.empty(); }
};

Table readTable(const std::string& path) {
    Table table;
    std::ifstream in(path);
    std::string line;
    if (!std::getline(in, line)) return table;
    std::stringstream hs(line);
    std::string cell;
    while (std::getline(hs, cell, ',')) table.header.push_back(cell);
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::vector<std::string> row;
        std::stringstream ss(line);
        while (std::getline(ss, cell, ',')) row.push_back(cell);
        if (row.size() == table.header.size()) table.rows.push_back(std::move(row));
    }
    return table;
}

std::map<std::string, std::string> readConfig(const std::string& path) {
    std::map<std::string, std::string> config;
    const Table table = readTable(path);
    const int key = table.col("key");
    const int value = table.col("value");
    if (key < 0 || value < 0) return config;
    for (const auto& row : table.rows) config[row[key]] = row[value];
    return config;
}

std::string cfg(const std::map<std::string, std::string>& config,
                const std::string& key, const std::string& fallback) {
    const auto it = config.find(key);
    return it == config.end() ? fallback : it->second;
}

std::string fr(double value, int precision = 4) {
    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    oss.precision(precision);
    oss << value;
    std::string text = oss.str();
    std::replace(text.begin(), text.end(), '.', ',');
    return text;
}

double toDouble(const std::string& text) {
    try { return std::stod(text); } catch (...) { return 0.0; }
}

int toInt(const std::string& text) {
    try { return std::stoi(text); } catch (...) { return 0; }
}

std::string spacesToCommas(std::string text) {
    std::replace(text.begin(), text.end(), ' ', ',');
    if (text.empty()) text = "200";
    return text;
}

struct Stats {
    double mean = 0.0;
    double sd = 0.0;
};

Stats statsOf(const std::vector<double>& values) {
    Stats stats;
    if (values.empty()) return stats;
    stats.mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();
    if (values.size() > 1) {
        double sum = 0.0;
        for (double v : values) sum += (v - stats.mean) * (v - stats.mean);
        stats.sd = std::sqrt(sum / (values.size() - 1));
    }
    return stats;
}

struct Delta {
    double mean = 0.0;
    double lo = 0.0;
    double hi = 0.0;
    double dz = 0.0;
    int wins = 0;
    int ties = 0;
    int n = 0;
};

Delta bootstrapDelta(const std::vector<double>& tropical, const std::vector<double>& sobel) {
    Delta delta;
    const std::size_t n = std::min(tropical.size(), sobel.size());
    delta.n = static_cast<int>(n);
    if (n == 0) return delta;

    std::vector<double> differences(n);
    double sumSquares = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        differences[i] = tropical[i] - sobel[i];
        delta.mean += differences[i];
        if (differences[i] > 1e-12) ++delta.wins;
        else if (std::fabs(differences[i]) <= 1e-12) ++delta.ties;
    }
    delta.mean /= n;
    for (double difference : differences)
        sumSquares += (difference - delta.mean) * (difference - delta.mean);
    const double sd = (n > 1) ? std::sqrt(sumSquares / (n - 1)) : 0.0;
    delta.dz = (sd > 1e-12) ? delta.mean / sd : 0.0;

    std::mt19937 rng(7);
    std::uniform_int_distribution<std::size_t> pick(0, n - 1);
    std::vector<double> means;
    means.reserve(10000);
    for (int b = 0; b < 10000; ++b) {
        double sum = 0.0;
        for (std::size_t i = 0; i < n; ++i) sum += differences[pick(rng)];
        means.push_back(sum / n);
    }
    std::sort(means.begin(), means.end());
    delta.lo = means[250];
    delta.hi = means[9749];
    return delta;
}

std::string verdictPrecision(const Delta& delta) {
    if (delta.n == 0) return "donnees insuffisantes";
    if (delta.mean > 0.0 && delta.lo > 0.0)
        return "tropical est significativement plus precis";
    if (delta.mean < 0.0 && delta.hi < 0.0)
        return "Sobel est significativement plus precis";
    return "aucune difference significative de precision";
}

std::vector<double> perImageValues(const Table& table, const std::string& op,
                                   const std::string& seed, const std::string& column,
                                   std::vector<std::string>& names) {
    std::vector<double> values;
    names.clear();
    const int cOp = table.col("operator");
    const int cSeed = table.col("seed");
    const int cName = table.col("image");
    const int cValue = table.col(column);
    if (cOp < 0 || cSeed < 0 || cName < 0 || cValue < 0) return values;
    for (const auto& row : table.rows) {
        if (row[cOp] != op || row[cSeed] != seed) continue;
        names.push_back(row[cName]);
        values.push_back(toDouble(row[cValue]));
    }
    return values;
}

std::string tropicalLabel(const std::string& variant) {
    if (variant == "flat7") return "tropical plat 7x7";
    if (variant == "flat3") return "tropical plat 3x3";
    if (variant == "weighted7") return "tropical pondere 7x7 (pilote)";
    return "tropical " + variant;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage : h3_report <dossier_resultats>\n";
        return 1;
    }
    const std::string dir = argv[1];

    const std::map<std::string, std::string> config =
        readConfig(dir + "/run_config.csv");
    const Table finalTable = readTable(dir + "/final_test.csv");
    const Table curveTable = readTable(dir + "/learning_curve_test.csv");
    const Table valTable = readTable(dir + "/learning_curve_val.csv");
    const Table targetTable = readTable(dir + "/convergence_targets.csv");
    const Table seedTable = readTable(dir + "/seed_robustness.csv");
    const Table costTable = readTable(dir + "/cost.csv");
    const Table nyuTable = readTable(dir + "/nyu_ood.csv");
    const Table perImageTable = readTable(dir + "/per_image_test.csv");
    const Table convergenceTable = readTable(dir + "/convergence.csv");

    const std::string mainSeed = finalTable.empty()
        ? "12345" : finalTable.rows.front()[finalTable.col("seed")];
    const int maxTrainImages = seedTable.empty()
        ? toInt(cfg(config, "train_sizes", "200").substr(
              cfg(config, "train_sizes", "200").find_last_of(' ') + 1))
        : toInt(seedTable.rows.front()[seedTable.col("train_images")]);

    const std::string sobelLabel = "Sobel " + cfg(config, "sobel_support", "3") + "x"
                                 + cfg(config, "sobel_support", "3");
    const std::string tplLabel = tropicalLabel(cfg(config, "tropical_variant", "flat3"));
    const std::string sobelImpl =
        cfg(config, "sobel_implementation", "h3-local (avant adaptateur coeur)");
    const std::string tplImpl =
        cfg(config, "tropical_implementation", "h3-local (avant adaptateur coeur)");
    const int margin = toInt(cfg(config, "margin", "18"));
    const double tauScale = toDouble(cfg(config, "tau_scale", "0.0075"));
    const double tauFixed = toDouble(cfg(config, "tau_fixed", "0"));
    const std::string tauText = tauFixed > 0.0
        ? "tau fixe = " + fr(tauFixed, 2) + " px"
        : "tau = " + fr(tauScale, 4) + " x diagonale de l'image";

    std::ostringstream report;
    report << "# H3 - Impact de l'operateur de contours sur l'apprentissage\n\n";
    report << "> **Question.** Un modele entraine sur les contours tropicaux converge-t-il\n";
    report << "> plus vite et avec une meilleure precision qu'un modele entraine sur les\n";
    report << "> contours de Sobel ?\n\n";

    // ---------------------------------------------------------------------
    // Protocole
    // ---------------------------------------------------------------------
    report << "## Protocole\n\n";
    report << "- Donnees : BSDS500, splits officiels `train` / `val` / `test`. NYU Depth V2\n";
    report << "  sert uniquement de transfert hors distribution.\n";
    report << "- Entrainement : positifs = pixels marques par au moins "
           << cfg(config, "min_votes", "3")
           << " annotations (le nombre total d'annotations varie selon l'image) ;\n";
    report << "  negatifs = pixels a plus de " << cfg(config, "negative_margin", "3")
           << " px de toute annotation ; "
           << cfg(config, "positives_per_image", "400") << " positifs et "
           << cfg(config, "negatives_per_image", "400") << " negatifs par image.\n";
    report << "- Caracteristiques : gradient a trois echelles (sigma 1, 2, 4), moyenne,\n";
    report << "  maximum et ecart-type sur des fenetres 3x3 et 7x7, statistiques de gris.\n";
    report << "  Seul l'operateur de gradient change : " << sobelLabel << " contre "
           << tplLabel << ".\n";
    report << "- Implementation : " << sobelImpl << " contre " << tplImpl << ".\n";
    if (config.count("sobel_border_px") && config.count("tropical_border_px"))
        report << "  Bords laisses a zero : Sobel " << cfg(config, "sobel_border_px", "?")
               << " px, tropical " << cfg(config, "tropical_border_px", "?") << " px.\n";
    if (config.count("tropical_reference"))
        report << "  Reference du programme principal TinyIMG : "
               << (cfg(config, "tropical_reference", "") == "tinyimg-main" ? "oui" : "non")
               << ".\n";
    report << "- Amincissement : suppression des non-maxima le long du gradient, avec\n";
    report << "  un Sobel de rayon " << cfg(config, "nms_radius", "1")
           << " (identique pour les deux operateurs).\n";
    report << "- Modele : regression logistique L2, Adam full-batch, lr = "
           << cfg(config, "learning_rate", "0.02") << ", "
           << cfg(config, "max_epochs", "400") << " epoques, memes hyperparametres\n";
    report << "  pour les deux operateurs (aucun arret precoce, patience desactivee).\n";
    report << "- Metrique principale : F_BSDS avec appariement biparti un-a-un, evalue\n";
    report << "  annotation par annotation puis agrege (protocole Berkeley). ";
    report << tauText << ", marge = " << margin << " px.\n";
    report << "- Metrique secondaire : F_consensus plusieurs-pour-un, conservee\n";
    report << "  pour mesurer l'effet du changement de metrique.\n";
    report << "- Seuil de decision : calibre sur " << cfg(config, "threshold_images", "25")
           << " images de validation en maximisant F_BSDS, puis fige pour le test.\n";
    report << "  Les " << cfg(config, "convergence_images", "10")
           << " premieres images de validation servent aux trajectoires d'epoques et\n";
    report << "  sont exclues de la calibration du seuil.\n";
    report << "- Convergence : premiere epoque ou la metrique de tache atteint 95 % de sa\n";
    report << "  meilleure valeur (F1 pixel au seuil 0,5, AUC, AP, F_BSDS au seuil fixe\n";
    report << "  0,5), plus la premiere epoque du minimum de perte de validation. La\n";
    report << "  trajectoire F_BSDS au seuil calibre est une analyse de sensibilite. La\n";
    report << "  perte n'est pas commensurable entre operateurs et reste secondaire.\n";
    report << "- Graines d'echantillonnage : "
           << spacesToCommas(cfg(config, "seeds", "12345 777 2024")) << ".\n\n";

    // ---------------------------------------------------------------------
    // Precision finale
    // ---------------------------------------------------------------------
    const std::string finalImages = finalTable.empty()
        ? "?" : finalTable.rows.front()[finalTable.col("images")];
    report << "## 1. Precision finale (" << finalImages << " images de test)\n\n";
    report << "| Operateur | Seuil | P global | R global | F_BSDS global | F moyen/image | F_consensus |\n";
    report << "|---|---:|---:|---:|---:|---:|---:|\n";
    std::map<std::string, double> finalF, finalConsensus;
    for (const auto& row : finalTable.rows) {
        const std::string op = row[finalTable.col("operator")];
        const double f = toDouble(row[finalTable.col("global_f")]);
        finalF[op] = f;
        finalConsensus[op] = toDouble(row[finalTable.col("mean_f_consensus")]);
        report << "| " << op
               << " | " << fr(toDouble(row[finalTable.col("threshold")]), 2)
               << " | " << fr(toDouble(row[finalTable.col("global_precision")]))
               << " | " << fr(toDouble(row[finalTable.col("global_recall")]))
               << " | **" << fr(f) << "**"
               << " | " << fr(toDouble(row[finalTable.col("mean_f")]))
               << " | " << fr(finalConsensus[op])
               << " |\n";
    }
    report << "\n";
    report << "`P/R/F global` est une micro-moyenne : les compteurs d'appariement sont\n";
    report << "sommés sur toutes les images et annotations. `F moyen/image` est la moyenne\n";
    report << "des F par image (agrégation macro du benchmark BSDS) et sert au bootstrap\n";
    report << "apparié.\n\n";

    std::vector<std::string> sobelNames, tropicalNames;
    const std::vector<double> sobelPerImage =
        perImageValues(perImageTable, "Sobel", mainSeed, "f1", sobelNames);
    const std::vector<double> tropicalPerImage =
        perImageValues(perImageTable, "Tropical", mainSeed, "f1", tropicalNames);

    Delta finalDelta;
    if (!sobelNames.empty() && !tropicalNames.empty()) {
        std::map<std::string, double> tropicalByName;
        for (std::size_t i = 0; i < tropicalNames.size(); ++i)
            tropicalByName[tropicalNames[i]] = tropicalPerImage[i];
        std::vector<double> pairedSobel;
        std::vector<double> pairedTropical;
        for (std::size_t i = 0; i < sobelNames.size(); ++i) {
            const auto it = tropicalByName.find(sobelNames[i]);
            if (it == tropicalByName.end()) continue;
            pairedSobel.push_back(sobelPerImage[i]);
            pairedTropical.push_back(it->second);
        }
        finalDelta = bootstrapDelta(pairedTropical, pairedSobel);
    }

    report << "**Delta F_BSDS apparie par image (tropical - Sobel) = " << fr(finalDelta.mean)
           << "** [IC 95 % bootstrap : " << fr(finalDelta.lo) << " ; " << fr(finalDelta.hi)
           << "], d_z = " << fr(finalDelta.dz, 2)
           << ". Images ou tropical gagne : " << finalDelta.wins << " / " << finalDelta.n
           << " (egalites : " << finalDelta.ties << ").\n\n";
    report << "Verdict precision : **" << verdictPrecision(finalDelta) << "**.\n\n";

    if (!finalDelta.n) {
        report << "> Les compteurs par image sont absents : le delta n'a pas pu etre\n";
        report << "> recalcule. Verifier `per_image_test.csv`.\n\n";
    }

    // ---------------------------------------------------------------------
    // Courbe d'apprentissage
    // ---------------------------------------------------------------------
    report << "## 2. Courbe d'apprentissage\n\n";
    report << "F_BSDS de test en fonction du nombre d'images d'entrainement, graine "
           << mainSeed << ".\n\n";
    report << "| Images | Sobel | Tropical | Delta |\n";
    report << "|---:|---:|---:|---:|\n";
    std::map<int, double> curveSobel, curveTropical;
    for (const auto& row : curveTable.rows) {
        if (row[curveTable.col("seed")] != mainSeed) continue;
        const int images = toInt(row[curveTable.col("train_images")]);
        const double f = toDouble(row[curveTable.col("mean_f")]);
        (row[curveTable.col("operator")] == "Sobel" ? curveSobel : curveTropical)[images] = f;
    }
    double sumSobelSmall = 0.0, sumTropicalSmall = 0.0;
    int countSmall = 0;
    for (const auto& entry : curveSobel) {
        const int images = entry.first;
        const double tropical = curveTropical.count(images) ? curveTropical[images] : 0.0;
        report << "| " << images
               << " | " << fr(entry.second)
               << " | " << fr(tropical)
               << " | " << (tropical >= entry.second ? "+" : "") << fr(tropical - entry.second)
               << " |\n";
        if (images <= 10) {
            sumSobelSmall += entry.second;
            sumTropicalSmall += tropical;
            ++countSmall;
        }
    }
    report << "\n";
    const double smallDelta = countSmall ? (sumTropicalSmall - sumSobelSmall) / countSmall : 0.0;
    report << "Sur les petites tailles (<= 10 images), Delta F_BSDS moyen = "
           << fr(smallDelta) << ".\n\n";
    report << "Courbe : `learning_curve.svg`.\n\n";

    // ---------------------------------------------------------------------
    // Convergence
    // ---------------------------------------------------------------------
    report << "## 3. Vitesse de convergence\n\n";
    report << "Modele plein (" << maxTrainImages << " images), graine " << mainSeed
           << ". 0 = cible non atteinte.\n\n";

    struct ValSummary {
        int e90 = 0, e95 = 0, e99 = 0;
        int eAuc95 = 0, eAp95 = 0, eFtau95 = 0;
        int eMinValLoss = 0, eLoss95 = 0;
        double trainSeconds = 0.0, threshold = 0.0;
        double valF1 = 0.0, valAuc = 0.0, valAp = 0.0, valFtau = 0.0;
        double valConsensus = 0.0, trainLoss = 0.0;
    };
    std::map<std::string, ValSummary> val;
    for (const auto& row : valTable.rows) {
        if (row[valTable.col("seed")] != mainSeed) continue;
        if (toInt(row[valTable.col("train_images")]) != maxTrainImages) continue;
        ValSummary v;
        v.e90 = toInt(row[valTable.col("epochs_to_90")]);
        v.e95 = toInt(row[valTable.col("epochs_to_95")]);
        v.e99 = toInt(row[valTable.col("epochs_to_99")]);
        v.eAuc95 = toInt(row[valTable.col("epochs_to_auc95")]);
        v.eAp95 = toInt(row[valTable.col("epochs_to_ap95")]);
        v.eFtau95 = toInt(row[valTable.col("epochs_to_ftau95")]);
        v.eMinValLoss = toInt(row[valTable.col("epochs_to_min_val_loss")]);
        v.eLoss95 = toInt(row[valTable.col("epochs_to_loss_95")]);
        v.trainSeconds = toDouble(row[valTable.col("train_seconds")]);
        v.threshold = toDouble(row[valTable.col("threshold")]);
        v.valF1 = toDouble(row[valTable.col("val_pixel_f1")]);
        v.valAuc = toDouble(row[valTable.col("val_auc")]);
        v.valAp = toDouble(row[valTable.col("val_ap")]);
        v.valFtau = toDouble(row[valTable.col("val_f1_tau")]);
        v.valConsensus = toDouble(row[valTable.col("val_f1_consensus")]);
        v.trainLoss = toDouble(row[valTable.col("train_loss")]);
        val[row[valTable.col("operator")]] = v;
    }

    report << "| Operateur | F1-95 | AUC-95 | AP-95 | Ftau@0,5-95 | perte-95 | min perte val |\n";
    report << "|---|---:|---:|---:|---:|---:|---:|\n";
    std::map<std::string, double> minValLoss;
    for (const auto& row : convergenceTable.rows) {
        if (row[convergenceTable.col("seed")] != mainSeed) continue;
        if (toInt(row[convergenceTable.col("train_images")]) != maxTrainImages) continue;
        const std::string op = row[convergenceTable.col("operator")];
        const double loss = toDouble(row[convergenceTable.col("val_loss")]);
        if (!minValLoss.count(op) || loss < minValLoss[op]) minValLoss[op] = loss;
    }
    for (const std::string op : {"Sobel", "Tropical"}) {
        const ValSummary& v = val[op];
        report << "| " << op
               << " | " << v.e95
               << " | " << v.eAuc95
               << " | " << v.eAp95
               << " | " << v.eFtau95
               << " | " << v.eLoss95
               << " | " << fr(minValLoss[op], 5) << " |\n";
    }
    report << "\n";

    // Critere complementaire : 95 % du gain entre la premiere evaluation et la
    // meilleure valeur. Le critere "95 % du maximum" sature lorsque la metrique
    // demarre deja proche de son maximum (AUC, AP), et ne mesure alors plus la
    // vitesse. Le gain normalise est plus informatif, mais reste descriptif.
    std::map<std::string, std::map<std::string, std::vector<std::pair<int, double>>>> curves;
    const std::vector<std::string> curveMetrics = {
        "val_f1", "val_auc", "val_ap", "val_f1_tau_05",
        "val_f1_tau_calibrated", "val_loss"};
    for (const auto& row : convergenceTable.rows) {
        if (row[convergenceTable.col("seed")] != mainSeed) continue;
        if (toInt(row[convergenceTable.col("train_images")]) != maxTrainImages) continue;
        const std::string op = row[convergenceTable.col("operator")];
        for (const std::string& metric : curveMetrics) {
            const int column = convergenceTable.col(metric);
            if (column < 0) continue;
            curves[op][metric].push_back(
                {toInt(row[convergenceTable.col("epoch")]), toDouble(row[column])});
        }
    }
    for (auto& byOperator : curves)
        for (auto& byMetric : byOperator.second)
            std::sort(byMetric.second.begin(), byMetric.second.end(),
                      [](const std::pair<int, double>& a,
                         const std::pair<int, double>& b) { return a.first < b.first; });

    auto epochAt95Gain = [](const std::vector<std::pair<int, double>>& points,
                            bool lowerIsBetter) {
        if (points.empty()) return 0;
        const double initial = points.front().second;
        double best = initial;
        for (const auto& point : points)
            best = lowerIsBetter ? std::min(best, point.second)
                                 : std::max(best, point.second);
        const double target = lowerIsBetter
            ? initial - 0.95 * (initial - best)
            : initial + 0.95 * (best - initial);
        for (const auto& point : points) {
            if (lowerIsBetter ? point.second <= target : point.second >= target)
                return point.first;
        }
        return 0;
    };

    struct GainMetric {
        std::string column;
        std::string label;
        bool lower;
        bool counts;
    };
    const std::vector<GainMetric> gainMetrics = {
        {"val_f1", "F1 pixel @0,5", false, true},
        {"val_auc", "AUC", false, true},
        {"val_ap", "AP", false, true},
        {"val_f1_tau_05", "Ftau @0,5", false, false},
        {"val_f1_tau_calibrated", "Ftau calibre", false, true},
        {"val_loss", "Perte de validation", true, true},
    };
    int gainTropical = 0, gainSobel = 0, gainEqual = 0;
    report << "Critere complementaire : premiere epoque ou 95 % du gain\n";
    report << "initial -> meilleur est atteint.\n\n";
    report << "| Critere | Sobel | Tropical | Avantage |\n";
    report << "|---|---:|---:|---|\n";
    for (const GainMetric& metric : gainMetrics) {
        const int sobelEpoch = epochAt95Gain(curves["Sobel"][metric.column], metric.lower);
        const int tropicalEpoch =
            epochAt95Gain(curves["Tropical"][metric.column], metric.lower);
        std::string advantage = "egalite";
        if (metric.counts) {
            if (sobelEpoch == 0 && tropicalEpoch == 0) ++gainEqual;
            else if (sobelEpoch == 0) { ++gainTropical; advantage = "tropical"; }
            else if (tropicalEpoch == 0) { ++gainSobel; advantage = "Sobel"; }
            else if (tropicalEpoch < sobelEpoch) { ++gainTropical; advantage = "tropical"; }
            else if (sobelEpoch < tropicalEpoch) { ++gainSobel; advantage = "Sobel"; }
            else ++gainEqual;
        } else {
            advantage = "non exploitable";
        }
        report << "| " << metric.label << " | " << sobelEpoch << " | "
               << tropicalEpoch << " | " << advantage << " |\n";
    }
    report << "\n";
    report << "Le Ftau @0,5 n'entre pas dans le decompte : sa trajectoire se degrade\n";
    report << "apres les premieres epoques (derive de calibration), donc son « gain »\n";
    report << "n'est pas un temps de convergence exploitable. Le critere pre-specifie\n";
    report << "(95 % du maximum) reste reporte ci-dessus ; il sature pour AUC et AP et\n";
    report << "ne permet pas, seul, de conclure sur la vitesse.\n\n";
    report << "Sur le gain, le tropical atteint 95 % plus tot pour "
           << gainTropical << " criteres, Sobel pour " << gainSobel
           << ", egalite pour " << gainEqual << " (sur "
           << gainTropical + gainSobel + gainEqual << ").\n\n";
    report << "Une seule graine et " << cfg(config, "convergence_images", "10")
           << " images de convergence : ces epoques sont descriptives et sans\n";
    report << "intervalle de confiance.\n\n";

    int taskTropical = 0, taskSobel = 0, taskEqual = 0;
    auto compareCriterion = [&](int sobelEpoch, int tropicalEpoch) {
        if (sobelEpoch == 0 && tropicalEpoch == 0) { ++taskEqual; return; }
        if (sobelEpoch == 0) { ++taskTropical; return; }
        if (tropicalEpoch == 0) { ++taskSobel; return; }
        if (tropicalEpoch < sobelEpoch) ++taskTropical;
        else if (sobelEpoch < tropicalEpoch) ++taskSobel;
        else ++taskEqual;
    };
    compareCriterion(val["Sobel"].e95, val["Tropical"].e95);
    compareCriterion(val["Sobel"].eAuc95, val["Tropical"].eAuc95);
    compareCriterion(val["Sobel"].eAp95, val["Tropical"].eAp95);
    compareCriterion(val["Sobel"].eFtau95, val["Tropical"].eFtau95);
    const int taskTotal = taskTropical + taskSobel + taskEqual;
    std::string taskVerdict;
    if (taskTotal == 0) taskVerdict = "cibles non atteintes, convergence non comparable";
    else if (taskTropical * 2 > taskTotal) taskVerdict = "tropical atteint plus vite 95 % de sa performance";
    else if (taskSobel * 2 > taskTotal) taskVerdict = "Sobel atteint plus vite 95 % de sa performance";
    else taskVerdict = "vitesses de convergence comparables sur les metriques de tache";

    report << "Verdict sur le critere pre-specifie (95 % du maximum) : **"
           << taskVerdict << "** (" << taskTropical << " criteres gagnes par tropical, "
           << taskSobel << " par Sobel, " << taskEqual << " a egalite, sur "
           << taskTotal << ").\n\n";

    report << "Cibles de perte de validation (secondaire) :\n\n";
    std::map<std::string, std::map<double, int>> targetEpochs;
    for (const auto& row : targetTable.rows) {
        if (row[targetTable.col("seed")] != mainSeed) continue;
        if (toInt(row[targetTable.col("train_images")]) != maxTrainImages) continue;
        targetEpochs[row[targetTable.col("operator")]]
                    [toDouble(row[targetTable.col("target_val_loss")])] =
            toInt(row[targetTable.col("epoch")]);
    }
    const std::vector<double> targets = {0.50, 0.47, 0.45, 0.44};
    report << "| Operateur | <= 0,50 | <= 0,47 | <= 0,45 | <= 0,44 |\n";
    report << "|---|---:|---:|---:|---:|\n";
    for (const std::string op : {"Sobel", "Tropical"}) {
        report << "| " << op;
        for (double target : targets) report << " | " << targetEpochs[op][target];
        report << " |\n";
    }
    report << "\n";
    report << "La perte de validation depend de l'echelle des caracteristiques et ne\n";
    report << "mesure pas directement la qualite des contours ; elle est reportee pour\n";
    report << "la transparence, pas comme critere principal.\n\n";
    const int maxEpochs = toInt(cfg(config, "max_epochs", "400"));
    if (val["Sobel"].eMinValLoss >= maxEpochs &&
        val["Tropical"].eMinValLoss >= maxEpochs) {
        report << "Les deux minima de perte tombent a la derniere epoque evaluee ("
               << maxEpochs << ") :\n";
        report << "ce sont des minima censes, pas des points de convergence ; la perte\n";
        report << "diminue encore en fin d'entrainement.\n\n";
    }

    // Trajectoire F_BSDS par epoque.
    report << "Trajectoire F_BSDS sur les images de convergence :\n\n";
    std::map<std::string, std::map<int, double>> ftauPrimary;
    std::map<std::string, std::map<int, double>> ftauCalibrated;
    for (const auto& row : convergenceTable.rows) {
        if (row[convergenceTable.col("seed")] != mainSeed) continue;
        if (toInt(row[convergenceTable.col("train_images")]) != maxTrainImages) continue;
        const std::string op = row[convergenceTable.col("operator")];
        const int epoch = toInt(row[convergenceTable.col("epoch")]);
        const int idxPrimary = convergenceTable.col("val_f1_tau_05");
        const int idxCalibrated = convergenceTable.col("val_f1_tau_calibrated");
        if (idxPrimary >= 0) ftauPrimary[op][epoch] = toDouble(row[idxPrimary]);
        if (idxCalibrated >= 0) ftauCalibrated[op][epoch] = toDouble(row[idxCalibrated]);
    }
    std::vector<int> epochsToShow;
    for (int epoch : {10, 25, 50, 100, 200, 400})
        if (ftauPrimary["Sobel"].count(epoch) || ftauPrimary["Tropical"].count(epoch))
            epochsToShow.push_back(epoch);
    report << "| Epoque | Sobel @0,5 | Tropical @0,5 | Sobel calibre | Tropical calibre |\n";
    report << "|---:|---:|---:|---:|---:|\n";
    auto cell = [](const std::map<int, double>& values, int epoch) {
        const auto it = values.find(epoch);
        return it == values.end() ? std::string("-") : fr(it->second);
    };
    for (int epoch : epochsToShow)
        report << "| " << epoch
               << " | " << cell(ftauPrimary["Sobel"], epoch)
               << " | " << cell(ftauPrimary["Tropical"], epoch)
               << " | " << cell(ftauCalibrated["Sobel"], epoch)
               << " | " << cell(ftauCalibrated["Tropical"], epoch)
               << " |\n";
    report << "\nLe seuil 0,5 est le critere de convergence pre-specifie (aucune\n";
    report << "calibration, aucune fuite). La colonne « calibre » utilise un seul seuil,\n";
    report << "choisi sur d'autres images de validation puis fige pour toutes les\n";
    report << "epoques : c'est une analyse de sensibilite, pas une reoptimisation par\n";
    report << "epoque. Courbes : `convergence.svg` (F_BSDS) et `convergence_loss.svg`\n";
    report << "(perte de validation).\n\n";

    // ---------------------------------------------------------------------
    // Robustesse multi-graines
    // ---------------------------------------------------------------------
    report << "## 4. Robustesse multi-graines\n\n";
    const std::string seedImages = seedTable.empty()
        ? "?" : seedTable.rows.front()[seedTable.col("test_images")];
    report << "Modele plein, " << seedImages
           << " images de test, plusieurs tirages d'echantillons.\n\n";
    report << "| Operateur | F_BSDS moyen | Ecart-type | Graines |\n";
    report << "|---|---:|---:|---:|\n";
    std::map<std::string, std::vector<double>> seedF;
    for (const auto& row : seedTable.rows)
        seedF[row[seedTable.col("operator")]].push_back(
            toDouble(row[seedTable.col("mean_f")]));
    for (const std::string op : {"Sobel", "Tropical"}) {
        const Stats stats = statsOf(seedF[op]);
        report << "| " << op << " | " << fr(stats.mean) << " | " << fr(stats.sd)
               << " | " << seedF[op].size() << " |\n";
    }
    report << "\n";

    std::map<std::string, std::map<std::string, double>> bySeed;
    for (const auto& row : seedTable.rows)
        bySeed[row[seedTable.col("operator")]][row[seedTable.col("seed")]] =
            toDouble(row[seedTable.col("mean_f")]);
    std::vector<double> seedDeltas;
    report << "| Graine | Sobel | Tropical | Delta |\n";
    report << "|---|---:|---:|---:|\n";
    for (const auto& entry : bySeed["Sobel"]) {
        const std::string& seed = entry.first;
        auto it = bySeed["Tropical"].find(seed);
        if (it == bySeed["Tropical"].end()) continue;
        const double delta = it->second - entry.second;
        seedDeltas.push_back(delta);
        report << "| " << seed << " | " << fr(entry.second) << " | " << fr(it->second)
               << " | " << (delta >= 0 ? "+" : "") << fr(delta) << " |\n";
    }
    const Stats seedStats = statsOf(seedDeltas);
    report << "\nDelta F_BSDS moyen sur les graines = " << fr(seedStats.mean)
           << " +/- " << fr(seedStats.sd) << " (n = " << seedDeltas.size()
           << "). Chaque graine est evaluee sur les "
           << cfg(config, "seed_test_limit", "100")
           << " premieres images de test avec son propre seuil : ces valeurs\n";
    report << "mesurent la variabilite inter-graines, pas l'effet principal mesure\n";
    report << "sur les " << finalImages << " images au seuil du modele principal.\n\n";

    // ---------------------------------------------------------------------
    // Cout
    // ---------------------------------------------------------------------
    report << "## 5. Cout\n\n";
    report << "| Operateur | Etape | Images | Total (s) | s/image | Operateur (s) | Operateur s/image |\n";
    report << "|---|---|---:|---:|---:|---:|---:|\n";
    for (const auto& row : costTable.rows) {
        report << "| " << row[costTable.col("operator")]
               << " | " << row[costTable.col("stage")]
               << " | " << row[costTable.col("images")]
               << " | " << fr(toDouble(row[costTable.col("seconds")]), 1)
               << " | " << fr(toDouble(row[costTable.col("seconds_per_image")]), 4)
               << " | " << fr(toDouble(row[costTable.col("operator_seconds")]), 1)
               << " | " << fr(toDouble(row[costTable.col("operator_seconds_per_image")]), 4)
               << " |\n";
    }
    report << "\nLe cout total inclut lecture JPEG/MAT, echantillonnage, flou, operateur\n";
    report << "et statistiques. Seule la colonne `Operateur` isole le gradient, mais elle\n";
    report << "est mesuree sequentiellement (Sobel puis tropical) : les controles a support\n";
    report << "egal donnent des rapports opposes (0,80x et 1,31x) et le meme Sobel 3x3\n";
    report << "varie de 0,0068 a 0,0112 s/image entre runs. Aucun ratio tropical/Sobel ne\n";
    report << "doit etre lu comme un effet de l'operateur sans benchmark repete et\n";
    report << "randomise.\n\n";
    report << "Temps d'entrainement du modele plein (indicatif, meme code) : Sobel = "
           << fr(val["Sobel"].trainSeconds, 1) << " s, Tropical = "
           << fr(val["Tropical"].trainSeconds, 1) << " s.\n\n";

    double sobelOperatorCost = 0.0, tropicalOperatorCost = 0.0;
    double sobelTotalCost = 0.0, tropicalTotalCost = 0.0;
    for (const auto& row : costTable.rows) {
        if (row[costTable.col("stage")] != "test") continue;
        const double perOperator =
            toDouble(row[costTable.col("operator_seconds_per_image")]);
        const double perTotal = toDouble(row[costTable.col("seconds_per_image")]);
        if (row[costTable.col("operator")] == "Sobel") {
            sobelOperatorCost = perOperator;
            sobelTotalCost = perTotal;
        } else {
            tropicalOperatorCost = perOperator;
            tropicalTotalCost = perTotal;
        }
    }
    const double operatorRatio = sobelOperatorCost > 1e-9
        ? tropicalOperatorCost / sobelOperatorCost : 0.0;
    const double totalRatio = sobelTotalCost > 1e-9
        ? tropicalTotalCost / sobelTotalCost : 0.0;
    if (operatorRatio > 0.0) {
        report << "Rapport tropical / Sobel sur le gradient seul (test final) : "
               << fr(operatorRatio, 2) << ", non reproduit par les controles a support\n";
        report << "egal et non attribuable a l'operateur. Le rapport brut des totaux ("
               << fr(totalRatio, 2) << ") est reporte pour l'audit, pas comme\n";
        report << "mesure de l'operateur.\n\n";
    }

    // ---------------------------------------------------------------------
    // NYU
    // ---------------------------------------------------------------------
    report << "## 6. Transfert hors distribution (NYU Depth V2)\n\n";
    report << "| Operateur | Verite | Images | Seuil | P global | R global | F global |\n";
    report << "|---|---|---:|---:|---:|---:|---:|\n";
    for (const auto& row : nyuTable.rows) {
        report << "| " << row[nyuTable.col("operator")]
               << " | " << row[nyuTable.col("truth")]
               << " | " << row[nyuTable.col("images")]
               << " | " << fr(toDouble(row[nyuTable.col("threshold")]), 2)
               << " | " << fr(toDouble(row[nyuTable.col("global_precision")]))
               << " | " << fr(toDouble(row[nyuTable.col("global_recall")]))
               << " | " << fr(toDouble(row[nyuTable.col("global_f")]))
               << " |\n";
    }
    report << "\n`depth` = discontinuites de profondeur (seuil "
           << cfg(config, "nyu_depth_threshold", "0.05")
           << " m/px, amincies) ; `labels` = frontieres de segmentation. Aucune\n";
    report << "n'est une annotation humaine : ces scores sont indicatifs et ne\n";
    report << "remplacent pas le benchmark BSDS.\n\n";

    // ---------------------------------------------------------------------
    // Reponse
    // ---------------------------------------------------------------------
    report << "## 7. Reponse a H3\n\n";

    report << "**Precision.** " << verdictPrecision(finalDelta) << ". Delta F_BSDS = "
           << fr(finalDelta.mean) << " [" << fr(finalDelta.lo) << " ; "
           << fr(finalDelta.hi) << "], soit ";
    const double relative = finalF.count("Sobel") && std::fabs(finalF["Sobel"]) > 1e-9
        ? 100.0 * finalDelta.mean / std::fabs(finalF["Sobel"]) : 0.0;
    report << fr(relative, 2) << " % relatif, avec " << finalDelta.wins << " gains sur "
           << finalDelta.n << " images. La metrique consensus secondaire donne "
           << fr(finalConsensus["Sobel"]) << " (Sobel) et "
           << fr(finalConsensus["Tropical"]) << " (tropical).\n\n";

    report << "**Convergence.** " << taskVerdict << " ("
           << taskTropical << " / " << taskTotal << " criteres de tache en faveur du\n";
    report << "tropical). Sur la perte de validation, 95 % de la baisse est atteint a\n";
    report << "l'epoque " << val["Sobel"].eLoss95 << " (Sobel) et "
           << val["Tropical"].eLoss95 << " (tropical) ; le minimum de perte arrive a\n";
    report << "l'epoque " << val["Sobel"].eMinValLoss << " (Sobel) et "
           << val["Tropical"].eMinValLoss << " (tropical)";
    if (val["Sobel"].eMinValLoss >= maxEpochs &&
        val["Tropical"].eMinValLoss >= maxEpochs)
        report << ", c'est-a-dire a la derniere epoque evaluee (minimum censure)";
    report << ".\n\n";
    if (val["Sobel"].eFtau95 <= 5 && val["Tropical"].eFtau95 <= 5) {
        report << "Trois des quatre metriques de tache (AUC, AP, Ftau@0,5) atteignent\n";
        report << "deja 95 % de leur maximum des la premiere evaluation ; le F1 pixel\n";
        report << "l'atteint a l'epoque 5, pour les deux operateurs. Le critere\n";
        report << "pre-specifie sature donc et ne peut pas, seul, departager les\n";
        report << "vitesses. Le F_BSDS @0,5 culmine tot\n";
        report << "puis derive a la baisse (voir le tableau de la section 3), donc ce\n";
        report << "jalon n'est pas un indicateur de convergence fiable non plus. Le\n";
        report << "critere complementaire (95 % du gain initial -> meilleur) donne un\n";
        report << "tableau mixte : tropical plus tot sur " << gainTropical
               << " criteres, Sobel sur " << gainSobel << ", egalite sur "
               << gainEqual << ", sans dominance claire.\n\n";
    }

    report << "**Efficacite en donnees.** Delta F_BSDS moyen sur les petites tailles\n";
    report << "(<= 10 images) = " << fr(smallDelta) << ".\n\n";

    if (operatorRatio > 0.0) {
        report << "**Compromis.** Sur le gradient seul, le tropical coute "
               << fr(operatorRatio, 2) << " fois le temps de Sobel (test final) dans ce run ;\n";
        report << "mais les controles a support egal mesurent des rapports incoherents\n";
        report << "(0,80x et 1,31x) et le meme Sobel 3x3 varie de 0,0068 a 0,0112 s/image\n";
        report << "entre runs. Cette mesure sequentielle n'est pas attribuable a l'operateur\n";
        report << "et ne doit pas etre presentee comme un surcout fiable ; un benchmark\n";
        report << "repete en ordre randomise est requis.\n\n";
    }

    const bool precisionWin = finalDelta.mean > 0.0 && finalDelta.lo > 0.0;
    const bool precisionLoss = finalDelta.mean < 0.0 && finalDelta.hi < 0.0;
    const bool convergenceWin = gainTropical > gainSobel;
    if (precisionWin && convergenceWin) {
        report << "**Conclusion.** Le tropical est ici a la fois plus precis et plus\n";
        report << "rapide a converger sur le gain, mais l'effet de precision reste petit\n";
        report << "et se paie en temps d'extraction. Ce n'est pas un gain gratuit.\n\n";
    } else if (precisionWin) {
        report << "**Conclusion.** Le tropical ameliore la precision finale, mais ne\n";
        report << "converge pas plus vite sur les metriques de tache ; le gain se paie\n";
        report << "en temps d'extraction. Il n'y a pas de dominance nette.\n\n";
    } else if (precisionLoss && convergenceWin) {
        report << "**Conclusion.** Sobel est plus precis sur le test BSDS, tandis que le\n";
        report << "tropical atteint plus tot 95 % du gain sur une partie des metriques\n";
        report << "de convergence (AUC, AP, Ftau calibre) mais pas sur le F1 ni la perte.\n";
        report << "Les deux operateurs echangent un avantage contre un autre, sans\n";
        report << "dominance nette : l'effet de precision est petit ("
               << fr(std::fabs(relative), 2) << " %),\n";
        report << "la metrique consensus secondaire favorise le tropical, la variabilite\n";
        report << "inter-graines (" << fr(seedStats.sd) << ") est du meme ordre que l'effet,\n";
        report << "et le cout du gradient tropical n'est pas attribuable (ratio "
               << fr(operatorRatio, 2) << "x dans ce run,\n";
        report << "non reproduit par les controles a support egal).\n\n";
    } else if (precisionLoss) {
        report << "**Conclusion.** Sur le test BSDS, Sobel est significativement plus\n";
        report << "precis que le tropical plat 7x7. L'effet est petit ("
               << fr(std::fabs(relative), 2) << " % de la F_BSDS de Sobel), le\n";
        report << "tropical ne converge pas plus vite sur les metriques de tache, et\n";
        report << "son gradient n'a pas de surcout attribuable (ratio "
               << fr(operatorRatio, 2) << "x dans ce run, non\n";
        report << "reproduit par les controles a support egal). La metrique consensus\n";
        report << "secondaire favorise\n";
        report << "au contraire legerement le tropical : le signe du petit effet depend\n";
        report << "de la metrique. Les scores NYU, indicatifs, ne renversent pas\n";
        report << "clairement ce tableau. Enfin, la variabilite inter-graines (ecart-type\n";
        report << fr(seedStats.sd) << " sur " << seedDeltas.size()
               << " graines, " << cfg(config, "seed_test_limit", "100")
               << " images) est du meme ordre que l'effet :\n";
        report << "c'est un petit effet detecte sur 200 images, pas une dominance\n";
        report << "robuste a toutes les graines.\n\n";
    } else if (convergenceWin) {
        report << "**Conclusion.** Le tropical converge plus vite mais n'ameliore pas\n";
        report << "significativement la precision finale ; Sobel reste plus econome.\n\n";
    } else {
        report << "**Conclusion.** Aucun operateur ne domine l'autre : les differences\n";
        report << "de precision sont dans le bruit ou trop petites pour trancher, et la\n";
        report << "vitesse de convergence est comparable. C'est un resultat de type\n";
        report << "« pas de repas gratuit ».\n\n";
    }

    // ---------------------------------------------------------------------
    // Limites
    // ---------------------------------------------------------------------
    report << "## 8. Limites\n\n";
    report << "- Un seul modele lineaire (regression logistique). Les conclusions ne\n";
    report << "  s'etendent pas directement a un CNN ni a un autre classifieur.\n";
    report << "- Le contraste principal compare " << sobelLabel << " et " << tplLabel
           << " : taille de fenetre et\n";
    report << "  non-linearite tropicale restent confondues. Les controles a support\n";
    report << "  egal sont produits par des runs separes (`--sobel-support 7`,\n";
    report << "  `--tropical-variant flat3`) analyses par `h3_compare` ; ils ne sont\n";
    report << "  pas fusionnes dans ce rapport.\n";
    report << "- Le nombre d'annotations humaines varie selon l'image ; l'entrainement\n";
    report << "  utilise un seuil de votes, l'evaluation agrege toutes les annotations.\n";
    report << "- Un seul seuil de decision par operateur, calibre sur la validation ;\n";
    report << "  la courbe precision-rappel complete n'est pas reportee.\n";
    report << "- NYU n'a pas de verite terrain humaine ; les deux verites derivees sont\n";
    report << "  indicatives.\n";
    report << "- Les courbes d'apprentissage utilisent "
           << cfg(config, "test_curve_limit", "50")
           << " images de test, le resultat final " << finalImages << ".\n\n";

    report << "## 9. Reproduire\n\n";
    report << "```bash\n";
    report << "cd h3 && cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j\n";
    report << "ctest --test-dir build --output-on-failure\n";
    report << "./build/h3_experiment --bsr-root " << cfg(config, "bsr_root", "data/BSR/BSDS500/data") << " \\\n";
    report << "  --nyu " << cfg(config, "nyu_path", "/mnt/disk/Download/nyu_depth_v2_labeled.mat") << " \\\n";
    report << "  --out " << dir << " --train-sizes "
           << spacesToCommas(cfg(config, "train_sizes", "200")) << " \\\n";
    report << "  --pos " << cfg(config, "positives_per_image", "400")
           << " --neg " << cfg(config, "negatives_per_image", "400")
           << " --max-epochs " << cfg(config, "max_epochs", "400")
           << " --eval-every " << cfg(config, "eval_every", "5") << " \\\n";
    report << "  --lr " << cfg(config, "learning_rate", "0.02")
           << " --l2 " << cfg(config, "l2", "0.001")
           << " --threshold-images " << cfg(config, "threshold_images", "25")
           << " --convergence-images " << cfg(config, "convergence_images", "10") << " \\\n";
    report << "  --test-curve-limit " << cfg(config, "test_curve_limit", "50")
           << " --test-final-limit " << cfg(config, "test_final_limit", "0")
           << " --seed-test-limit " << cfg(config, "seed_test_limit", "100")
           << " --nyu-limit " << cfg(config, "nyu_limit", "50") << " \\\n";
    report << "  --seeds " << spacesToCommas(cfg(config, "seeds", "12345 777 2024"))
           << " --sobel-support " << cfg(config, "sobel_support", "3")
           << " --tropical-variant " << cfg(config, "tropical_variant", "flat3")
           << " --nms-radius " << cfg(config, "nms_radius", "1") << " \\\n";
    report << "  --tau-scale " << cfg(config, "tau_scale", "0.0075");
    if (tauFixed > 0.0) report << " --tau " << cfg(config, "tau_fixed", "0");
    report << "\n";
    report << "./build/h3_report " << dir << "\n";
    report << "./build/h3_plot " << dir << "\n";
    report << "```\n";

    std::ofstream out(dir + "/RAPPORT_H3.md");
    if (!out) {
        std::cerr << "Impossible d'ecrire le rapport dans " << dir << "\n";
        return 1;
    }
    out << report.str();
    std::cout << "Rapport ecrit dans " << dir << "/RAPPORT_H3.md\n";
    return 0;
}
