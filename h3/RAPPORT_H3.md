# H3 - Impact de l'operateur de contours sur l'apprentissage

> **Question.** Un modele entraine sur les contours tropicaux converge-t-il
> plus vite et avec une meilleure precision qu'un modele entraine sur les
> contours de Sobel ?

## Protocole

- Donnees : BSDS500, splits officiels `train` / `val` / `test`. NYU Depth V2
  sert uniquement de transfert hors distribution.
- Entrainement : positifs = pixels marques par au moins 3 annotations (le nombre total d'annotations varie selon l'image) ;
  negatifs = pixels a plus de 3 px de toute annotation ; 400 positifs et 400 negatifs par image.
- Caracteristiques : gradient a trois echelles (sigma 1, 2, 4), moyenne,
  maximum et ecart-type sur des fenetres 3x3 et 7x7, statistiques de gris.
  Seul l'operateur de gradient change : Sobel 3x3 contre tropical plat 7x7.
- Amincissement : suppression des non-maxima le long du gradient, avec
  un Sobel de rayon 1 (identique pour les deux operateurs).
- Modele : regression logistique L2, Adam full-batch, lr = 0.0200, 400 epoques, memes hyperparametres
  pour les deux operateurs (aucun arret precoce, patience desactivee).
- Metrique principale : F_BSDS avec appariement biparti un-a-un, evalue
  annotation par annotation puis agrege (protocole Berkeley). tau = 0,0075 x diagonale de l'image, marge = 18 px.
- Metrique secondaire : F_consensus plusieurs-pour-un, conservee
  pour mesurer l'effet du changement de metrique.
- Seuil de decision : calibre sur 25 images de validation en maximisant F_BSDS, puis fige pour le test.
  Les 10 premieres images de validation servent aux trajectoires d'epoques et
  sont exclues de la calibration du seuil.
- Convergence : premiere epoque ou la metrique de tache atteint 95 % de sa
  meilleure valeur (F1 pixel au seuil 0,5, AUC, AP, F_BSDS au seuil fixe
  0,5), plus la premiere epoque du minimum de perte de validation. La
  trajectoire F_BSDS au seuil calibre est une analyse de sensibilite. La
  perte n'est pas commensurable entre operateurs et reste secondaire.
- Graines d'echantillonnage : 12345,777,2024.

## 1. Precision finale (200 images de test)

| Operateur | Seuil | P global | R global | F_BSDS global | F moyen/image | F_consensus |
|---|---:|---:|---:|---:|---:|---:|
| Sobel | 0,84 | 0,4163 | 0,5239 | **0,4640** | 0,4508 | 0,5840 |
| Tropical | 0,72 | 0,3848 | 0,5519 | **0,4534** | 0,4462 | 0,5885 |

`P/R/F global` est une micro-moyenne : les compteurs d'appariement sont
sommés sur toutes les images et annotations. `F moyen/image` est la moyenne
des F par image (agrégation macro du benchmark BSDS) et sert au bootstrap
apparié.

**Delta F_BSDS apparie par image (tropical - Sobel) = -0,0046** [IC 95 % bootstrap : -0,0086 ; -0,0005], d_z = -0,15. Images ou tropical gagne : 80 / 200 (egalites : 0).

Verdict precision : **Sobel est significativement plus precis**.

## 2. Courbe d'apprentissage

F_BSDS de test en fonction du nombre d'images d'entrainement, graine 12345.

| Images | Sobel | Tropical | Delta |
|---:|---:|---:|---:|
| 1 | 0,4091 | 0,4180 | +0,0089 |
| 2 | 0,4297 | 0,3935 | -0,0362 |
| 5 | 0,4294 | 0,4276 | -0,0018 |
| 10 | 0,4280 | 0,4270 | -0,0010 |
| 25 | 0,4232 | 0,4320 | +0,0088 |
| 50 | 0,4204 | 0,4250 | +0,0046 |
| 100 | 0,4332 | 0,4235 | -0,0097 |
| 200 | 0,4346 | 0,4337 | -0,0009 |

