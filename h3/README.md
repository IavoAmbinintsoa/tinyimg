# H3 — Impact de l'opérateur de contours sur l'apprentissage

## Question

> **H3** : un modèle entraîné sur les contours tropicaux converge-t-il plus vite et
> avec une meilleure précision qu'un modèle entraîné sur les contours de Sobel ?

Les répertoires `results/` contiennent des mesures produites avant le branchement
de H3 sur les opérateurs partagés. Leurs `run_config.csv` ne consignent pas
l'implémentation ; ces fichiers sont donc des archives exploratoires et ne valident
pas le code actuel. Il faut régénérer les résultats avant de les utiliser comme
résultats scientifiques. Les nouveaux runs inscrivent désormais l'implémentation,
la configuration, l'échelle des intensités et les bords dans `run_config.csv`.

## Données

| Jeu | Usage | Taille |
|---|---|---|
| BSDS500 `train` | entraînement | 200 images |
| BSDS500 `val` | sélection du modèle, calibration du seuil, trajectoires | 100 images |
| BSDS500 `test` | test final | 200 images |
| NYU Depth V2 `nyu_depth_v2_labeled.mat` | transfert hors distribution | 1 449 images (50 utilisées) |

Les images BSDS500 sont lues en JPEG (`libjpeg`). Les annotations
`groundTruth/*.mat` (MATLAB v5) sont lues avec `libmatio`, en corrigeant le
column-major MATLAB vers l'ordre ligne par ligne de l'image.

## Protocole d'annotation

Le nombre d'annotations humaines **varie d'une image à l'autre** (généralement 5
à 7 dans BSDS500). Deux protocoles distincts sont utilisés et documentés :

* **Entraînement** : positif = pixel marqué par au moins **3 annotations** ;
  négatif = pixel situé à plus de **3 px** de toute annotation. Échantillonnage
  équilibré (400 positifs / 400 négatifs par image), graine fixe ; les deux
  opérateurs voient exactement les mêmes pixels.
* **Évaluation H3** : chaque annotation humaine est évaluée **séparément**, puis les
  compteurs sont agrégés. H3 utilise un appariement biparti de cardinalité maximale
  (Hopcroft--Karp) et sa propre agrégation ; ce calcul n'est pas l'évaluateur officiel
  Berkeley (CSA++), donc ses scores ne doivent pas être assimilés aux scores publiés.
  Ce n'est pas une vérité consensus, et le nombre d'annotations par image intervient
  dans l'agrégat.

La marge de bord est de **18 px** : rayon de flou maximal (12) + rayon de support
(3) + rayon des statistiques (3), indépendamment de l'opérateur.

NYU sert uniquement de test de transfert. Deux vérités dérivées sont calculées :
discontinuités de profondeur (seuil 0,05 m/px, amincies) et frontières des labels
de segmentation. Aucune n'est une annotation humaine : les scores NYU sont
indicatifs et ne remplacent pas BSDS500.

## Caractéristiques (identiques pour les deux opérateurs)

À chaque échelle σ ∈ {1, 2, 4} :

```
I_σ = flou gaussien(I, σ)
G_σ = opérateur de gradient(I_σ)        ← SEULE différence : Sobel ou tropical
```

Pour chaque `G_σ`, six descripteurs : `G`, moyenne 3×3, max 3×3, moyenne 7×7,
max 7×7, écart-type 7×7. Plus trois descripteurs globaux : niveau de gris,
moyenne 7×7, écart-type 7×7. Total : **21 caractéristiques**.

* **Sobel 3×3** (référence) : appel direct à `Sobel::magnitude` dans le cœur
  TinyIMG, avec sa réponse `sqrt(gx² + gy²) / 8`.
* **Tropical plat 3×3** (référence du programme principal) : poids retournés par
  `Tropical::flat3x3()`, transmis à `Tropical::gradient`. C'est la comparaison
  principale de H3 : les deux fonctions du cœur reçoivent la même image lissée.
* **Expériences secondaires** : le tropical plat 7×7 et pondéré 7×7 appellent aussi
  `Tropical::gradient`, mais utilisent des configurations H3 distinctes de celle du
  programme principal. `--sobel-support 7` utilise `sobelMagnitude7Experimental`,
  une variante propre à H3, absente du cœur TinyIMG.

