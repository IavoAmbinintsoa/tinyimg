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
./tinyimg_O2 data/input_1.ppm data/output_sobel.ppm
```

Détection de contours avec l'opérateur tropical :

```bash
./tinyimg_O2 data/input_1.ppm data/output_tropical.ppm tropical
```

## Hypothese H1 (precision)

Compare la precision `F_tau` du gradient tropical et de Sobel sur 100 images de test synthetiques.
Les parametres sont regles sur 40 autres images.

```bash
g++ -std=c++17 -O2 h1.cpp -o h1
./h1          # environ 9 minutes, resultats dans results/h1
```

Rapport : [docs/H1_rapport.md](docs/H1_rapport.md)

Benchmark H2 : générique contre générique, séparables contre séparables, puis tropical pondéré 7×7 direct contre séparable. Chaque comparaison s'exécute sur trois tailles et affiche médiane ± MAD. Compiler avec les options à comparer :

```bash
g++ -O2 -std=c++17 main.cpp -o tinyimg_O2
g++ -O3 -std=c++17 main.cpp -o tinyimg_O3
g++ -O3 -march=native -std=c++17 main.cpp -o tinyimg_native
```

Lancer 20 mesures par opérateur sur chaque image à sa taille native (remplacer le binaire pour changer les options) :

```bash
./tinyimg_O2 data/input_1.ppm bench-native 20
./tinyimg_O2 data/input2.ppm bench-native 20
./tinyimg_O2 data/input3.ppm bench-native 20
```

Le nombre final est le nombre de mesures par opérateur. Le lissage et le redimensionnement sont exclus du chronométrage.

Tester l'équivalence des variantes sur les trois images :

```bash
g++ -O2 -std=c++17 tests/separable_test.cpp -o test_separable
./test_separable data/input_1.ppm data/input2.ppm data/input3.ppm
```