Sur les petites tailles (<= 10 images), Delta F_BSDS moyen = -0,0075.

Courbe : `learning_curve.svg`.

## 3. Vitesse de convergence

Modele plein (200 images), graine 12345. 0 = cible non atteinte.

| Operateur | F1-95 | AUC-95 | AP-95 | Ftau@0,5-95 | perte-95 | min perte val |
|---|---:|---:|---:|---:|---:|---:|
| Sobel | 5 | 1 | 1 | 1 | 110 | 0,42714 |
| Tropical | 5 | 1 | 1 | 1 | 135 | 0,43901 |

Critere complementaire : premiere epoque ou 95 % du gain
initial -> meilleur est atteint.

| Critere | Sobel | Tropical | Avantage |
|---|---:|---:|---|
| F1 pixel @0,5 | 30 | 30 | egalite |
| AUC | 315 | 285 | tropical |
| AP | 300 | 275 | tropical |
| Ftau @0,5 | 1 | 5 | non exploitable |
| Ftau calibre | 70 | 25 | tropical |
| Perte de validation | 110 | 135 | Sobel |

Le Ftau @0,5 n'entre pas dans le decompte : sa trajectoire se degrade
apres les premieres epoques (derive de calibration), donc son « gain »
n'est pas un temps de convergence exploitable. Le critere pre-specifie
(95 % du maximum) reste reporte ci-dessus ; il sature pour AUC et AP et
ne permet pas, seul, de conclure sur la vitesse.

Sur le gain, le tropical atteint 95 % plus tot pour 3 criteres, Sobel pour 1, egalite pour 1 (sur 5).

Une seule graine et 10 images de convergence : ces epoques sont descriptives et sans
intervalle de confiance.

Verdict sur le critere pre-specifie (95 % du maximum) : **vitesses de convergence comparables sur les metriques de tache** (0 criteres gagnes par tropical, 0 par Sobel, 4 a egalite, sur 4).

Cibles de perte de validation (secondaire) :

| Operateur | <= 0,50 | <= 0,47 | <= 0,45 | <= 0,44 |
|---|---:|---:|---:|---:|
| Sobel | 5 | 5 | 25 | 50 |
| Tropical | 5 | 25 | 95 | 335 |

La perte de validation depend de l'echelle des caracteristiques et ne
mesure pas directement la qualite des contours ; elle est reportee pour
la transparence, pas comme critere principal.

Les deux minima de perte tombent a la derniere epoque evaluee (400) :
ce sont des minima censes, pas des points de convergence ; la perte
diminue encore en fin d'entrainement.

Trajectoire F_BSDS sur les images de convergence :

| Epoque | Sobel @0,5 | Tropical @0,5 | Sobel calibre | Tropical calibre |
|---:|---:|---:|---:|---:|
| 10 | 0,3910 | 0,4031 | 0,3983 | 0,4127 |
| 25 | 0,3638 | 0,3799 | 0,4121 | 0,4254 |
| 50 | 0,3673 | 0,3963 | 0,4148 | 0,4328 |
| 100 | 0,3665 | 0,3969 | 0,4256 | 0,4381 |
| 200 | 0,3682 | 0,3947 | 0,4329 | 0,4422 |
| 400 | 0,3690 | 0,3860 | 0,4397 | 0,4420 |

Le seuil 0,5 est le critere de convergence pre-specifie (aucune
calibration, aucune fuite). La colonne « calibre » utilise un seul seuil,
choisi sur d'autres images de validation puis fige pour toutes les
epoques : c'est une analyse de sensibilite, pas une reoptimisation par
epoque. Courbes : `convergence.svg` (F_BSDS) et `convergence_loss.svg`
(perte de validation).

## 4. Robustesse multi-graines

Modele plein, 100 images de test, plusieurs tirages d'echantillons.

