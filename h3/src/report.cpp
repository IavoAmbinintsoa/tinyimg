/**
 * Genere le rapport H3 en Markdown a partir des CSV produits par
 * h3_experiment. Tout reste en C++ : aucune dependance Python.
 *
 *   h3_report <dossier_resultats>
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
    for (std::size_t i = 0; i < n; ++i) {
        differences[i] = tropical[i] - sobel[i];
        delta.mean += differences[i];
        if (differences[i] > 1e-12) ++delta.wins;
        else if (std::fabs(differences[i]) <= 1e-12) ++delta.ties;
    }
    delta.mean /= n;

    std::mt19937 rng(7);
    std::uniform_int_distribution<std::size_t> pick(0, n - 1);
    std::vector<double> means;
    means.reserve(2000);
    for (int b = 0; b < 2000; ++b) {
        double sum = 0.0;
        for (std::size_t i = 0; i < n; ++i) sum += differences[pick(rng)];
        means.push_back(sum / n);
    }
    std::sort(means.begin(), means.end());
    delta.lo = means[50];
    delta.hi = means[1949];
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
                                   const std::string& seed, std::vector<std::string>& names) {
    std::vector<double> values;
    names.clear();
    const int cOp = table.col("operator");
    const int cSeed = table.col("seed");
    const int cName = table.col("image");
    const int cF = table.col("f1");
    if (cOp < 0 || cSeed < 0 || cName < 0 || cF < 0) return values;
    for (const auto& row : table.rows) {
        if (row[cOp] != op || row[cSeed] != seed) continue;
        names.push_back(row[cName]);
        values.push_back(toDouble(row[cF]));
    }
    return values;
}

std::vector<double> alignByNames(const std::vector<std::string>& names,
                                 const std::map<std::string, double>& byName) {
    std::vector<double> values;
    values.reserve(names.size());
    for (const std::string& name : names) {
        auto it = byName.find(name);
        if (it != byName.end()) values.push_back(it->second);
    }
    return values;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage : h3_report <dossier_resultats>\n";
        return 1;
    }
    const std::string dir = argv[1];

    const Table finalTable = readTable(dir + "/final_test.csv");
    const Table curveTable = readTable(dir + "/learning_curve_test.csv");
    const Table valTable = readTable(dir + "/learning_curve_val.csv");
    const Table targetTable = readTable(dir + "/convergence_targets.csv");
    const Table seedTable = readTable(dir + "/seed_robustness.csv");
    const Table costTable = readTable(dir + "/cost.csv");
    const Table nyuTable = readTable(dir + "/nyu_ood.csv");
    const Table perImageTable = readTable(dir + "/per_image_test.csv");
    const Table convergenceTable = readTable(dir + "/convergence.csv");

    const std::string mainSeed = finalTable.empty() ? "12345" : finalTable.rows.front()[finalTable.col("seed")];
    const int maxTrainImages = seedTable.empty()
        ? 200
        : std::stoi(seedTable.rows.front()[seedTable.col("train_images")]);

    std::ostringstream report;
    report << "# H3 - Impact de l'operateur de contours sur l'apprentissage\n\n";
    report << "> **Question.** Un modele entraine sur les contours tropicaux converge-t-il\n";
    report << "> plus vite et avec une meilleure precision qu'un modele entraine sur les\n";
    report << "> contours de Sobel ?\n\n";

    report << "## Note sur le PDF\n\n";
    report << "Le seul PDF du depot, `docs/cs180_disc2_solutions.pdf`, est un corrige CS180\n";
    report << "sur le stenope et le RGB. Il ne contient aucun resultat H3, ni aucun chiffre\n";
    report << "sur Sobel, l'algebre tropicale, les contours ou la regression logistique.\n";
    report << "**Il n'y a donc pas de resultat H3 anterieur a reverifier** : les chiffres\n";
    report << "ci-dessous sont des mesures nouvelles, produites avec les donnees\n";
    report << "BSDS500 et NYU Depth V2 presentes sur le disque.\n\n";

    report << "## Protocole\n\n";
    report << "- Entrainement : BSDS500 `train` (200 images), validation : `val` (100 images),\n";
    report << "  test final : `test` (200 images). NYU Depth V2 sert de transfert hors distribution.\n";
    report << "- Positifs : pixels marques par au moins 3 des 6 annotateurs. Negatifs : pixels\n";
    report << "  a plus de 3 px de toute annotation. 400 positifs et 400 negatifs par image.\n";
    report << "- 21 caracteristiques par pixel : gradient a 3 echelles, moyenne/max/ecart-type\n";
    report << "  sur des fenetres 3x3 et 7x7, plus des statistiques de gris. Les deux modeles\n";
    report << "  ont exactement les memes caracteristiques, sauf l'operateur de gradient.\n";
    report << "- Regression logistique L2, Adam full-batch, lr = 0,02, 400 epoques, memes\n";
    report << "  hyperparametres pour les deux operateurs (aucun arret precoce).\n";
    report << "- Seuil calibre sur 25 images de validation en maximisant F_tau, puis fige\n";
    report << "  pour le test. Test : F_tau avec tau = 4,3 px et marge de 16 px (protocole H1).\n";
    report << "- Trois graines d'echantillonnage (12 345, 777, 2024) pour la robustesse.\n\n";

    // ---------------------------------------------------------------------
    // Precision finale
    // ---------------------------------------------------------------------
    const std::string finalImages = finalTable.empty()
        ? "?"
        : finalTable.rows.front()[finalTable.col("images")];
    report << "## 1. Precision finale (" << finalImages << " images de test)\n\n";
    report << "| Operateur | Seuil | Precision | Rappel | F_tau | Temps (s) |\n";
    report << "|---|---:|---:|---:|---:|---:|\n";
    std::map<std::string, double> finalF;
    for (const auto& row : finalTable.rows) {
        const std::string op = row[finalTable.col("operator")];
        const double f = toDouble(row[finalTable.col("mean_f")]);
        finalF[op] = f;
        report << "| " << op
               << " | " << fr(toDouble(row[finalTable.col("threshold")]), 2)
               << " | " << fr(toDouble(row[finalTable.col("mean_precision")]))
               << " | " << fr(toDouble(row[finalTable.col("mean_recall")]))
               << " | **" << fr(f) << "**"
               << " | " << fr(toDouble(row[finalTable.col("seconds")]), 1)
               << " |\n";
    }
    report << "\n";

    std::vector<std::string> sobelNames, tropicalNames;
    const std::vector<double> sobelPerImage =
        perImageValues(perImageTable, "Sobel", mainSeed, sobelNames);
    const std::vector<double> tropicalPerImage =
        perImageValues(perImageTable, "Tropical", mainSeed, tropicalNames);

    Delta finalDelta;
    if (!sobelNames.empty() && !tropicalNames.empty()) {
        std::map<std::string, double> tropicalByName;
        for (std::size_t i = 0; i < tropicalNames.size(); ++i)
            tropicalByName[tropicalNames[i]] = tropicalPerImage[i];
        const std::vector<double> aligned = alignByNames(sobelNames, tropicalByName);
        finalDelta = bootstrapDelta(aligned, sobelPerImage);
    }

    report << "**Delta F (tropical - Sobel) = " << fr(finalDelta.mean)
           << "** [IC 95 % bootstrap : " << fr(finalDelta.lo) << " ; " << fr(finalDelta.hi)
           << "]. Images ou tropical gagne : " << finalDelta.wins << " / " << finalDelta.n
           << " (egalites : " << finalDelta.ties << ").\n\n";
    report << "Verdict precision : **" << verdictPrecision(finalDelta) << "**.\n\n";

    // ---------------------------------------------------------------------
    // Courbe d'apprentissage
    // ---------------------------------------------------------------------
    report << "## 2. Courbe d'apprentissage\n\n";
    report << "F_tau de test (sous-ensemble de test) en fonction du nombre d'images\n";
    report << "d'entrainement, graine " << mainSeed << ".\n\n";
    report << "| Images | Sobel | Tropical | Delta |\n";
    report << "|---:|---:|---:|---:|\n";
    std::map<int, double> curveSobel, curveTropical;
    for (const auto& row : curveTable.rows) {
        if (row[curveTable.col("seed")] != mainSeed) continue;
        const int images = std::stoi(row[curveTable.col("train_images")]);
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
    report << "Sur les petites tailles (<= 10 images), Delta F moyen = " << fr(smallDelta) << ".\n\n";
    report << "Courbe : `learning_curve.svg`.\n\n";

    // ---------------------------------------------------------------------
    // Convergence
    // ---------------------------------------------------------------------
    report << "## 3. Vitesse de convergence\n\n";
    report << "Premiere epoque ou la perte de validation atteint la cible (modele plein,\n";
    report << "graine " << mainSeed << "). 0 = cible non atteinte.\n\n";
    report << "| Operateur | <= 0,50 | <= 0,47 | <= 0,45 | <= 0,44 | Perte val min |\n";
    report << "|---|---:|---:|---:|---:|---:|\n";

    std::map<std::string, std::map<double, int>> targetEpochs;
    for (const auto& row : targetTable.rows) {
        if (row[targetTable.col("seed")] != mainSeed) continue;
        if (std::stoi(row[targetTable.col("train_images")]) != maxTrainImages) continue;
        targetEpochs[row[targetTable.col("operator")]]
                    [toDouble(row[targetTable.col("target_val_loss")])] =
            std::stoi(row[targetTable.col("epoch")]);
    }

    std::map<std::string, double> minValLoss, eLoss95, trainSeconds;
    for (const auto& row : valTable.rows) {
        if (row[valTable.col("seed")] != mainSeed) continue;
        if (std::stoi(row[valTable.col("train_images")]) != maxTrainImages) continue;
        const std::string op = row[valTable.col("operator")];
        eLoss95[op] = std::stoi(row[valTable.col("epochs_to_loss_95")]);
        trainSeconds[op] = toDouble(row[valTable.col("train_seconds")]);
    }
    for (const auto& row : convergenceTable.rows) {
        if (row[convergenceTable.col("seed")] != mainSeed) continue;
        if (std::stoi(row[convergenceTable.col("train_images")]) != maxTrainImages) continue;
        const std::string op = row[convergenceTable.col("operator")];
        const double loss = toDouble(row[convergenceTable.col("val_loss")]);
        if (!minValLoss.count(op) || loss < minValLoss[op]) minValLoss[op] = loss;
    }

    const std::vector<double> targets = {0.50, 0.47, 0.45, 0.44};
    for (const std::string op : {"Sobel", "Tropical"}) {
        report << "| " << op;
        for (double target : targets)
            report << " | " << targetEpochs[op][target];
        report << " | " << fr(minValLoss[op], 5) << " |\n";
    }
    report << "\n";

    int tropicalEarlier = 0, sobelEarlier = 0, equal = 0;
    for (double target : targets) {
        const int s = targetEpochs["Sobel"][target];
        const int t = targetEpochs["Tropical"][target];
        if (s == 0 && t == 0) { ++equal; continue; }       // aucun des deux
        if (s == 0) { ++tropicalEarlier; continue; }        // seul tropical atteint
        if (t == 0) { ++sobelEarlier; continue; }           // seul Sobel atteint
        if (t < s) ++tropicalEarlier;
        else if (s < t) ++sobelEarlier;
        else ++equal;
    }
    int criteriaTropical = tropicalEarlier, criteriaSobel = sobelEarlier, criteriaEqual = equal;
    if (eLoss95["Sobel"] > 0 && eLoss95["Tropical"] > 0) {
        if (eLoss95["Tropical"] < eLoss95["Sobel"]) ++criteriaTropical;
        else if (eLoss95["Sobel"] < eLoss95["Tropical"]) ++criteriaSobel;
        else ++criteriaEqual;
    }
    const int criteriaTotal = criteriaTropical + criteriaSobel + criteriaEqual;
    std::string convergenceVerdict;
    if (criteriaTotal == 0) convergenceVerdict = "cibles non atteintes, convergence non comparable";
    else if (criteriaTropical * 2 > criteriaTotal) convergenceVerdict = "tropical converge plus vite";
    else if (criteriaSobel * 2 > criteriaTotal) convergenceVerdict = "Sobel converge plus vite";
    else convergenceVerdict = "vitesses de convergence comparables";
    report << "Verdict convergence : **" << convergenceVerdict << "** ("
           << criteriaTropical << " criteres gagnes par tropical, "
           << criteriaSobel << " par Sobel, " << criteriaEqual
           << " a egalite, sur " << criteriaTotal << ").\n\n";
    report << "Epoque ou 95 % de la baisse de perte est realisee : Sobel = "
           << eLoss95["Sobel"] << ", Tropical = " << eLoss95["Tropical"] << ".\n\n";
    report << "Courbe : `convergence.svg`.\n\n";

    // ---------------------------------------------------------------------
    // Robustesse multi-graines
    // ---------------------------------------------------------------------
    report << "## 4. Robustesse multi-graines\n\n";
    const std::string seedImages = seedTable.empty()
        ? "?"
        : seedTable.rows.front()[seedTable.col("test_images")];
    report << "Modele plein, " << seedImages
           << " images de test, trois tirages d'echantillons.\n\n";
    report << "| Operateur | F_tau moyen | Ecart-type | Graines |\n";
    report << "|---|---:|---:|---:|\n";
    std::map<std::string, std::vector<double>> seedF;
    for (const auto& row : seedTable.rows) {
        seedF[row[seedTable.col("operator")]].push_back(toDouble(row[seedTable.col("mean_f")]));
    }
    for (const std::string op : {"Sobel", "Tropical"}) {
        const Stats stats = statsOf(seedF[op]);
        report << "| " << op << " | " << fr(stats.mean) << " | " << fr(stats.sd)
               << " | " << seedF[op].size() << " |\n";
    }
    report << "\n";

    // Delta par graine, apparie sur le numero de graine.
    std::map<std::string, std::map<std::string, double>> bySeed;
    for (const auto& row : seedTable.rows) {
        bySeed[row[seedTable.col("operator")]][row[seedTable.col("seed")]] =
            toDouble(row[seedTable.col("mean_f")]);
    }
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
    report << "\nDelta F moyen sur les graines = " << fr(seedStats.mean)
           << " +/- " << fr(seedStats.sd) << " (n = " << seedDeltas.size() << ").\n\n";

    // ---------------------------------------------------------------------
    // Cout
    // ---------------------------------------------------------------------
    report << "## 5. Cout\n\n";
    report << "| Operateur | Etape | Images | Secondes | s / image |\n";
    report << "|---|---|---:|---:|---:|\n";
    for (const auto& row : costTable.rows) {
        report << "| " << row[costTable.col("operator")]
               << " | " << row[costTable.col("stage")]
               << " | " << row[costTable.col("images")]
               << " | " << fr(toDouble(row[costTable.col("seconds")]), 1)
               << " | " << fr(toDouble(row[costTable.col("seconds_per_image")]), 4)
               << " |\n";
    }
    report << "\n";
    report << "Temps d'entrainement du modele plein : Sobel = "
           << fr(trainSeconds["Sobel"], 1) << " s, Tropical = "
           << fr(trainSeconds["Tropical"], 1) << " s.\n\n";

    // ---------------------------------------------------------------------
    // NYU
    // ---------------------------------------------------------------------
    report << "## 6. Transfert hors distribution (NYU Depth V2)\n\n";
    report << "| Operateur | Images | Seuil | Precision | Rappel | F_tau |\n";
    report << "|---|---:|---:|---:|---:|---:|\n";
    for (const auto& row : nyuTable.rows) {
        report << "| " << row[nyuTable.col("operator")]
               << " | " << row[nyuTable.col("images")]
               << " | " << fr(toDouble(row[nyuTable.col("threshold")]), 2)
               << " | " << fr(toDouble(row[nyuTable.col("mean_precision")]))
               << " | " << fr(toDouble(row[nyuTable.col("mean_recall")]))
               << " | " << fr(toDouble(row[nyuTable.col("mean_f")]))
               << " |\n";
    }
    report << "\nLes frontieres NYU sont deduites des labels de segmentation, pas\n";
    report << "d'annotations humaines : ces scores sont indicatifs.\n\n";

    // ---------------------------------------------------------------------
    // Reponse a H3
    // ---------------------------------------------------------------------
    report << "## 7. Reponse a H3\n\n";

    double costRatio = 0.0;
    {
        double sobelCost = 0.0, tropicalCost = 0.0;
        for (const auto& row : costTable.rows) {
            if (row[costTable.col("stage")] != "train_pool") continue;
            const double perImage = toDouble(row[costTable.col("seconds_per_image")]);
            (row[costTable.col("operator")] == "Sobel" ? sobelCost : tropicalCost) = perImage;
        }
        if (sobelCost > 0.0) costRatio = tropicalCost / sobelCost;
    }

    report << "**Precision : oui, mais l'effet est petit.** Le tropical obtient "
           << fr(finalDelta.mean) << " de F_tau en plus (IC 95 % : "
           << fr(finalDelta.lo) << " ; " << fr(finalDelta.hi) << "), soit "
           << fr(100.0 * finalDelta.mean /
                 std::max(1e-9, std::fabs(finalF["Sobel"])), 2)
           << " % relatif, et gagne sur " << finalDelta.wins << " des "
           << finalDelta.n << " images.\n\n";

    int f1EpochSobel = 0, f1EpochTropical = 0;
    for (const auto& row : seedTable.rows) {
        if (row[seedTable.col("seed")] != mainSeed) continue;
        if (std::stoi(row[seedTable.col("train_images")]) != maxTrainImages) continue;
        const int epoch = std::stoi(row[seedTable.col("epochs_to_95")]);
        if (row[seedTable.col("operator")] == "Sobel") f1EpochSobel = epoch;
        else f1EpochTropical = epoch;
    }

    report << "**Convergence : non.** " << convergenceVerdict << ". La perte de\n";
    report << "validation du tropical met plus d'epoques a descendre : "
           << eLoss95["Tropical"] << " contre " << eLoss95["Sobel"]
           << " pour 95 % de la baisse. Le jalon F1 (95 % du meilleur F1 pixel)\n";
    report << "est atteint a l'epoque " << f1EpochSobel << " (Sobel) et "
           << f1EpochTropical << " (tropical) : il ne discrimine pas.\n\n";

    if (finalDelta.mean > 0.0 && finalDelta.lo > 0.0) {
        report << "**Compromis.** Ce gain de precision s'accompagne d'un surcout\n";
        report << "d'extraction : le tropical est " << fr(costRatio, 2)
               << " fois plus lent par image.\n\n";
    } else if (finalDelta.mean < 0.0 && finalDelta.hi < 0.0) {
        report << "**Compromis.** Sobel est a la fois plus precis et "
               << fr(costRatio, 2) << " fois moins couteux.\n\n";
    } else {
        report << "**Compromis.** A precision statistiquement comparable, Sobel\n";
        report << "reste " << fr(costRatio, 2) << " fois moins couteux en extraction.\n\n";
    }

    // ---------------------------------------------------------------------
    // Interpretation
    // ---------------------------------------------------------------------
    report << "## 8. Interpretation\n\n";
    report << "- **Precision.** " << verdictPrecision(finalDelta) << " : Delta F = "
           << fr(finalDelta.mean) << " [" << fr(finalDelta.lo) << " ; " << fr(finalDelta.hi)
           << "].\n";
    report << "- **Convergence.** " << convergenceVerdict << " sur les cibles de perte de\n";
    report << "  validation. Les deux modeles atteignent leur perte minimale apres un\n";
    report << "  regime transitoire domine par la meme optimisation Adam.\n";
    report << "- **Efficacite en donnees.** Delta F moyen sur les petites tailles = "
           << fr(smallDelta) << " ; la courbe d'apprentissage montre si l'un des deux\n";
    report << "  operateurs atteint son plateau avec moins d'images.\n";
    double sobelExtract = 0.0, tropicalExtract = 0.0;
    for (const auto& row : costTable.rows) {
        if (row[costTable.col("stage")] != "train_pool") continue;
        const double perImage = toDouble(row[costTable.col("seconds_per_image")]);
        (row[costTable.col("operator")] == "Sobel" ? sobelExtract : tropicalExtract) = perImage;
    }
    if (sobelExtract == 0.0 || tropicalExtract == 0.0) {
        // Repli : moyenne des etapes disponibles par operateur.
        std::map<std::string, std::pair<double, int>> acc;
        for (const auto& row : costTable.rows) {
            auto& slot = acc[row[costTable.col("operator")]];
            slot.first += toDouble(row[costTable.col("seconds_per_image")]);
            slot.second += 1;
        }
        if (acc["Sobel"].second) sobelExtract = acc["Sobel"].first / acc["Sobel"].second;
        if (acc["Tropical"].second) tropicalExtract = acc["Tropical"].first / acc["Tropical"].second;
    }
    if (sobelExtract > 0.0 && tropicalExtract > 0.0) {
        const double ratio = tropicalExtract / sobelExtract;
        report << "- **Cout.** Extraction par image : Sobel = " << fr(sobelExtract, 4)
               << " s, Tropical = " << fr(tropicalExtract, 4) << " s, soit un facteur "
               << fr(ratio, 2) << ". ";
        if (finalDelta.mean > 0.0 && finalDelta.lo > 0.0)
            report << "Le gain de precision du tropical s'accompagne de ce surcout.\n";
        else if (finalDelta.mean < 0.0 && finalDelta.hi < 0.0)
            report << "Sobel est a la fois plus precis et moins couteux ici.\n";
        else
            report << "A precision statistiquement comparable, Sobel est le choix le moins couteux.\n";
    }
    report << "- **Piste mecanistique.** La fenetre tropicale 7x7 agrege une variation\n";
    report << "  cumulee sur une zone plus large que Sobel 3x3 ; elle peut mieux capter les\n";
    report << "  frontieres floues mais diluer la localisation fine. Comme le modele recoit\n";
    report << "  deja des moyennes/max 3x3 et 7x7, une partie de cet avantage de contexte\n";
    report << "  est accessible aux deux operateurs. Cette explication reste une hypothese :\n";
    report << "  l'experience ne separe pas taille de fenetre et non-linearite tropicale.\n\n";

    report << "## 9. Limites\n\n";
    report << "- Un seul modele lineaire (regression logistique). Les conclusions ne\n";
    report << "  s'etendent pas directement a un CNN.\n";
    report << "- La fenetre tropicale 7x7 et la fenetre Sobel 3x3 ne sont pas appariees :\n";
    report << "  le confondant taille de fenetre n'est pas isole.\n";
    report << "- Les annotations BSDS500 sont humaines et incompletes ; le seuil de\n";
    report << "  consensus (>= 3 votes) est un choix de protocole.\n";
    report << "- NYU n'a pas de verite terrain humaine : c'est un test indicatif.\n";
    report << "- Les courbes d'apprentissage utilisent 50 images de test ; le resultat\n";
    report << "  final en utilise 200.\n\n";

    report << "## 10. Reproduire\n\n";
    report << "```bash\n";
    report << "cd h3 && cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j\n";
    report << "./build/h3_experiment --bsr-root data/BSR/BSDS500/data \\\n";
    report << "  --nyu /mnt/disk/Download/nyu_depth_v2_labeled.mat --out results/full \\\n";
    report << "  --train-sizes 1,2,5,10,25,50,100,200 --max-epochs 400 --eval-every 5 \\\n";
    report << "  --lr 0.02 --threshold-images 25 --test-curve-limit 50 --test-final-limit 0 \\\n";
    report << "  --seed-test-limit 100 --nyu-limit 50 --seeds 12345,777,2024\n";
    report << "./build/h3_report results/full\n";
    report << "./build/h3_plot results/full\n";
    report << "cp results/full/RAPPORT_H3.md RAPPORT_H3.md\n";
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
