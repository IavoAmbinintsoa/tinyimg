# TinyIMG

Petit programme C++ qui detecte les contours d'une image PPM.

## Pipeline

1. Chargement de l'image PPM et conversion en niveaux de gris.
2. Lissage gaussien (sigma 1) pour reduire le bruit.
3. Calcul du gradient avec Sobel par defaut, ou avec l'operateur tropical.
4. Amincissement des contours (NMS), puis seuillage relatif (20 % du maximum).
5. Enregistrement des contours en niveaux de gris dans une image PPM.

## Image de pipeline

![Pipeline de détection des contours](docs/pipeline_contours_sobel_tropical.svg)

## Compilation

```bash
g++ main.cpp -o tinyimg
```

## Utilisation

```bash
./tinyimg data/input.ppm data/output.ppm
```

Pour utiliser l'operateur tropical :

```bash
./tinyimg data/input.ppm data/output.ppm tropical
```

## Hypothese H1 (precision)

Compare la precision `F_tau` du gradient tropical et de Sobel sur 100 images de test synthetiques.
Les parametres sont regles sur 40 autres images.

```bash
g++ -std=c++17 -O2 h1.cpp -o h1
./h1          # environ 9 minutes, resultats dans results/h1
```

Rapport : [docs/H1_rapport.md](docs/H1_rapport.md)