| Operateur | F_BSDS moyen | Ecart-type | Graines |
|---|---:|---:|---:|
| Sobel | 0,4401 | 0,0046 | 3 |
| Tropical | 0,4394 | 0,0006 | 3 |

| Graine | Sobel | Tropical | Delta |
|---|---:|---:|---:|
| 12345 | 0,4432 | 0,4399 | -0,0033 |
| 2024 | 0,4348 | 0,4387 | +0,0039 |
| 777 | 0,4423 | 0,4396 | -0,0027 |

Delta F_BSDS moyen sur les graines = -0,0007 +/- 0,0040 (n = 3). Chaque graine est evaluee sur les 100 premieres images de test avec son propre seuil : ces valeurs
mesurent la variabilite inter-graines, pas l'effet principal mesure
sur les 200 images au seuil du modele principal.

## 5. Cout

| Operateur | Etape | Images | Total (s) | s/image | Operateur (s) | Operateur s/image |
|---|---|---:|---:|---:|---:|---:|
| Sobel | train_pool | 200 | 20,8 | 0,1038 | 2,7 | 0,0133 |
| Sobel | val_pool | 100 | 9,8 | 0,0984 | 1,3 | 0,0127 |
| Sobel | test | 200 | 26,3 | 0,1315 | 2,2 | 0,0112 |
| Tropical | train_pool | 200 | 12,5 | 0,0624 | 3,0 | 0,0148 |
| Tropical | val_pool | 100 | 6,2 | 0,0619 | 1,5 | 0,0148 |
| Tropical | test | 200 | 17,9 | 0,0893 | 3,0 | 0,0152 |

Le cout total inclut lecture JPEG/MAT, echantillonnage, flou, operateur
et statistiques. Seule la colonne `Operateur` isole le gradient, mais elle
est mesuree sequentiellement (Sobel puis tropical) : les controles a support
egal donnent des rapports opposes (0,80x et 1,31x) et le meme Sobel 3x3
varie de 0,0068 a 0,0112 s/image entre runs. Aucun ratio tropical/Sobel ne
doit etre lu comme un effet de l'operateur sans benchmark repete et
randomise.

Temps d'entrainement du modele plein (indicatif, meme code) : Sobel = 9,6 s, Tropical = 6,5 s.

Rapport tropical / Sobel sur le gradient seul (test final) : 1,36, non reproduit par les controles a support
egal et non attribuable a l'operateur. Le rapport brut des totaux (0,68) est reporte pour l'audit, pas comme
mesure de l'operateur.

## 6. Transfert hors distribution (NYU Depth V2)

| Operateur | Verite | Images | Seuil | P global | R global | F global |
|---|---|---:|---:|---:|---:|---:|
| Sobel | depth | 50 | 0,84 | 0,4621 | 0,4188 | 0,4394 |
| Sobel | labels | 50 | 0,84 | 0,5530 | 0,3717 | 0,4445 |
| Tropical | depth | 50 | 0,72 | 0,4644 | 0,4263 | 0,4445 |
| Tropical | labels | 50 | 0,72 | 0,5567 | 0,3789 | 0,4509 |

`depth` = discontinuites de profondeur (seuil 0.0500 m/px, amincies) ; `labels` = frontieres de segmentation. Aucune
n'est une annotation humaine : ces scores sont indicatifs et ne
remplacent pas le benchmark BSDS.

## 7. Reponse a H3

**Precision.** Sobel est significativement plus precis. Delta F_BSDS = -0,0046 [-0,0086 ; -0,0005], soit -0,99 % relatif, avec 80 gains sur 200 images. La metrique consensus secondaire donne 0,5840 (Sobel) et 0,5885 (tropical).

**Convergence.** vitesses de convergence comparables sur les metriques de tache (0 / 4 criteres de tache en faveur du
tropical). Sur la perte de validation, 95 % de la baisse est atteint a
l'epoque 110 (Sobel) et 135 (tropical) ; le minimum de perte arrive a
l'epoque 400 (Sobel) et 400 (tropical), c'est-a-dire a la derniere epoque evaluee (minimum censure).

