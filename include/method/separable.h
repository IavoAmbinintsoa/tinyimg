/**
 * Versions "separables" des deux gradients (Sobel et tropical).
 *
 * Idee : au lieu de regarder les k*k voisins d'un coup, on fait 2 passes :
 *   1) une passe sur les lignes    (k voisins)
 *   2) une passe sur les colonnes  (k voisins)
 * Le resultat est le meme, mais on regarde k + k valeurs au lieu de k * k.
 *
 *   Sobel    : le noyau est un produit      (lissage) x (difference)
 *   Tropical : le poids est une somme       b(dx,dy) = u[|dx|] + u[|dy|]
 *
 * Comme dans le reste du depot, le bord de l'image (radius pixels) reste a 0.
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>
#include "../utils/image.h"
#include "tropical.h"     // pour Tropical::OFF

// ---------------------------------------------------------------------------
// Sobel en 4 petites passes (meme resultat que Sobel::magnitude)
// ---------------------------------------------------------------------------
class SobelSep {
public:
    static FloatImage magnitude(const FloatImage& source)
    {
        const int w = source.getWidth();
        const int h = source.getHeight();

        // Passe 1 : difference horizontale   dx = I(x+1,y) - I(x-1,y)
        // Passe 2 : difference verticale     dy = I(x,y+1) - I(x,y-1)
        FloatImage dx(w, h);
        FloatImage dy(w, h);
        for (int y = 0; y < h; y++)
            for (int x = 1; x < w - 1; x++)
                dx.at(x, y) = source.at(x + 1, y) - source.at(x - 1, y);
        for (int y = 1; y < h - 1; y++)
            for (int x = 0; x < w; x++)
                dy.at(x, y) = source.at(x, y + 1) - source.at(x, y - 1);

        // Passes 3 et 4 : lissage (1, 2, 1) dans l'autre direction, puis la norme
        FloatImage result(w, h);
        for (int y = 1; y < h - 1; y++) {
            for (int x = 1; x < w - 1; x++) {
                const double gx = dx.at(x, y - 1) + 2.0 * dx.at(x, y) + dx.at(x, y + 1);
                const double gy = dy.at(x - 1, y) + 2.0 * dy.at(x, y) + dy.at(x + 1, y);
                result.at(x, y) = std::hypot(gx, gy) / 8.0;
            }
        }
        return result;
    }
};

// ---------------------------------------------------------------------------
// Gradient tropical : version directe (k*k voisins) et versions separables
//
// Ici le profil u est un vector de taille radius+1 :  u = { u[0], u[1], ... u[radius] }
//   (u[0] = 0).  La fenetre fait donc (2*radius+1) pixels de large : pas de limite a 7.
// ---------------------------------------------------------------------------
class TropicalSep {
private:
    // Une passe 1D pour la dilatation (max, +) ou l'erosion (min, -).
    //   horizontal = true  -> on regarde les voisins a gauche et a droite
    //   horizontal = false -> on regarde les voisins en haut et en bas
    static FloatImage passe1D(const FloatImage& image, const std::vector<double>& u,
                              bool horizontal, bool dilatation)
    {
        const int r = static_cast<int>(u.size()) - 1;
        const int w = image.getWidth();
        const int h = image.getHeight();
        const int pasX = horizontal ? 1 : 0;      // deplacement d'un voisin au suivant
        const int pasY = horizontal ? 0 : 1;
        const int margeX = horizontal ? r : 0;    // on ne sort pas de l'image dans le sens de la passe
        const int margeY = horizontal ? 0 : r;

        FloatImage result(w, h);
        for (int y = margeY; y < h - margeY; y++) {
            for (int x = margeX; x < w - margeX; x++) {
                double meilleur = dilatation ? -1e18 : 1e18;   // neutre du max / du min
                for (int d = -r; d <= r; d++) {
                    const double poids = u[std::abs(d)];
                    if (poids <= Tropical::OFF)
                        continue;                              // pixel non utilise
                    const double v = image.at(x + d * pasX, y + d * pasY);
                    if (dilatation)
                        meilleur = std::max(meilleur, v + poids);
                    else
                        meilleur = std::min(meilleur, v - poids);
                }
                result.at(x, y) = meilleur;
            }
        }
        return result;
    }

    // Passe 1D sans poids (cas plat) : on prend seulement le max ou le min
    static FloatImage plat1D(const FloatImage& image, int r, bool horizontal, bool prendreMax)
    {
        const int w = image.getWidth();
        const int h = image.getHeight();
        const int pasX = horizontal ? 1 : 0;
        const int pasY = horizontal ? 0 : 1;
        const int margeX = horizontal ? r : 0;
        const int margeY = horizontal ? 0 : r;

        FloatImage result(w, h);
        for (int y = margeY; y < h - margeY; y++) {
            for (int x = margeX; x < w - margeX; x++) {
                double meilleur = image.at(x - r * pasX, y - r * pasY);   // 1er voisin = depart
                for (int d = -r + 1; d <= r; d++) {
                    const double v = image.at(x + d * pasX, y + d * pasY);
                    meilleur = prendreMax ? std::max(meilleur, v) : std::min(meilleur, v);
                }
                result.at(x, y) = meilleur;
            }
        }
        return result;
    }

public:
    // Gradient tropical DIRECT : (2r+1)^2 voisins par pixel, sans allocation.
    // Meme calcul que Tropical::gradient, mais pour n'importe quel rayon.
    static FloatImage gradientDirect(const FloatImage& image, const std::vector<double>& u)
    {
        const int r = static_cast<int>(u.size()) - 1;
        FloatImage result(image.getWidth(), image.getHeight());
        for (int y = r; y < image.getHeight() - r; y++) {
            for (int x = r; x < image.getWidth() - r; x++) {
                double dilation = -1e18;
                double erosion = 1e18;
                for (int dy = -r; dy <= r; dy++) {
                    for (int dx = -r; dx <= r; dx++) {
                        const double b = u[std::abs(dx)] + u[std::abs(dy)];
                        if (b <= Tropical::OFF)
                            continue;
                        const double v = image.at(x + dx, y + dy);
                        dilation = std::max(dilation, v + b);
                        erosion = std::min(erosion, v - b);
                    }
                }
                result.at(x, y) = dilation - erosion;
            }
        }
        return result;
    }

    // Gradient tropical SEPARABLE : 4 passes (dilatation x, dilatation y, erosion x, erosion y)
    static FloatImage gradient(const FloatImage& image, const std::vector<double>& u)
    {
        const int r = static_cast<int>(u.size()) - 1;
        const FloatImage dilation = passe1D(passe1D(image, u, true, true), u, false, true);
        const FloatImage erosion  = passe1D(passe1D(image, u, true, false), u, false, false);

        FloatImage result(image.getWidth(), image.getHeight());
        for (int y = r; y < image.getHeight() - r; y++)
            for (int x = r; x < image.getWidth() - r; x++)
                result.at(x, y) = dilation.at(x, y) - erosion.at(x, y);
        return result;
    }

    // Cas PLAT (tous les poids a 0), version directe : on ne fait aucune addition de poids
    static FloatImage gradientPlatDirect(const FloatImage& image, int r)
    {
        FloatImage result(image.getWidth(), image.getHeight());
        for (int y = r; y < image.getHeight() - r; y++) {
            for (int x = r; x < image.getWidth() - r; x++) {
                double maximum = image.at(x - r, y - r);
                double minimum = maximum;
                for (int dy = -r; dy <= r; dy++) {
                    for (int dx = -r; dx <= r; dx++) {
                        const double v = image.at(x + dx, y + dy);
                        maximum = std::max(maximum, v);
                        minimum = std::min(minimum, v);
                    }
                }
                result.at(x, y) = maximum - minimum;
            }
        }
        return result;
    }

    // Cas PLAT, version separable : 4 passes qui ne font que des max et des min
    static FloatImage gradientPlat(const FloatImage& image, int r)
    {
        const FloatImage maximum = plat1D(plat1D(image, r, true, true), r, false, true);
        const FloatImage minimum = plat1D(plat1D(image, r, true, false), r, false, false);

        FloatImage result(image.getWidth(), image.getHeight());
        for (int y = r; y < image.getHeight() - r; y++)
            for (int x = r; x < image.getWidth() - r; x++)
                result.at(x, y) = maximum.at(x, y) - minimum.at(x, y);
        return result;
    }
};