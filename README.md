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

## Compilation sans optimisation

```bash
g++ -O0 -std=c++17 main.cpp -o tinyimg_O0
```

## Compilation avec optimisation

```bash
g++ -O2 -std=c++17 main.cpp -o tinyimg_O2
```

`-O0` est le niveau par défaut de `g++` : compiler sans option donne le même résultat.
`-std=c++17` est nécessaire car le code utilise `std::clamp`.
Les deux exécutables ont des noms différents pour pouvoir comparer les temps.

## Utilisation

Détection de contours avec Sobel (méthode par défaut) :

```bash
./tinyimg_O2 data/input.ppm data/output_sobel.ppm
```

Détection de contours avec l'opérateur tropical :

```bash
./tinyimg_O2 data/input.ppm data/output_tropical.ppm tropical
```

## Hypothese H1 (precision)

Compare la precision `F_tau` du gradient tropical et de Sobel sur 100 images de test synthetiques.
Les parametres sont regles sur 40 autres images.

```bash
g++ -std=c++17 -O2 h1.cpp -o h1
./h1          # environ 9 minutes, resultats dans results/h1
```

Rapport : [docs/H1_rapport.md](docs/H1_rapport.md)

Mesure du coût de l'opérateur de gradient (hypothèse H2), avec 40 exécutions :

```bash
./tinyimg_O2 data/input.ppm bench 40
```

Le mode `bench` affiche la médiane (en ms et en ns/pixel) de `Sobel::magnitude`,
de `Tropical::gradientSameSkeleton` (3×3) et du `Tropical::gradient` du dépôt (7×7).
Seul l'opérateur est mesuré : le lissage, l'amincissement et le seuillage ne le sont pas.
