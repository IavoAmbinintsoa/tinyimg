# H3 — Impact de l'opérateur de contours sur l'apprentissage

## Question

> **H3** : un modèle entraîné sur les contours tropicaux converge-t-il plus vite et
> avec une meilleure précision qu'un modèle entraîné sur les contours de Sobel ?

Le protocole ci-dessous est défini pour cette expérience. Le seul PDF présent dans
le dépôt (`docs/cs180_disc2_solutions.pdf`) est un corrigé CS180 sur le sténopé et
le RGB : il ne contient aucun résultat H3, aucun chiffre sur les contours, Sobel,
l'algèbre tropicale ou la régression logistique. Il n'y a donc **pas de résultat H3
antérieur à revérifier** ; les chiffres produits ici sont des mesures nouvelles.

## Données

| Jeu | Usage | Taille |
|---|---|---|
| BSDS500 `train` | entraînement | 200 images |
| BSDS500 `val` | sélection du modèle et calibration du seuil | 100 images |
| BSDS500 `test` | test final | 200 images |
| NYU Depth V2 `nyu_depth_v2_labeled.mat` | transfert hors distribution | 1 449 images (50 utilisées) |

Les images BSDS500 sont lues en JPEG (`libjpeg`). Les annotations
`groundTruth/*.mat` (MATLAB v5) sont lues avec `libmatio` et converties du
column-major MATLAB vers l'ordre ligne par ligne de l'image.

* **Positif** : pixel marqué comme contour par au moins **3 des 6 annotateurs**.
* **Négatif** : pixel situé à plus de **3 px** de toute annotation (union des 6).
* Échantillonnage **équilibré** : 400 positifs et 400 négatifs par image, tirés
  avec une graine fixe. Les deux opérateurs voient exactement les mêmes pixels
  pour une graine donnée.
* Marge de **16 px** ignorée sur chaque bord (les filtres laissent un bord nul).

NYU sert uniquement de test de transfert : les frontières sont déduites des
changements de label de segmentation profondeur (MATLAB 7.3/HDF5, lu avec l'API
HDF5 C). Ce ne sont pas des annotations humaines ; les scores NYU ne sont donc
pas comparables aux scores BSDS500.

## Caractéristiques (identiques pour les deux opérateurs)

À chaque échelle σ ∈ {1, 2, 4} :

```
I_σ = flou gaussien(I, σ)
G_σ = opérateur de gradient(I_σ)        ← SEULE différence : Sobel ou tropical
```

Pour chaque `G_σ`, six descripteurs : `G`, moyenne 3×3, max 3×3, moyenne 7×7,
max 7×7, écart-type 7×7. Plus trois descripteurs globaux : niveau de gris,
moyenne 7×7, écart-type 7×7. Total : **21 caractéristiques**.

* **Sobel** : `‖∇I‖₂ / 8`, noyaux 3×3 (convention H1).
* **Tropical** : `δ_b(I) − ε_b(I)`, fenêtre 7×7, poids séparables
  `b(dx,dy) = u[|dx|] + u[|dy|]`, avec `u = (0, −4, −1.5, −13.5)` (poids réglés
  dans H1 sur images synthétiques). Seuls `+`, `max`, `min` sont utilisés.

Les caractéristiques sont standardisées avec la moyenne et l'écart-type de
l'ensemble d'entraînement. Cette standardisation est **par modèle** : le fait que
la réponse tropicale ait une échelle différente de celle de Sobel ne crée donc
aucun avantage artificiel.

L'amincissement (NMS) utilise la direction du gradient de Sobel pour les deux
opérateurs, comme dans H1 : seule la **force** du contour change.

## Modèle

Régression logistique binaire avec régularisation L2 :

```
p(y = 1 | x) = σ(b + w · x)
perte = moyenne[ log(1 + exp(−(2y−1)(b + w · x))) ] + (λ/2)‖w‖²
```

* Optimiseur : Adam full-batch, `lr = 0.02`, `λ = 1e-3`, **400 époques**.
* Aucun arrêt précoce : on veut la courbe complète.
* Sélection du modèle : époque de meilleur F1 pixel sur l'ensemble de validation
  équilibré (80 000 pixels), seuil 0,5.
* Le seuil de décision est **recalibré** après l'entraînement sur 25 images de
  validation, en balayant 0,01 à 0,99 et en maximisant le F_τ moyen (même métrique
  que le test). Le seuil est ensuite figé pour le test.

