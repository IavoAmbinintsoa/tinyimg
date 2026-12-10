#pragma once

#include <string>

#include "h3/Types.hpp"

namespace h3 {

// Lit un fichier `groundTruth/*.mat` de BSDS500 et renvoie, pour chaque pixel,
// le nombre d'annotateurs ayant dessine un contour, ainsi que chaque carte
// d'annotation separement. Le nombre d'annotations est variable selon l'image.
GroundTruth readBsdsGroundTruth(const std::string& path);

// Seuil de consensus : un pixel est un contour si au moins `minVotes`
// annotateurs l'ont marque.
BoundaryMap thresholdVotes(const GroundTruth& truth, int minVotes);

// Union de toutes les annotations (memoire des zones ambigues).
BoundaryMap unionOfVotes(const GroundTruth& truth);

}  // namespace h3
