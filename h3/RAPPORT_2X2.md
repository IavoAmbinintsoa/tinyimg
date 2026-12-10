# H3 - Plan 2x2 support x non-linearite

3 graines (12345 777 2024). Cellules et contrastes par
image : graine 12345, 200 images de test, NMS 3x3 et marge 18 px ;
robustesse inter-graines : F moyen/image sur les trois graines. Les
cellules sont lues dans `tropical3` (support 3) et `sobel7` (support 7) ;
le run `full` sert de controle de coherence.

## 1. Cellules

| Cellule | Seuil | F_BSDS global | F moyen/image | Images |
|---|---:|---:|---:|---:|
| Sobel 3x3 | 0,84 | 0,4640 | 0,4508 | 200 |
| Tropical 3x3 | 0,85 | 0,4638 | 0,4495 | 200 |
| Sobel 7x7 | 0,77 | 0,4598 | 0,4491 | 200 |
| Tropical 7x7 | 0,72 | 0,4534 | 0,4462 | 200 |

Controle de coherence avec le run de reference (ecart maximal par
image) : Sobel 3x3 = 0,000000, tropical 7x7 = 0,000000.

## 2. Contrastes apparies par image

Delta = gauche - droite ; IC bootstrap 95 % (10 000 tirages).

| Contraste | Delta F | IC 95 % | d_z | Gains | n |
|---|---:|---|---:|---:|---:|
| Support, Sobel (7x7 - 3x3) | -0,0017 | [-0,0048 ; 0,0014] | -0,08 | 88 | 200 |
| Support, tropical (7x7 - 3x3) | -0,0033 | [-0,0076 ; 0,0010] | -0,10 | 86 | 200 |
| Non-linearite, 3x3 (tropical - Sobel) | -0,0013 | [-0,0026 ; 0,0001] | -0,13 | 97 | 200 |
| Non-linearite, 7x7 (tropical - Sobel) | -0,0029 | [-0,0051 ; -0,0007] | -0,18 | 75 | 200 |
| Interaction (T7-T3) - (S7-S3) | -0,0016 | [-0,0043 ; 0,0011] | -0,08 | 92 | 200 |

## 3. Robustesse inter-graines

F moyen/image sur 100 images de test par graine ; les
contrastes de la section 2 utilisent la graine 12345 sur 200 images.

| Graine | Sobel 3x3 | Tropical 3x3 | Delta 3 | Sobel 7x7 | Tropical 7x7 | Delta 7 |
|---|---:|---:|---:|---:|---:|---:|
| 12345 | 0,4432 | 0,4425 | -0,0007 | 0,4422 | 0,4399 | -0,0023 |
| 777 | 0,4423 | 0,4371 | -0,0052 | 0,4420 | 0,4396 | -0,0024 |
| 2024 | 0,4348 | 0,4371 | 0,0023 | 0,4386 | 0,4387 | 0,0001 |

Moyenne +/- ecart-type sur les graines : Sobel 3x3 = 0,4401 +/- 0,0046, tropical 3x3 = 0,4389 +/- 0,0031, Sobel 7x7 = 0,4409 +/- 0,0020, tropical 7x7 = 0,4394 +/- 0,0006.

## 4. Cout de l'operateur

Secondes par image, gradient seul (hors flou et statistiques), moyenne des
trois etapes d'extraction (train, validation, test) et plage observee :

| Cellule | Cout moyen (s/image) | Plage | Rapport tropical/Sobel (meme run) |
|---|---:|---:|---:|
| Sobel 3x3 | 0,0093 | [0,0068 ; 0,0106] | - |
| Tropical 3x3 | 0,0074 | [0,0074 ; 0,0075] | 0,80x |
| Sobel 7x7 | 0,0140 | [0,0128 ; 0,0147] | - |
| Tropical 7x7 | 0,0183 | [0,0158 ; 0,0198] | 1,31x |

Les deux controles a support egal donnent des rapports opposes : 0,80x en 3x3 et 1,31x en 7x7. Le run de reference donne 1,20x (tropical 7x7 vs Sobel 3x3). Le meme Sobel 3x3 vaut 0,0093 s/image ici contre 0,0124 s/image dans le run de reference. La variabilite inter-runs depasse
l'effet operateur : ces mesures ne permettent pas d'attribuer un surcout
fiable a la non-linearite tropicale. Le support 7x7 semble couter environ
1,5 a 2,5 fois le 3x3, egalement a confirmer par un benchmark repete en
ordre randomise.

## 5. Lecture

Les effets de support et de non-linearite sont petits et doivent etre
lus avec leurs IC. L'interaction mesure si l'effet de la non-linearite
depend du support ; un IC qui contient zero ne permet pas de conclure.
Ces resultats sont descriptifs : 3 graines, un seul modele lineaire.
