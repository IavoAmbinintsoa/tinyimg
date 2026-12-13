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
    static void magnitudeInto(const FloatImage& source,
                              FloatImage& dx, FloatImage& dy, FloatImage& result)
    {
        const int w = source.getWidth();
        const int h = source.getHeight();

        // Passe 1 : difference horizontale   dx = I(x+1,y) - I(x-1,y)
        // Passe 2 : difference verticale     dy = I(x,y+1) - I(x,y-1)
        for (int y = 0; y < h; y++)
            for (int x = 1; x < w - 1; x++)
                dx.at(x, y) = source.at(x + 1, y) - source.at(x - 1, y);
        for (int y = 1; y < h - 1; y++)
            for (int x = 0; x < w; x++)
                dy.at(x, y) = source.at(x, y + 1) - source.at(x, y - 1);

        // Passes 3 et 4 : lissage (1, 2, 1) dans l'autre direction, puis la norme
        for (int y = 1; y < h - 1; y++) {
            for (int x = 1; x < w - 1; x++) {
                const double gx = dx.at(x, y - 1) + 2.0 * dx.at(x, y) + dx.at(x, y + 1);
                const double gy = dy.at(x - 1, y) + 2.0 * dy.at(x, y) + dy.at(x + 1, y);
                result.at(x, y) = std::sqrt(gx * gx + gy * gy) / 8.0;
            }
        }
    }

    static FloatImage magnitude(const FloatImage& source)
    {
        const int w = source.getWidth();
        const int h = source.getHeight();
        FloatImage dx(w, h);
        FloatImage dy(w, h);
        FloatImage result(w, h);
        magnitudeInto(source, dx, dy, result);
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
    static void passe1DInto(const FloatImage& image, const std::vector<double>& u,
                            bool horizontal, bool dilatation, FloatImage& result)
    {
        const int r = static_cast<int>(u.size()) - 1;
        int effR = r;
        while (effR > 0 && u[effR] <= Tropical::OFF)
            --effR;

        const int w = image.getWidth();
        const int h = image.getHeight();
        const int pasX = horizontal ? 1 : 0;      // deplacement d'un voisin au suivant
        const int pasY = horizontal ? 0 : 1;
        const int margeX = horizontal ? r : 0;    // on ne sort pas de l'image dans le sens de la passe
        const int margeY = horizontal ? 0 : r;

        for (int y = margeY; y < h - margeY; y++) {
            for (int x = margeX; x < w - margeX; x++) {
                const double firstV = image.at(x - effR * pasX, y - effR * pasY);
                const double firstW = u[effR];
                double meilleur = dilatation ? (firstV + firstW) : (firstV - firstW);
                for (int d = -effR + 1; d <= effR; d++) {
                    const double poids = u[std::abs(d)];
                    const double v = image.at(x + d * pasX, y + d * pasY);
                    if (dilatation)
                        meilleur = std::max(meilleur, v + poids);
                    else
                        meilleur = std::min(meilleur, v - poids);
                }
                result.at(x, y) = meilleur;
            }
        }
    }

    // Passe 1D sans poids (cas plat) : on prend seulement le max ou le min
    static void plat1DInto(const FloatImage& image, int r, bool horizontal, bool prendreMax,
                           FloatImage& result)
    {
        const int w = image.getWidth();
        const int h = image.getHeight();
        const int pasX = horizontal ? 1 : 0;
        const int pasY = horizontal ? 0 : 1;
        const int margeX = horizontal ? r : 0;
        const int margeY = horizontal ? 0 : r;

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
    }

public:
    // Gradient tropical GENERIQUE 3x3 : meme squelette que Sobel::magnitudeGenericInto.
    // Poids precalcules dans b[3][3] hors boucle ; n'exploite ni b=0 ni symetries.
    static void gradientGeneric3x3Into(const FloatImage& image, const std::vector<double>& u,
                                       FloatImage& result)
    {
        double b[3][3];
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++)
                b[dy + 1][dx + 1] = u[std::abs(dx)] + u[std::abs(dy)];

        for (int y = 1; y < image.getHeight() - 1; y++) {
            for (int x = 1; x < image.getWidth() - 1; x++) {
                const double v0 = image.at(x - 1, y - 1);
                double dilation = v0 + b[0][0];
                double erosion = v0 - b[0][0];
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        if (dy == -1 && dx == -1)
                            continue;
                        const double v = image.at(x + dx, y + dy);
                        const double w = b[dy + 1][dx + 1];
                        dilation = std::max(dilation, v + w);
                        erosion = std::min(erosion, v - w);
                    }
                }
                result.at(x, y) = dilation - erosion;
            }
        }
    }

    static FloatImage gradientGeneric3x3(const FloatImage& image, const std::vector<double>& u)
    {
        FloatImage result(image.getWidth(), image.getHeight());
        gradientGeneric3x3Into(image, u, result);
        return result;
    }

    // Gradient tropical DIRECT : (2r+1)^2 voisins par pixel, poids precalcules hors boucle.
    static void gradientDirectInto(const FloatImage& image, const std::vector<double>& u,
                                   FloatImage& result)
    {
        const int r = static_cast<int>(u.size()) - 1;
        int effR = r;
        while (effR > 0 && u[effR] <= Tropical::OFF)
            --effR;

        const int size = 2 * effR + 1;
        std::vector<double> b(size * size);
        for (int dy = -effR; dy <= effR; dy++)
            for (int dx = -effR; dx <= effR; dx++)
                b[(dy + effR) * size + (dx + effR)] = u[std::abs(dx)] + u[std::abs(dy)];

        for (int y = r; y < image.getHeight() - r; y++) {
            for (int x = r; x < image.getWidth() - r; x++) {
                const double v0 = image.at(x - effR, y - effR);
                double dilation = v0 + b[0];
                double erosion = v0 - b[0];

                for (int dx = -effR + 1; dx <= effR; dx++) {
                    const double v = image.at(x + dx, y - effR);
                    const double w = b[dx + effR];
                    dilation = std::max(dilation, v + w);
                    erosion = std::min(erosion, v - w);
                }
                for (int dy = -effR + 1; dy <= effR; dy++) {
                    const double* bRow = &b[(dy + effR) * size];
                    for (int dx = -effR; dx <= effR; dx++) {
                        const double v = image.at(x + dx, y + dy);
                        const double w = bRow[dx + effR];
                        dilation = std::max(dilation, v + w);
                        erosion = std::min(erosion, v - w);
                    }
                }
                result.at(x, y) = dilation - erosion;
            }
        }
    }

    static FloatImage gradientDirect(const FloatImage& image, const std::vector<double>& u)
    {
        FloatImage result(image.getWidth(), image.getHeight());
        gradientDirectInto(image, u, result);
        return result;
    }

    // Gradient tropical SEPARABLE : 4 passes (dilatation x, dilatation y, erosion x, erosion y)
    static void gradientInto(const FloatImage& image, const std::vector<double>& u,
                             FloatImage& tmpH, FloatImage& dilation, FloatImage& erosion,
                             FloatImage& result)
    {
        const int r = static_cast<int>(u.size()) - 1;
        passe1DInto(image, u, true, true, tmpH);
        passe1DInto(tmpH, u, false, true, dilation);
        passe1DInto(image, u, true, false, tmpH);
        passe1DInto(tmpH, u, false, false, erosion);

        for (int y = r; y < image.getHeight() - r; y++)
            for (int x = r; x < image.getWidth() - r; x++)
                result.at(x, y) = dilation.at(x, y) - erosion.at(x, y);
    }

    static FloatImage gradient(const FloatImage& image, const std::vector<double>& u)
    {
        const int w = image.getWidth();
        const int h = image.getHeight();
        FloatImage tmpH(w, h);
        FloatImage dilation(w, h);
        FloatImage erosion(w, h);
        FloatImage result(w, h);
        gradientInto(image, u, tmpH, dilation, erosion, result);
        return result;
    }

    // Cas PLAT (tous les poids a 0), version directe : on ne fait aucune addition de poids
    static void gradientPlatDirectInto(const FloatImage& image, int r, FloatImage& result)
    {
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
    }

    static FloatImage gradientPlatDirect(const FloatImage& image, int r)
    {
        FloatImage result(image.getWidth(), image.getHeight());
        gradientPlatDirectInto(image, r, result);
        return result;
    }

    // Cas PLAT, version separable : 4 passes qui ne font que des max et des min
    static void gradientPlatInto(const FloatImage& image, int r,
                                 FloatImage& tmpH, FloatImage& maximum, FloatImage& minimum,
                                 FloatImage& result)
    {
        plat1DInto(image, r, true, true, tmpH);
        plat1DInto(tmpH, r, false, true, maximum);
        plat1DInto(image, r, true, false, tmpH);
        plat1DInto(tmpH, r, false, false, minimum);

        for (int y = r; y < image.getHeight() - r; y++)
            for (int x = r; x < image.getWidth() - r; x++)
                result.at(x, y) = maximum.at(x, y) - minimum.at(x, y);
    }

    static FloatImage gradientPlat(const FloatImage& image, int r)
    {
        const int w = image.getWidth();
        const int h = image.getHeight();
        FloatImage tmpH(w, h);
        FloatImage maximum(w, h);
        FloatImage minimum(w, h);
        FloatImage result(w, h);
        gradientPlatInto(image, r, tmpH, maximum, minimum, result);
        return result;
    }
};