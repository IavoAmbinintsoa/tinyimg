# Plan du papier scientifique — H3

**Titre de travail (FR)** : *Opérateur de contours et apprentissage : une comparaison
contrôlée entre Sobel et la morphologie tropicale pour la détection de frontières*

**Titre de travail (EN)** : *Does the Contour Operator Matter? A Controlled Study of
Sobel and Tropical Morphology for Learned Boundary Detection*

**Type de papier** : étude expérimentale contrôlée / benchmark reproductible. Ce n'est
pas une nouvelle méthode de détection de contours, ni une revendication d'état de l'art.

**Message clé (à confirmer par l'étude définitive)** : à modèle, caractéristiques,
pixels d'entraînement et protocole identiques, l'opérateur tropical apporte un gain de
précision faible mais significatif ; il n'accélère pas l'apprentissage sur des métriques
de tâche et coûte plus cher. Le choix de l'opérateur est un compromis, pas un avantage
gratuit.

---

## 0. Fiche synthétique

| Élément | Contenu |
|---|---|
| Question principale | Un détecteur entraîné sur des réponses tropicales est-il plus précis et/ou plus rapide à converger qu'un détecteur entraîné sur des réponses de Sobel ? |
| Sous-questions | Précision (F_τ), vitesse de convergence (métriques communes), efficacité en données, coût, robustesse multi-graines, transfert hors distribution |
| Réponse préliminaire (pilote) | Précision : +0,0035 F_τ [0,0013 ; 0,0058], 128/200 images. Convergence : non mesurable sur métriques de tâche ; la perte de validation descend plus lentement pour le tropical. Coût : ×1,72. |
| Contribution principale | Décomposition propre des effets « taille de support » et « non-linéarité tropicale » via un plan factoriel 2×2, avec protocole et analyse statistique pré-spécifiés |
| Public cible | Vision par ordinateur, traitement d'images mathématique, morphologie, apprentissage |
| Longueur visée | 8 pages + références (conférence) ou article complet (IPOL/JMIV) |
| Artefact | Code C++ autonome `h3/`, résultats CSV, figures SVG/PDF, release taguée et DOI Zenodo |
| Statut | Pilote réalisé ; étude définitive à exécuter (voir §3 et §9) |

---

## 1. Indépendance vis-à-vis de H1 et H2

### 1.1 Principe éditorial

Le papier doit pouvoir être lu et évalué sans connaître H1, H2 ni aucun rapport interne.

* Le papier ne cite pas H1/H2 et ne reprend aucun de leurs chiffres.
* Les labels « H1 », « H2 », « H3 » n'apparaissent ni dans le titre, ni dans l'abstract,
  ni dans les sections. La question est formulée comme une question de recherche générale.
* Aucun réglage (poids tropicaux, seuil, τ, choix de NMS) n'est justifié par « le
  protocole H1 ». Chaque choix est soit sans paramètre, soit justifié par
  la littérature, soit calibré dans une annexe du papier lui-même.
* Le code de l'artefact est limité à `h3/` : aucune dépendance aux modules de H1/H2.
* Les résultats du pilote (poids tropicaux pondérés, 3 graines, courbe à 50 images de
  test) ne sont pas présentés comme résultats principaux. Ils servent à dimensionner
  l'étude et peuvent apparaître en supplément, clairement étiquetés « pilot study ».

### 1.2 Dépendances actuelles à éliminer

| Dépendance dans le pilote | Risque | Action dans l'étude définitive |
|---|---|---|
| Poids tropicaux `u = (0, −4, −1,5, −13,5)` réglés antérieurement | Paramètres non justifiés dans H3 ; dépendance directe à H1 | Opérateur tropical **plat 7×7** comme primaire (sans paramètre) ; variante pondérée en ablation, avec calibration synthétique refaite dans H3 (annexe A) |
| τ = 4,3 px présenté comme « protocole H1 » | Dépendance documentaire | Dériver τ du standard BSDS : τ = 0,0075 × diagonale de l'image (≈ 4,3 px pour 481×321), et le dire explicitement |
| Direction de NMS empruntée à Sobel pour les deux opérateurs | Choix hérité, potentiellement favorable à Sobel | Justifier par la littérature (NMS de Canny) et ajouter une ablation avec direction dérivée de la réponse tropicale |
| Caractéristiques 21-D incluant des statistiques 3×3 et 7×7 | Le contexte multi-échelle peut masquer l'effet opérateur | Décrire comme choix du protocole H3 ; ablation « opérateur seul » vs « jeu complet » |
| Commentaires et README mentionnant H1 | Fuite interne dans l'artefact | Nettoyer les documents de l'artefact papier ; conserver l'historique du pilote séparément |

### 1.3 Checklist d'indépendance avant soumission

- [ ] Aucune occurrence de « H1 », « H2 », « H3 » dans le manuscrit.
- [ ] Aucun chiffre de H1/H2 dans le texte, les figures ou les tableaux.
- [ ] Opérateur tropical primaire défini sans paramètre appris ailleurs.
- [ ] τ dérivé du standard BSDS, avec référence.
- [ ] NMS justifié par la littérature + ablation.
- [ ] Calibration synthétique des poids (si variante pondérée) incluse dans l'annexe A.
- [ ] Le code papier ne compile que `h3/` et ses dépendances externes (libjpeg, matio, HDF5).
- [ ] Les documents de l'artefact ne renvoient pas aux hypothèses internes.

---

## 2. Question de recherche et contributions

### 2.1 Questions

* **RQ1 — Précision.** À modèle et données identiques, l'opérateur tropical améliore-t-il
  le F_τ de test par rapport à Sobel ?
* **RQ2 — Convergence.** L'un des opérateurs atteint-il plus vite un niveau de
  performance de généralisation donné (AUC, AP, F_τ), à budget d'époques et de temps
  fixé ?
* **RQ3 — Efficacité en données.** L'un des opérateurs atteint-il son plateau avec moins
  d'images d'entraînement ?
* **RQ4 — Coût et robustesse.** Quel est le surcoût d'extraction, et le résultat tient-il
  sur plusieurs graines et sur un jeu hors distribution ?

### 2.2 Contributions revendiquées

1. **Comparaison contrôlée.** Un plan factoriel 2×2 {Sobel, tropical} × {support 3×3,
   support 7×7} qui sépare l'effet de la taille de support de l'effet de la non-linéarité
   max-plus, à caractéristiques, échantillonnage et optimiseur identiques.
2. **Protocole de convergence honnête.** Mesure de la convergence sur des métriques
   communes aux deux modèles (AUC/AP/F_τ de validation), avec cibles absolues, censure
   et temps réel, au lieu de comparer des pertes non commensurables.
3. **Étude de cas complète.** Courbe d'apprentissage de 1 à 200 images, 5 graines,
   coût d'extraction, transfert NYU, et analyse par image.
4. **Conclusion nuancée et reproductible.** Un résultat petit mais robuste, avec un
   artefact complet permettant de régénérer chaque tableau et chaque figure.

### 2.3 Ce que le papier ne revendique pas

* Ce n'est pas un nouveau détecteur de contours ni un résultat état de l'art.
* Ce n'est pas une étude sur CNN ni sur des architectures profondes.
* Le résultat n'est pas universel : il vaut pour le modèle linéaire et le jeu de
  caractéristiques considérés.
* Le gain de précision, même significatif, reste petit ; le papier doit l'assumer.

---

## 3. Protocole définitif (étude papier)

### 3.1 Données

| Jeu | Usage | Taille |
|---|---|---|
| BSDS500 `train` | entraînement | 200 images |
| BSDS500 `val` | sélection du modèle, calibration du seuil, analyse de convergence | 100 images |
| BSDS500 `test` | test final, jamais utilisé avant | 200 images |
| NYU Depth V2 | transfert hors distribution | 1 449 images (50–200 utilisées) |

* Positifs : pixel marqué par au moins 3 des 6 annotateurs.
* Négatifs : pixel à plus de 3 px de l'union des annotations.
* Échantillonnage équilibré 400/400 par image ; mêmes pixels pour tous les opérateurs à
  graine égale.
* Marge de 16 px ignorée sur les bords.

### 3.2 Opérateurs : plan factoriel 2×2 + ablation

Le code contient déjà `flat3x3Weights()`, `flat7x7Weights()` et `weighted7x7Weights()`.
Le plan définitif les exploite :

| Opérateur | Support | Linéarité | Rôle |
|---|---:|---|---|
| Sobel 3×3 | 3×3 | linéaire (norme du gradient) | référence principale |
| Tropical plat 3×3 | 3×3 | non linéaire max-plus | isole la non-linéarité à support égal |
| Sobel 7×7 | 7×7 | linéaire | isole l'effet du support (à implémenter) |
| Tropical plat 7×7 | 7×7 | non linéaire max-plus | opérateur tropical principal, sans paramètre |
| Tropical pondéré 7×7 | 7×7 | non linéaire max-plus | ablation de sensibilité aux poids |

Définitions :

```
Sobel : G_S = sqrt(gx^2 + gy^2) / 8, noyaux 3x3 classiques.

Tropical plat : G_T(x) = max_{y in B} I(x+y) - min_{y in B} I(x+y),  B = 7x7 (ou 3x3).

Tropical pondéré :
  b(dx,dy) = u(|dx|) + u(|dy|)
  delta_b I(x) = max_{y in B} [ I(x+y) + b(y) ]
  epsilon_b I(x) = min_{y in B} [ I(x+y) - b(y) ]
  G_{T,w}(x) = delta_b I(x) - epsilon_b I(x)
```

* **Sobel 7×7** : dérivée de Gaussienne séparable 7×7 tronquée (σ ≈ 1,5), lissage de
  somme 1, dérivée normalisée ; à implémenter dans `Filters.cpp` et à documenter
  précisément.
* Le tropical plat 7×7 est **sans paramètre** : aucun réglage appris ailleurs.
* La variante pondérée est une ablation ; ses poids sont recalibrés dans H3 sur des
  images synthétiques (annexe A), pas repris d'un travail antérieur.

### 3.3 Caractéristiques

À chaque échelle σ ∈ {1, 2, 4} :

```
I_σ = flou gaussien(I, σ)
G_σ = opérateur(I_σ)
```

Pour chaque `G_σ` : `G`, moyenne 3×3, max 3×3, moyenne 7×7, max 7×7, écart-type 7×7.
Plus trois descripteurs de niveau de gris (valeur, moyenne 7×7, écart-type 7×7).
Total : 21 caractéristiques, identiques pour tous les opérateurs.

Standardisation avec les statistiques de l'ensemble d'entraînement, par modèle.
Ablation : jeu « opérateur seul » (les 3 cartes de gradient) vs jeu complet.

### 3.4 Modèle et entraînement

* Régression logistique binaire, régularisation L2 (λ = 1e-3).
* Adam full-batch, lr = 0,02, l'entraînement va jusqu'à 400 époques sans arrêt précoce.
* Sélection du modèle final : époque de meilleur F1 pixel de validation (seuil 0,5) ;
  l'entraînement n'est pas interrompu pour autant.
* Régime de convergence : évaluation dense (chaque époque sur les 20 premières, puis
  toutes les 5) pour mesurer les métriques communes ; même régime pour tous les
  opérateurs.
* Graines : 12 345, 777, 2024, 42, 7 (5 graines).
* Aucun réglage d'hyperparamètre par opérateur.

### 3.5 Calibration du seuil

* Seuil balayé de 0,01 à 0,99 par pas de 0,01 sur 25 images de validation, en maximisant
  le F_τ moyen (même métrique qu'au test).
* Seuil figé avant le test.
* Analyse de sensibilité : 10 / 25 / 50 images de calibration ; grille 0,05 vs 0,01.

### 3.6 Métriques

**Précision** :

* P, R, F_τ = 2PR/(P+R), appariement plusieurs-pour-un, τ = 0,0075 × diagonale
  (≈ 4,3 px pour BSDS500), marge 16 px.
* ΔF_τ apparié par image (tropical − Sobel), IC bootstrap 95 % (10 000 tirages),
  nombre d'images gagnées, taille d'effet d_z.

**Convergence (métriques communes)** :

* AUC ROC et AP (average precision) de validation, pixel F1, calculées à chaque
  évaluation.
* F_τ de validation sur un sous-ensemble fixe de 10 images, aux mêmes époques, avec
  un seuil fixé à 0,5 (évite toute fuite de calibration dans la trajectoire) ;
  en sensibilité seulement, seuil calibré sur un autre sous-ensemble disjoint.
* Cibles absolues (AUC, AP, F_τ) et « 95 % du meilleur » ; époques et temps réel pour
  atteindre la cible ; censure à 400 époques.
* La perte de validation est reportée en secondaire, avec l'avertissement qu'elle n'est
  pas commensurable entre opérateurs (échelles de caractéristiques différentes).

**Efficacité en données** :

* F_τ de test pour n ∈ {1, 2, 5, 10, 25, 50, 100, 200}, avec 200 images de test et
  3 à 5 graines.
* Ajustement d'une loi puissance `F(n) = F∞ − a·n^(−b)` ; comparaison de F∞ et b par
  bootstrap.

**Coût** :

* Extraction par image, entraînement par époque, calibration, évaluation, de bout en
  bout ; matériel et versions documentés.

### 3.7 Plan statistique

* **Critère primaire pré-spécifié** : ΔF_τ test, tropical plat 7×7 vs Sobel 3×3,
  graine 12345, bootstrap apparié sur les 200 images. Les autres graines servent à la
  robustesse (moyenne ± écart-type, Δ par graine), pas à choisir le résultat.
* **Critères secondaires** : autres contrastes du plan 2×2, convergence, courbe
  d'apprentissage, NYU, coût. Correction de Holm–Bonferroni par famille ; les analyses
  non pré-spécifiées sont étiquetées exploratoires.
* **Puissance** : avec l'écart-type pilote des différences par image (≈ 0,016), 200
  images donnent une puissance supérieure à 80 % pour Δ = 0,0035 (α = 0,05 bilatéral).
  Le papier rapporte l'IC et la taille d'effet, pas seulement une p-valeur.
* **Multi-graines** : moyenne ± écart-type ; le Δ par graine est reporté ; pas de test
  inférentiel sur 5 graines.
* **Courbe** : bootstrap sur les images et les graines pour les IC des points et des
  paramètres ajustés.

### 3.8 Matrice des runs

| Run | Opérateurs | Graines | Tailles | Test | Statut |
|---|---|---|---:|---:|---|
| Pilote | Sobel3, Tropical7 pondéré | 3 | 1–200 | 50 / 200 | fait |
| Principal | Sobel3, Tropical7 plat | 5 | 200 | 200 | à faire |
| Courbe | Sobel3, Tropical7 plat | 3–5 | 1–200 | 200 | à faire |
| Convergence | Sobel3, Tropical7 plat | 5 | 200 | 200 | à faire |
| Factoriel | + Tropical3, Sobel7 | 3 | 200 | 200 | à faire |
| Ablations | pondéré, NMS, features, seuil | 3 | 200 | 200 | à faire |
| NYU | Sobel3, Tropical7 plat | 1–3 | 200 | 50–200 | à faire |

Budget estimé : < 3 h CPU, sans GPU, pour l'ensemble des runs (extraction une fois par
opérateur, entraînements de quelques secondes, évaluations de quelques dizaines de
secondes par 200 images).

---

## 4. Résultats à reporter

### 4.1 Précision (résultat principal)

Tableau : P, R, F_τ, IC bootstrap, images gagnées, d_z, seuil calibré.

Résultat pilote (à confirmer avec l'opérateur plat) :

* Sobel3 : F_τ = 0,6588 ; Tropical7 pondéré : F_τ = 0,6623.
* ΔF_τ = +0,0035 [0,0013 ; 0,0058] ; 128/200 images ; +0,53 % relatif.
* Graines : Δ = 0,0045 / 0,0030 / 0,0030 (moyenne 0,0035 ± 0,0009).

### 4.2 Courbe d'apprentissage et efficacité en données

* Figure F_τ vs n (échelle log) avec IC.
* Ajustement puissance : F∞, a, b par opérateur ; test de différence des paramètres.
* Constat pilote : pas d'avantage en données à n ≤ 10 (Δ ≈ −0,0001) ; la courbe est
  bruitée car calculée sur 50 images de test — l'étude définitive utilisera 200 images.

### 4.3 Convergence

* Courbes AUC/AP/F_τ de validation vs époque (métriques communes).
* Tableau des époques et temps pour les cibles absolues, avec censure.
* Constat pilote : les deux modèles saturent le F1 pixel dès l'époque 1 ; les cibles de
  perte de validation donnent Sobel plus rapide (95 % de la baisse en 110 vs 155
  époques), mais la perte n'est pas commensurable. L'étude définitive tranche avec
  AUC/AP/F_τ.
* Si les métriques communes saturent aussi à l'époque 1 : conclusion « pas de
  différence mesurable de vitesse ; l'opérateur affecte l'asymptote, pas la vitesse ».
  C'est un résultat valide et honnête.

### 4.4 Robustesse multi-graines

* Moyenne ± écart-type du F_τ par opérateur ; Δ par graine ; stabilité du seuil.
* Tableau des 5 graines ; pas de surinterprétation.

### 4.5 Coût

* s/image d'extraction ; temps d'entraînement par époque ; temps de calibration ;
  temps d'évaluation de bout en bout.
* Ratio tropical/Sobel avec IC (mesures répétées).

### 4.6 Transfert hors distribution (NYU Depth V2)

* Vérité terrain principale : discontinuités de profondeur (|∇profondeur| > seuil),
  plus proches de la notion de contour que les frontières de labels.
* Vérité secondaire : frontières de labels (résultat pilote : 0,5811 vs 0,5706).
* Les scores NYU ne sont pas comparables aux scores BSDS ; le dire explicitement.

### 4.7 Ablations

1. **Support** : Sobel3 vs Sobel7 ; Tropical3 vs Tropical7.
2. **Non-linéarité** : Sobel3 vs Tropical3 ; Sobel7 vs Tropical7.
3. **Poids** : Tropical7 plat vs pondéré (poids calibrés en annexe A).
4. **NMS** : direction Sobel vs direction dérivée de la réponse tropicale
   (Sobel appliqué à la carte tropicale ; tenseur de structure en variante).
5. **Caractéristiques** : opérateur seul vs jeu complet 21-D.
6. **Calibration du seuil** : 10/25/50 images ; grille fine vs grossière.

Chaque ablation doit être présentée comme secondaire/exploratoire, avec la même
prudence statistique.

### 4.8 Analyse exploratoire

* Distribution des ΔF par image ; corrélation avec la densité de contours, le contraste,
  la texture.
* Exemples qualitatifs où tropical gagne / perd ; analyse des erreurs.
* Ces analyses sont exploratoires et ne portent pas la conclusion principale.

---

## 5. Structure du papier

Version longue 8 pages de contenu + références (IEEEtran double colonne) :

| Section | Contenu | Pages |
|---|---|---:|
| 1. Introduction | Contexte, question, contributions, résultat en une phrase | 1,0 |
| 2. Related work | Opérateurs, morphologie tropicale, détection apprise, positionnement | 0,75 |
| 3. Operators and features | Définitions, plan 2×2, caractéristiques, NMS | 1,25 |
| 4. Protocol | Données, échantillonnage, modèle, calibration, métriques, statistiques | 1,25 |
| 5. Results | Précision, courbe, convergence, graines, coût, NYU, ablations | 2,25 |
| 6. Discussion | Interprétation, mécanismes, recommandations pratiques | 0,75 |
| 7. Limitations | Menaces de validité | 0,5 |
| 8. Conclusion | Réponse à la question, perspectives | 0,25 |
| Références | ~25–35 entrées | 1,0 |

Variante courte 4 pages (ICIP workshop / GRETSI) : fusionner Related work et Operators,
déplacer les ablations en supplément.

Variante journal (IPOL/JMIV) : ajouter les détails d'implémentation, les preuves de
reproductibilité, les tableaux complets et les analyses supplémentaires.

---

## 6. Figures et tableaux

| ID | Contenu | Source | Message |
|---|---|---|---|
| Fig. 1 | Image BSDS, réponse Sobel, réponse tropicale, courbe d'apprentissage | `h3_plot` + exports | Teaser visuel |
| Fig. 2 | Schéma des opérateurs (noyaux 3×3, fenêtre 7×7, profil 1-D) | dessin + code | Comprendre la différence |
| Fig. 3 | F_τ de test vs n (log), IC, les deux opérateurs | `learning_curve_test.csv` | Efficacité en données |
| Fig. 4 | AUC/AP/F_τ de validation vs époque | `convergence.csv` | Vitesse réelle |
| Fig. 5 | Distribution des ΔF par image + exemples qualitatifs | `per_image_test.csv` | Variabilité et erreurs |
| Tab. 1 | Protocole et hyperparamètres | constantes | Reproductibilité |
| Tab. 2 | Précision finale (P/R/F, IC, win rate) | `final_test.csv` | Résultat principal |
| Tab. 3 | Convergence (époques/temps, censure) | `convergence_targets.csv` | RQ2 |
| Tab. 4 | Ajustement de la courbe (F∞, a, b) | analyse | RQ3 |
| Tab. 5 | Coût | `cost.csv` | RQ4 |
| Tab. 6 | Ablations 2×2 + poids + NMS | runs dédiés | Décomposition |
| Tab. 7 | NYU (profondeur + labels) | `nyu_ood.csv` | Transfert |

Toutes les figures doivent être générées par le code de l'artefact (SVG/PDF), sans
retouche manuelle. Les tableaux doivent être générés depuis les CSV, avec un mapping
explicite « claim → fichier → commande ».

---

## 7. Related work et bibliographie cible

### 7.1 Thèmes

1. **Opérateurs de contours classiques** : Sobel, Prewitt, Roberts, Canny, Marr–Hildreth,
   Deriche, Scharr ; gradients morphologiques.
2. **Morphologie mathématique** : dilatation/érosion, gradient morphologique, filtres
   max-plus, propriétés et coût.
3. **Géométrie tropicale / algèbre max-plus** : définition, liens avec la morphologie,
   usages en traitement d'images.
4. **Détection de frontières apprise** : Pb, gPb, contours normalisés, forêts,
   détecteurs profonds ; positionnement comme étude de représentation, pas de méthode.
5. **Apprentissage et optimisation** : régression logistique, Adam, standardisation,
   comparaison de courbes de convergence.
6. **Statistiques** : bootstrap apparié, corrections multiples, taille d'effet.
7. **Jeux de données** : BSDS500, NYU Depth V2 ; licences et biais d'annotation.

### 7.2 Références candidates (à vérifier et compléter)

* Sobel & Feldman, *A 3×3 isotropic gradient operator for image processing*, 1968.
* Canny, *A Computational Approach to Edge Detection*, TPAMI 1986.
* Marr & Hildreth, *Theory of Edge Detection*, Proc. R. Soc. B, 1980.
* Deriche, *Using Canny's criteria to derive a recursively implemented optimal edge
  detector*, IJCV 1987.
* Scharr, *Optimal operators in digital image processing*, 2000.
* Serra, *Image Analysis and Mathematical Morphology*, 1982.
* Maragos & Schafer, *Morphological filters*, IEEE ASSP, 1987.
* Soille, *Morphological Image Analysis*, Springer, 2003.
* Maclagan & Sturmfels, *Introduction to Tropical Geometry*, AMS, 2015.
* Itenberg, Mikhalkin & Shustin, *Tropical Algebraic Geometry*, 2009.
* Martin, Fowlkes & Malik, *Learning to Detect Natural Image Boundaries Using Local
  Brightness, Color, and Texture Cues*, TPAMI 2004.
* Arbeláez, Maire, Fowlkes & Malik, *Contour Detection and Hierarchical Image
  Segmentation*, TPAMI 2011.
* Dollár, Tu & Belongie, *Supervised Learning of Edges and Object Boundaries*, CVPR 2006.
* Xie & Tu, *Holistically-Nested Edge Detection*, ICCV 2015 (pour situer, pas comme
  baseline).
* Kingma & Ba, *Adam: A Method for Stochastic Optimization*, ICLR 2015.
* Hastie, Tibshirani & Friedman, *The Elements of Statistical Learning*, 2009.
* Efron & Tibshirani, *An Introduction to the Bootstrap*, 1993.
* Holm, *A Simple Sequentially Rejective Multiple Test Procedure*, 1979.
* Silberman, Hoiem, Kohli & Fergus, *Indoor Segmentation and Support Inference from
  RGBD Images*, ECCV 2012.
* IPOL, *Image Processing On Line* — guide de soumission et exigences de
  reproductibilité.

Les références « tropical geometry in imaging » doivent être vérifiées : ne citer que
des travaux réellement lus, et ne pas inventer de lien théorique.

---

## 8. Discussion et objections attendues

| Objection du relecteur | Réponse prévue | Preuve / expérience |
|---|---|---|
| « Un seul modèle linéaire » | Étude contrôlée de représentation, pas de performance SOTA ; le modèle linéaire isole l'effet opérateur | Cadre explicite + ablation optionnelle petit MLP en supplément |
| « Confusion taille de fenêtre / non-linéarité » | Plan factoriel 2×2 : Sobel3, Tropical3, Sobel7, Tropical7 | Tableau des 4 opérateurs |
| « La perte de validation n'est pas comparable » | Convergence mesurée sur AUC/AP/F_τ communs ; perte en secondaire | Courbes et tableau de convergence |
| « Effet trop petit » | IC, win rate, taille d'effet, coût ; conclusion nuancée | Tableau principal + discussion |
| « Seuil calibré sur validation » | Protocole standard ; sensibilité 10/25/50 images | Ablation calibration |
| « BSDS500 saturé » | Analyse par image, IC bootstrap, pas de revendication SOTA | Distribution des ΔF |
| « NYU labels ≠ contours » | Vérité principale = discontinuités de profondeur ; labels en secondaire | Deux tableaux NYU |
| « NMS favorise Sobel » | Direction Sobel pour les deux = contrôle conservateur ; ablation direction tropicale | Ablation NMS |
| « Poids tropicaux choisis ailleurs » | Opérateur plat sans paramètre ; variante pondérée calibrée dans l'annexe A | Annexe A + ablation |
| « Comparaisons multiples » | Critère primaire pré-spécifié ; Holm sur les secondaires ; exploratoire étiqueté | Plan statistique |
| « Reproductibilité » | Code, seeds, CSV, figures générées, tag + DOI | Artefact |

---

## 9. Plan d'exécution

### 9.1 Tâches

| Semaine | Tâches | Livrable |
|---|---|---|
| 1 | Implémenter Sobel7, sélecteur d'opérateur/poids, métriques par époque (AUC/AP), NMS alternatif, NYU profondeur ; tests unitaires | Code + tests |
| 2 | Lancer runs principaux, courbe 200 images, convergence, 5 graines, factoriel 2×2, ablations ; figer les artefacts | CSV + figures |
| 3 | Analyse statistique, ajustements de courbe, tableaux, figures finales | Résultats verrouillés |
| 4 | Rédaction (intro, related work, méthode, résultats, discussion) | Draft complet |
| 5 | Relecture interne, reproduction depuis un clone propre, corrections, arXiv/soumission | Manuscrit + artefact |

### 9.2 Priorités en cas de temps limité

1. Run principal (Sobel3 vs Tropical7 plat), 5 graines, 200 images.
2. Convergence sur métriques communes.
3. Courbe d'apprentissage 200 images.
4. Ablation support/non-linéarité (Tropical3, Sobel7).
5. NMS et poids pondéré.
6. NYU profondeur.
7. Analyses exploratoires.

### 9.3 Risques et parades

| Risque | Parade |
|---|---|
| Le tropical plat est moins bon que le pondéré | C'est un résultat : l'opérateur sans paramètre est la référence honnête ; le pondéré devient ablation |
| Le gain disparaît avec Sobel7 (effet de support) | Résultat clé : l'avantage vient du support, pas de la non-linéarité ; recentrer la discussion |
| Les métriques communes saturent à l'époque 1 | Conclusion « pas de différence de vitesse mesurable » ; évaluation dense précoce + perte en secondaire |
| Effet trop petit pour une conférence vision | Cibler IPOL/JMIV/GRETSI, insister sur la méthode et la reproductibilité |
| Temps de calcul | Prioriser §9.2 ; le budget reste < 3 h CPU |
| Fuite H1/H2 | Checklist §1.3 ; relecture dédiée |

---

## 10. Stratégie de publication

### 10.1 Cibles

| Cible | Format | Avantages | Contraintes |
|---|---|---|---|
| **IPOL** | Article complet + code + démo | Reproductibilité au cœur ; comparaison d'algorithmes ; code C++ accepté | Processus de revue long ; exigences de démonstration |
| **JMIV** | Journal | Cadre morphologie/tropical ; détails mathématiques | Revue longue |
| **ICIP 2027** | 4 pages + réf. | Visibilité vision ; format court | Deadline proche ; effet petit |
| **GRETSI / RFIAP** | 4–6 pages, français | Communauté francophone ; format accessible | Portée limitée |
| **arXiv** | Préprint | Diffusion rapide ; priorité | Non évalué |

Recommandation : version anglaise complète pour IPOL ou JMIV, version courte française
pour GRETSI/RFIAP, préprint arXiv en parallèle. Vérifier les dates exactes des appels.

### 10.2 Science ouverte

* Tag Git `h3-paper-v1.0` sur la branche finale.
* Archive Zenodo avec DOI (code + CSV + figures + PDF).
* `README` de reproduction : dépendances, commandes, matériel, temps, seeds.
* Licence du dépôt pour le code ; citer les licences BSDS500 et NYU.
* Anonymisation si revue en double aveugle : lien artefact anonyme.

### 10.3 Structure de l'artefact papier

```
h3/
  paper/
    main.tex
    refs.bib
    figures/        # PDF/SVG générés
    tables/         # générées depuis les CSV
    Makefile        # build + figures + tableaux
  src/              # code C++ (existant + ajouts)
  results/paper/    # CSV de l'étude définitive (ignorés par git)
  PAPER_PLAN.md     # ce document
```

Les figures et tableaux commités doivent être petits (PDF/SVG), pas les CSV lourds.

---

## 11. Annexes / supplément

* **Annexe A — Calibration synthétique des poids tropicaux.** Images de rampes, marches,
  coins, bruit ; critères de localisation, de contraste et de robustesse au bruit ;
  grille de poids ; poids retenus avant les expériences BSDS.
* **Annexe B — Seeds supplémentaires et tableaux complets.**
* **Annexe C — NYU : profondeur vs labels, seuils, exemples.**
* **Annexe D — Détails de reproductibilité** : versions, matériel, temps, checksums.
* **Annexe E — Analyses exploratoires** (corrélations, exemples qualitatifs).

---

## 12. Abstract draft (EN)

> Contour operators such as Sobel are standard front-ends for boundary detection, while
> tropical (max-plus) morphology offers a nonlinear alternative, often used with a
> larger support.
> Whether this choice affects *learning*—convergence speed and accuracy—is unclear. We
> present a controlled study in which the only difference between boundary detectors is
> the gradient operator: Sobel 3×3, a parameter-free tropical 7×7 morphological
> gradient, and two matched-support controls. Using BSDS500 with identical pixel
> sampling, features, optimizer, threshold calibration, and non-maximum suppression, we
> evaluate accuracy (F_τ at τ = 0.0075 × image diagonal), convergence on common
> validation metrics, data efficiency from 1 to 200 training images, cost, and
> out-of-distribution transfer to NYU Depth V2. Tropical contours yield a small but
> statistically significant accuracy gain (ΔF_τ = [Δ], 95% CI [lo, hi]; [wins]/200
> images), but no faster convergence on task metrics and a [ratio]× higher
> feature-extraction cost. The gain [does/does not] emerge at small training sizes. We
> conclude that tropical operators are not a free lunch for learned boundary detection;
> Sobel remains a strong default when cost matters.

Les valeurs entre crochets seront remplacées par les résultats définitifs. Les
chiffres du pilote sont au §4.1 ; ne pas soumettre l'abstract sans les avoir régénérés.

---

## 13. Checklist avant soumission

- [ ] Tous les chiffres du manuscrit sont générés par l'artefact et tracés vers un CSV.
- [ ] Aucune référence à H1/H2/H3 dans le manuscrit.
- [ ] Opérateur tropical primaire sans paramètre ; poids pondérés calibrés en annexe A.
- [ ] τ dérivé du standard BSDS, référence citée.
- [ ] IC bootstrap, tailles d'effet, corrections multiples rapportées.
- [ ] Censure de convergence explicitée ; perte de validation en secondaire.
- [ ] Figures vectorielles, lisibles en niveaux de gris, accessibles (daltonisme).
- [ ] Tableaux générés automatiquement ; pas de valeurs recopiées à la main.
- [ ] Build depuis un clone propre + une commande de reproduction testés.
- [ ] Licences et disponibilité des données déclarées.
- [ ] Relecture par une personne extérieure au projet.
- [ ] Tag et archive DOI créés après acceptation.

---

## 14. Décisions à valider

1. **Opérateur tropical primaire** : plat 7×7 sans paramètre (recommandé) ou pondéré
   recalibré dans H3 ?
2. **Cible principale** : IPOL/JMIV (article complet) ou ICIP/GRETSI (format court) ?
3. **Langue** : anglais d'abord, version française ensuite ?
4. **Périmètre des ablations** : plan 2×2 + NMS + features (recommandé) ou version
   minimale ?
5. **Auteurs et affiliations** à figer avant la rédaction.