L'adaptateur convertit les valeurs de `GrayImage` (`float`) en `FloatImage`
(`double`), sans changer l'intensité (les niveaux de gris H3 restent dans l'échelle
0–255), puis reconvertit la sortie en `float`. Aucune normalisation, saturation ou
correction d'échelle n'est ajoutée : Sobel conserve le facteur `/8`, le tropical
renvoie la différence brute dilatation-érosion. Les deux réponses peuvent donc
avoir des amplitudes différentes ; la standardisation des caractéristiques est
faite ensuite, séparément pour chaque modèle.

Les bords suivent les fonctions appelées : Sobel 3×3 laisse un pixel à zéro ;
`Tropical::gradient` laisse toujours trois pixels à zéro, y compris avec les poids
`flat3x3` (sa boucle parcourt une fenêtre 7×7). Le flou gaussien H3 est appliqué
avant l'opérateur avec les mêmes σ ∈ {1, 2, 4} pour les deux modèles ; chaque
échelle est passée directement aux fonctions du cœur. Le NMS à rayon 1 emploie
également `Sobel::direction` du cœur. Les options 7×7 restent secondaires et sont
étiquetées selon leur implémentation dans chaque `run_config.csv`.

Les caractéristiques sont standardisées avec la moyenne et l'écart-type de
l'ensemble d'entraînement, **par modèle** : une échelle tropicale différente de
celle de Sobel ne crée aucun avantage artificiel.

L'amincissement (NMS) utilise la direction du gradient d'un Sobel de rayon
`--nms-radius` (défaut 1, soit 3×3) pour les deux opérateurs. `--nms-radius 3`
(7×7) et `--nms-radius 0` (aucun NMS) servent à l'ablation ; le NMS est **fixé**
dans l'expérience principale pour ne pas avantager un opérateur.

## Modèle

Régression logistique binaire avec régularisation L2 :

```
p(y = 1 | x) = σ(b + w · x)
perte = moyenne[ log(1 + exp(−(2y−1)(b + w · x))) ] + (λ/2)‖w‖²
```

* Optimiseur : Adam full-batch, `lr = 0.02`, `λ = 1e-3`, **400 époques**.
* Aucun arrêt précoce : on veut la courbe complète. Patience désactivée.
* Époque retenue : meilleur F1 pixel au seuil 0,5 sur la validation équilibrée ;
  en cas d'égalité, la perte de validation la plus basse tranche.
* Le seuil de décision est calibré après l'entraînement sur 25 images de
  validation (distinctes des 10 images utilisées pour les trajectoires), en
  balayant 0,01 à 0,99 et en maximisant le **F_BSDS global**. Il est ensuite figé
  pour le test et pour toutes les époques des trajectoires.

## Métriques

**Précision (H3)** — sur les 200 images de test BSDS500 :

* `F_BSDS` avec **appariement biparti un-à-un** (cardinalité maximale,
  Hopcroft–Karp), évalué annotation par annotation. Tolérance
  `τ = 0,0075 × diagonale` de l'image (ou `--tau` fixe).
* `P`, `R`, `F` **globaux** (micro-moyenne : compteurs sommés sur toutes les
  images et annotations) et `F` **moyen par image** (macro-moyenne du benchmark
  BSDS). Ce dernier sert au ΔF apparié par image et au bootstrap (10 000
  tirages), avec nombre d'images où tropical gagne.
* Métrique **consensus plusieurs-pour-un**, conservée en secondaire pour mesurer
  l'effet du changement de métrique.
* Courbe d'apprentissage : F_BSDS de test vs nombre d'images d'entraînement
  (1, 2, 5, 10, 25, 50, 100, 200).

**Vitesse de convergence** — deux familles de jalons :