## Métriques

**Précision (H3)** — sur les 200 images de test BSDS500 :

* `P`, `R`, `F_τ = 2PR/(P+R)`, avec appariement plusieurs-pour-un et tolérance
  `τ = 4,3 px` (protocole H1).
* ΔF apparié par image (tropical − Sobel), intervalle de confiance bootstrap à
  95 % (2 000 tirages), nombre d'images où tropical gagne.
* Courbe d'apprentissage : F_τ de test en fonction du nombre d'images
  d'entraînement (1, 2, 5, 10, 25, 50, 100, 200).

**Vitesse de convergence** — sur la validation :

* première époque où la perte de validation atteint 0,50 / 0,47 / 0,45 / 0,44 ;
* époque où 95 % de la baisse totale de perte est réalisée ;
* perte de validation minimale atteinte.

**Coût** — temps d'extraction des caractéristiques par image et temps
d'entraînement, mesurés en C++ (`std::chrono`).

**Robustesse** — le modèle plein est réentraîné avec trois graines
d'échantillonnage (12 345, 777, 2024) ; on reporte moyenne ± écart-type du F_τ et
le ΔF par graine.

## Contrôles

* Mêmes images, mêmes pixels (à graine égale), mêmes hyperparamètres, même
  optimiseur, même nombre d'époques, même NMS, même grille de seuil.
* Seul l'opérateur de gradient change.
* Trois graines pour vérifier que le résultat ne dépend pas d'un tirage.
* Test final sur 200 images jamais utilisées pour l'entraînement ni pour le seuil.

## Limites assumées

* Un seul opérateur tropical représentatif (pondéré 7×7). La fenêtre 7×7 diffère
  de la fenêtre 3×3 de Sobel ; le confondant « taille de fenêtre » n'est pas isolé
  ici (H2/H1 contiennent déjà une comparaison flat 3×3 vs pondéré 7×7).
* Les annotations humaines BSDS500 sont bruitées et incomplètes ; le seuil de
  consensus (≥ 3 votes) est un choix de protocole.
* NYU n'a pas de vérité terrain humaine : c'est un test de transfert indicatif.
* Une seule architecture (régression logistique linéaire). Les conclusions ne
  s'étendent pas nécessairement à un CNN.

## Résultats (run de référence)

Le rapport complet, les tableaux et les courbes SVG sont dans
`RAPPORT_H3.md` et `results/full/`.

* **Précision** (200 images de test) : F_τ = 0,6588 (Sobel) contre 0,6623
  (tropical), ΔF = +0,0035 [IC 95 % : 0,0013 ; 0,0058], tropical gagnant sur
  128/200 images. L'écart est significatif mais petit (0,5 % relatif).
* **Convergence** : Sobel atteint 95 % de la baisse de perte de validation en
  110 époques, le tropical en 155. Sur le F1 pixel, les deux saturent dès
  l'époque 1 : ce jalon ne les distingue pas. Le tropical ne converge donc pas
  plus vite.
* **Coût** : l'extraction tropicale est ≈ 1,72× plus lente par image.
* **NYU** (hors distribution, indicatif) : 0,5706 (Sobel) contre 0,5811
  (tropical).

En résumé : le tropical est légèrement plus précis, mais il ne converge pas
plus vite et coûte plus cher.

## Reproduire

```bash
cd h3
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

./build/h3_experiment \
  --bsr-root data/BSR/BSDS500/data \
  --nyu /mnt/disk/Download/nyu_depth_v2_labeled.mat \
  --out results/full \
  --train-sizes 1,2,5,10,25,50,100,200 \
  --max-epochs 400 --eval-every 5 --lr 0.02 \
  --threshold-images 25 --test-curve-limit 50 --test-final-limit 0 \
  --seed-test-limit 100 --nyu-limit 50 \
  --seeds 12345,777,2024

./build/h3_report results/full
./build/h3_plot results/full
cp results/full/RAPPORT_H3.md RAPPORT_H3.md
```

Sous ce shell, le montage réel de `/mnt/disk` est visible via
`/proc/1081/root/mnt/disk/Download/nyu_depth_v2_labeled.mat` (le namespace du
shell d'outils est isolé).

Les résultats sont écrits dans `results/full/` ; `summary.txt` contient la
synthèse, les CSV le détail.