Trois des quatre metriques de tache (AUC, AP, Ftau@0,5) atteignent
deja 95 % de leur maximum des la premiere evaluation ; le F1 pixel
l'atteint a l'epoque 5, pour les deux operateurs. Le critere
pre-specifie sature donc et ne peut pas, seul, departager les
vitesses. Le F_BSDS @0,5 culmine tot
puis derive a la baisse (voir le tableau de la section 3), donc ce
jalon n'est pas un indicateur de convergence fiable non plus. Le
critere complementaire (95 % du gain initial -> meilleur) donne un
tableau mixte : tropical plus tot sur 3 criteres, Sobel sur 1, egalite sur 1, sans dominance claire.

**Efficacite en donnees.** Delta F_BSDS moyen sur les petites tailles
(<= 10 images) = -0,0075.

**Compromis.** Sur le gradient seul, le tropical coute 1,36 fois le temps de Sobel (test final) dans ce run ;
mais les controles a support egal mesurent des rapports incoherents
(0,80x et 1,31x) et le meme Sobel 3x3 varie de 0,0068 a 0,0112 s/image
entre runs. Cette mesure sequentielle n'est pas attribuable a l'operateur
et ne doit pas etre presentee comme un surcout fiable ; un benchmark
repete en ordre randomise est requis.

**Conclusion.** Sobel est plus precis sur le test BSDS, tandis que le
tropical atteint plus tot 95 % du gain sur une partie des metriques
de convergence (AUC, AP, Ftau calibre) mais pas sur le F1 ni la perte.
Les deux operateurs echangent un avantage contre un autre, sans
dominance nette : l'effet de precision est petit (0,99 %),
la metrique consensus secondaire favorise le tropical, la variabilite
inter-graines (0,0040) est du meme ordre que l'effet,
et le cout du gradient tropical n'est pas attribuable (ratio 1,36x dans ce run,
non reproduit par les controles a support egal).

## 8. Limites

- Un seul modele lineaire (regression logistique). Les conclusions ne
  s'etendent pas directement a un CNN ni a un autre classifieur.
- Le contraste principal compare Sobel 3x3 et tropical plat 7x7 : taille de fenetre et
  non-linearite tropicale restent confondues. Les controles a support
  egal sont produits par des runs separes (`--sobel-support 7`,
  `--tropical-variant flat3`) analyses par `h3_compare` ; ils ne sont
  pas fusionnes dans ce rapport.
- Le nombre d'annotations humaines varie selon l'image ; l'entrainement
  utilise un seuil de votes, l'evaluation agrege toutes les annotations.
- Un seul seuil de decision par operateur, calibre sur la validation ;
  la courbe precision-rappel complete n'est pas reportee.
- NYU n'a pas de verite terrain humaine ; les deux verites derivees sont
  indicatives.
- Les courbes d'apprentissage utilisent 50 images de test, le resultat final 200.

## 9. Reproduire

```bash
cd h3 && cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
ctest --test-dir build --output-on-failure
./build/h3_experiment --bsr-root data/BSR/BSDS500/data \
  --nyu /mnt/disk/Download/nyu_depth_v2_labeled.mat \
  --out results/full --train-sizes 1,2,5,10,25,50,100,200 \
  --pos 400 --neg 400 --max-epochs 400 --eval-every 5 \
  --lr 0.0200 --l2 0.001000 --threshold-images 25 --convergence-images 10 \
  --test-curve-limit 50 --test-final-limit 0 --seed-test-limit 100 --nyu-limit 50 \
  --seeds 12345,777,2024 --sobel-support 3 --tropical-variant flat7 --nms-radius 1 \
  --tau-scale 0.007500
./build/h3_report results/full
./build/h3_plot results/full
```