* métriques de tâche, seuil fixé a priori : F1 pixel au seuil 0,5, AUC, AP et
  F_BSDS au seuil fixe 0,5 — première époque où 95 % de la meilleure valeur est
  atteinte ; la trajectoire F_BSDS au seuil calibré (choisi une seule fois sur
  d'autres images) est une analyse de sensibilité ;
* perte de validation : première époque sous 0,60 / 0,55 / 0,50 / 0,47 / 0,45 /
  0,44, époque où 95 % de la baisse est réalisée, minimum de perte.

La perte dépend de l'échelle des caractéristiques et n'est pas commensurable
entre opérateurs : elle est reportée pour la transparence, pas comme critère
principal.

**Coût** — temps total par image et temps du **seul opérateur de gradient**,
mesurés séparément (`std::chrono`). Le total inclut lecture JPEG/MAT,
échantillonnage, flou et statistiques.

**Robustesse** — le modèle plein est réentraîné avec trois graines
d'échantillonnage (12 345, 777, 2024) ; moyenne ± écart-type du F_BSDS et ΔF par
graine.

## Contrôles

* Mêmes images, mêmes pixels (à graine égale), mêmes hyperparamètres, même
  optimiseur, même nombre d'époques, même NMS, même grille de seuil.
* Seul l'opérateur de gradient change ; l'extraction est chronométrée séparément.
* Trois graines pour vérifier que le résultat ne dépend pas d'un tirage.
* Test final sur 200 images jamais utilisées pour l'entraînement ni pour le seuil.
* `run_config.csv` enregistre les paramètres, `operator_source`, les implémentations
  exactes, le nom de variante et les poids tropicaux, la conversion `float`/`double`, l'échelle des
  réponses, les bords et l'implémentation de la direction utilisée par le NMS. Les anciens fichiers `results/*/run_config.csv` n'ont pas
  ces champs : ils restent des résultats historiques de l'ancienne implémentation.

## Limites assumées

* Un seul modèle linéaire (régression logistique). Les conclusions ne s'étendent
  pas directement à un CNN ni à un autre classifieur.
* La comparaison principale utilise les deux opérateurs 3×3 du cœur TinyIMG.
  Les configurations 7×7 sont des expériences secondaires ; Sobel 7×7 est propre
  à H3 et n'est pas une implémentation du cœur.
* Le nombre d'annotations humaines varie selon l'image ; le seuil de votes à
  l'entraînement et l'agrégat par annotation à l'évaluation sont deux choix de
  protocole distincts.
* Un seul seuil de décision par opérateur, calibré sur la validation ; la courbe
  précision–rappel complète n'est pas reportée.
* NYU n'a pas de vérité terrain humaine : les deux vérités dérivées sont
  indicatives.
* Les courbes d'apprentissage utilisent 50 images de test, le résultat final 200.

## Résultats historiques à recalculer

Les tableaux ci-dessous décrivent les runs archivés du 2026-12-10, avant l'adaptateur
vers les opérateurs du cœur. Leurs anciennes implémentations Sobel et tropicales sont
celles qui ont produit les mesures ; elles ne doivent pas être citées comme résultats
de `Sobel::magnitude` et `Tropical::gradient`. Le protocole de référence actuel est
Sobel 3×3 contre tropical `flat3` (configuration de `main.cpp`), avec NMS 3×3 et
marge 18 px. Les expériences 7×7 sont secondaires, dont Sobel 7×7 expérimental H3.

| Opérateur | Seuil | P global | R global | F_BSDS global | F moyen/image | F_consensus |
|---|---:|---:|---:|---:|---:|---:|
| Sobel | 0,84 | 0,4163 | 0,5239 | **0,4640** | 0,4508 | 0,5840 |
| Tropical | 0,72 | 0,3848 | 0,5519 | **0,4534** | 0,4462 | 0,5885 |

* **Précision.** Le contraste principal est défavorable au tropical :
  ΔF_BSDS apparié par image = **−0,0046** [IC 95 % : −0,0086 ; −0,0005],
  d_z = −0,15, 80 gains sur 200 images. L'effet est petit (−0,99 % relatif).
  La métrique consensus secondaire donne au contraire +0,0044 : le signe du
  petit effet dépend de la métrique.
* **Robustesse.** Sur 3 graines et 100 images de test, Sobel = 0,4401 ± 0,0046,
  tropical = 0,4394 ± 0,0006 ; Δ par graine = −0,0033 / −0,0027 / +0,0039.
  Une graine inverse le signe : ce n'est pas une dominance robuste.
* **Convergence.** Le critère pré-spécifié (95 % du maximum) sature : AUC, AP
  et F_τ@0,5 l'atteignent dès la première évaluation, le F1 pixel à l'époque 5
  pour les deux opérateurs. Il ne départage donc pas les vitesses. Le critère
  complémentaire descriptif (95 % du gain initial → meilleur) est mixte :
  tropical plus tôt sur AUC, AP et F_τ calibré, Sobel sur la perte de
  validation, égalité sur le F1 pixel. La perte de validation à 95 % de sa
  baisse : époque 110 (Sobel) contre 135 (tropical). Aucun opérateur ne
  domine la vitesse.
* **Efficacité en données.** Pas d'avantage tropical à petite taille
  (Δ = −0,0075 pour ≤ 10 images) ; la courbe reste bruitée car calculée sur
  50 images de test.
* **Coût (non concluant).** Gradient seul au test : 0,0112 s/image (Sobel)
  contre 0,0152 s/image (tropical), soit 1,36× dans ce run. Mais les contrôles
  mesurent le même Sobel 3×3 entre 0,0068 et 0,0112 s/image : la variabilité
  inter-runs dépasse l'effet opérateur. Ce ratio n'est pas attribuable ; voir
  le plan 2×2 ci-dessous.
* **NYU (indicatif).** Discontinuités de profondeur : F = 0,4394 (Sobel)
  contre 0,4445 (tropical). Frontières de labels : 0,4445 contre 0,4509.
  Aucune vérité humaine : ces scores ne renversent pas le résultat BSDS.

### Plan 2×2 support × non-linéarité

Les deux contrôles (Sobel 7×7, tropical plat 3×3) ont été exécutés avec le même
protocole et analysés par `h3_compare`. Les quatre cellules (graine 12345, 200
images de test) :

| Cellule | Seuil | F_BSDS global | F moyen/image |
|---|---:|---:|---:|
| Sobel 3×3 | 0,84 | 0,4640 | 0,4508 |
| Tropical 3×3 | 0,85 | 0,4638 | 0,4495 |
| Sobel 7×7 | 0,77 | 0,4598 | 0,4491 |
| Tropical 7×7 | 0,72 | 0,4534 | 0,4462 |

Contrastes appariés par image (Δ = gauche − droite, IC bootstrap 95 %,
10 000 tirages) :

| Contraste | ΔF | IC 95 % | d_z | Gains |
|---|---|---:|---:|---:|
| Support, Sobel (7×7 − 3×3) | −0,0017 | [−0,0048 ; 0,0014] | −0,08 | 88/200 |
| Support, tropical (7×7 − 3×3) | −0,0033 | [−0,0076 ; 0,0010] | −0,10 | 86/200 |
| Non-linéarité, 3×3 (T − S) | −0,0013 | [−0,0026 ; 0,0001] | −0,13 | 97/200 |
| Non-linéarité, 7×7 (T − S) | −0,0029 | [−0,0051 ; −0,0007] | −0,18 | 75/200 |
| Interaction (T7−T3) − (S7−S3) | −0,0016 | [−0,0043 ; 0,0011] | −0,08 | 92/200 |

* Tous les effets estimés sont négatifs et petits ; seul le contraste
  non-linéarité à 7×7 exclut zéro de son IC. Le contraste pratique de −0,0046
  se décompose en ~−0,0017 de support et ~−0,0029 de non-linéarité.
* L'interaction n'est pas significative : ces données ne permettent pas
  d'attribuer l'écart au support plutôt qu'à la non-linéarité ; les deux
  contributions sont du même ordre.
* Contrôle de cohérence : les cellules partagées avec le run de référence
  (Sobel 3×3, tropical 7×7) donnent exactement les mêmes valeurs par image
  (écart maximal 0) — les runs sont déterministes.
* Robustesse (3 graines, 100 images de test par graine, F moyen/image) :
  Sobel 3×3 = 0,4401 ± 0,0046 ; tropical 3×3 = 0,4389 ± 0,0031 ;
  Sobel 7×7 = 0,4409 ± 0,0020 ; tropical 7×7 = 0,4394 ± 0,0006. À 3×3,
  Δ = −0,0007 / −0,0052 / +0,0023 (une graine inverse le signe) ; à 7×7,
  Δ = −0,0023 / −0,0024 / +0,0001.
* Coût : les rapports tropical/Sobel à support égal sont incohérents selon le
  run (0,80× en 3×3, 1,31× en 7×7) et le même Sobel 3×3 varie de 0,0068 à
  0,0112 s/image. Aucun surcoût opérateur fiable ne peut être tiré de ces
  mesures ; le support 7×7 semble coûter ~1,5–2,5× le 3×3. Un benchmark
  répété en ordre randomisé est nécessaire.

Le rapport détaillé est généré par `h3_compare` :

```bash
./build/h3_compare results/secondary_flat7 results/secondary_sobel7 \
  results/core_flat3 results/secondary_2x2
```

Le rapport secondaire est écrit dans `results/secondary_2x2/`.

Le rapport, les tableaux et les courbes SVG sont générés à partir des CSV par
`h3_report` et `h3_plot`. Les rapports déjà présents avec les anciens CSV sont
également historiques ; après un nouveau run, régénérez-les :

```bash
./build/h3_report results/core_flat3
./build/h3_plot   results/core_flat3
```

`RAPPORT_H3.md` est une copie du rapport généré ; `results/core_flat3/` contient
`summary.txt`, les CSV de détail et les SVG. Les trois SVG sont aussi copiés à la
racine `h3/` pour que les liens du rapport fonctionnent depuis cette copie. Le
rapport ne contient aucune valeur codée en dur : protocole, métriques et verdicts
sont relus dans `run_config.csv` et les CSV de résultats.

## Reproduire

```bash
cd h3
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure

./build/h3_experiment \
  --bsr-root data/BSR/BSDS500/data \
  --nyu /mnt/disk/Download/nyu_depth_v2_labeled.mat \
  --out results/core_flat3 \
  --train-sizes 1,2,5,10,25,50,100,200 \
  --max-epochs 400 --eval-every 5 --lr 0.02 \
  --threshold-images 25 --convergence-images 10 \
  --test-curve-limit 50 --test-final-limit 0 \
  --seed-test-limit 100 --nyu-limit 50 \
  --seeds 12345,777,2024 \
  --sobel-support 3 --tropical-variant flat3 --nms-radius 1

./build/h3_report results/core_flat3
./build/h3_plot   results/core_flat3
cp results/core_flat3/RAPPORT_H3.md RAPPORT_H3.md
```

Expériences secondaires 7×7 (mêmes options d'apprentissage ; seul le support,
la configuration tropicale ou le dossier de sortie change) :

```bash
# Expérience secondaire : Sobel 7x7 expérimental H3 contre tropical plat 7x7 du cœur
./build/h3_experiment \
  --bsr-root data/BSR/BSDS500/data \
  --nyu /mnt/disk/Download/nyu_depth_v2_labeled.mat \
  --out results/secondary_sobel7 \
  --train-sizes 1,2,5,10,25,50,100,200 \
  --max-epochs 400 --eval-every 5 --lr 0.02 \
  --threshold-images 25 --convergence-images 10 \
  --test-curve-limit 50 --test-final-limit 0 \
  --seed-test-limit 100 --nyu-limit 50 \
  --seeds 12345,777,2024 \
  --sobel-support 7 --tropical-variant flat7 --nms-radius 1

# Référence du programme principal : Sobel 3x3 contre tropical plat 3x3
./build/h3_experiment \
  --bsr-root data/BSR/BSDS500/data \
  --nyu /mnt/disk/Download/nyu_depth_v2_labeled.mat \
  --out results/core_flat3 \
  --train-sizes 1,2,5,10,25,50,100,200 \
  --max-epochs 400 --eval-every 5 --lr 0.02 \
  --threshold-images 25 --convergence-images 10 \
  --test-curve-limit 50 --test-final-limit 0 \
  --seed-test-limit 100 --nyu-limit 50 \
  --seeds 12345,777,2024 \
  --sobel-support 3 --tropical-variant flat3 --nms-radius 1

# Sobel 3x3 contre tropical plat 7x7, pour compléter la matrice secondaire
./build/h3_experiment ... --out results/secondary_flat7 \
  --sobel-support 3 --tropical-variant flat7 --nms-radius 1

# Analyse du plan 2x2 secondaire, avec trois dossiers de résultats distincts
./build/h3_compare results/secondary_flat7 results/secondary_sobel7 \
  results/core_flat3 results/secondary_2x2

# Ablations NMS
./build/h3_experiment ... --out results/nms7 --nms-radius 3
./build/h3_experiment ... --out results/nms0 --nms-radius 0
```

Sous ce shell, le montage réel de `/mnt/disk` est visible via
`/proc/1081/root/mnt/disk/Download/nyu_depth_v2_labeled.mat` (le namespace du
shell d'outils est isolé).
