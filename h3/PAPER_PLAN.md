# Plan du papier scientifique — H3

**Titre de travail (FR)** : *Opérateur de contours et apprentissage : une comparaison
contrôlée entre Sobel et la morphologie tropicale pour la détection de frontières*

**Titre de travail (EN)** : *Does the Contour Operator Matter? A Controlled Study of
Sobel and Tropical Morphology for Learned Boundary Detection*

**Type de papier** : étude expérimentale contrôlée / benchmark reproductible. Ce n'est
pas une nouvelle méthode de détection de contours, ni une revendication d'état de l'art.

**Message clé (run de référence + plan 2×2)** : à modèle, caractéristiques,
pixels d'entraînement et protocole identiques, l'opérateur tropical ne domine pas
Sobel. Sur la métrique BSDS un-à-un, Sobel garde un petit avantage de précision
(ΔF = −0,0046). Le plan 2×2 montre que tous les effets estimés sont négatifs et
petits ; seul l'effet de non-linéarité à support 7×7 exclut zéro (−0,0029
[−0,0051 ; −0,0007]), tandis que les effets de support et l'interaction ne sont
pas significatifs : l'écart ne s'attribue proprement ni au support ni à la
non-linéarité, les deux contributions étant du même ordre (~−0,002). Le critère
de convergence pré-spécifié sature, un critère de gain complémentaire est mixte,
et les mesures de coût ne permettent pas d'attribuer un surcoût fiable à
l'opérateur (les contrôles à support égal donnent 0,80× et 1,31×). Le signe du
petit effet de précision dépend de la métrique (la consensus plusieurs-pour-un
favorise le tropical). Le choix de l'opérateur est un compromis, pas un avantage
gratuit.

---

## 0. Fiche synthétique

| Élément | Contenu |
|---|---|
| Question principale | Un détecteur entraîné sur des réponses tropicales est-il plus précis et/ou plus rapide à converger qu'un détecteur entraîné sur des réponses de Sobel ? |
| Sous-questions | Précision (F_τ), vitesse de convergence (métriques communes), efficacité en données, coût, robustesse multi-graines, transfert hors distribution |
| Réponse (runs du 2026-12-10) | Précision (contraste pratique) : Sobel devant, ΔF_BSDS = −0,0046 [−0,0086 ; −0,0005], 80/200 images. Plan 2×2 : effets tous négatifs et petits ; seul le contraste non-linéarité à 7×7 exclut zéro (−0,0029 [−0,0051 ; −0,0007]) ; support et interaction non significatifs. Convergence : critère pré-spécifié saturé (0/4) ; critère de gain mixte (tropical 3, Sobel 1, égalité 1). Coût : mesures non concluantes (0,80× à 1,31× à support égal). La consensus du pilote donne +0,0044 et inverse le signe. |
| Contribution principale | Décomposition propre des effets « taille de support » et « non-linéarité tropicale » via un plan factoriel 2×2, avec protocole et analyse statistique pré-spécifiés |
| Public cible | Vision par ordinateur, traitement d'images mathématique, morphologie, apprentissage |
| Longueur visée | 8 pages + références (conférence) ou article complet (IPOL/JMIV) |
| Artefact | Code C++ autonome `h3/`, résultats CSV, figures SVG/PDF, release taguée et DOI Zenodo |
| Statut | Run de référence et contrôles 2×2 exécutés (3 graines, 200 images de test) ; ablations (poids, NMS, caractéristiques, seuil) à exécuter ; manuscrit à rédiger (voir §3, §9 et §14) |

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
| Poids tropicaux `u = (0, −4, −1,5, −13,5)` réglés antérieurement | Paramètres non justifiés dans H3 ; dépendance directe à H1 | Opérateur tropical **plat 7×7** comme primaire (sans paramètre) — fait ; variante pondérée en ablation, avec calibration synthétique refaite en annexe A — à faire |
| τ = 4,3 px présenté comme « protocole H1 » | Dépendance documentaire | Dériver τ du standard BSDS : τ = 0,0075 × diagonale de l'image (≈ 4,3 px pour 481×321) — fait |
| Direction de NMS empruntée à Sobel pour les deux opérateurs | Choix hérité, potentiellement favorable à Sobel | Justifier par la littérature (NMS de Canny) — à rédiger ; ablations NMS 7×7 et aucun NMS — faites ; direction tropicale — non implémentée |
| Caractéristiques 21-D incluant des statistiques 3×3 et 7×7 | Le contexte multi-échelle peut masquer l'effet opérateur | Décrire comme choix du protocole ; ablation « opérateur seul » vs « jeu complet » — à faire |
| Commentaires et README mentionnant H1 | Fuite interne dans l'artefact | README nettoyé ; vérifier les commentaires de `h3/src` avant soumission |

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
3. **Étude de cas complète.** Courbe d'apprentissage de 1 à 200 images, 3–5 graines,
   coût d'extraction, transfert NYU, et analyse par image.
4. **Conclusion nuancée et reproductible.** Un petit effet dont le signe dépend de la
   métrique et qui n'est pas robuste à toutes les graines, avec un artefact complet
   permettant de régénérer chaque tableau et chaque figure.

### 2.3 Ce que le papier ne revendique pas

* Ce n'est pas un nouveau détecteur de contours ni un résultat état de l'art.
* Ce n'est pas une étude sur CNN ni sur des architectures profondes.
* Le résultat n'est pas universel : il vaut pour le modèle linéaire et le jeu de
  caractéristiques considérés.
* L'effet de précision est petit, son signe dépend de la métrique, et une graine
  inversée suffit à annuler la conclusion de dominance ; le papier doit l'assumer.

---

## 3. Protocole définitif (étude papier)

### 3.1 Données

| Jeu | Usage | Taille |
|---|---|---|
| BSDS500 `train` | entraînement | 200 images |
| BSDS500 `val` | sélection du modèle, calibration du seuil, analyse de convergence | 100 images |
| BSDS500 `test` | test final, jamais utilisé avant | 200 images |
| NYU Depth V2 | transfert hors distribution | 1 449 images (50–200 utilisées) |

* Positifs : pixel marqué par au moins 3 annotations humaines (le nombre total
  d'annotations varie selon l'image).
* Négatifs : pixel à plus de 3 px de l'union des annotations.
* Échantillonnage équilibré 400/400 par image ; mêmes pixels pour tous les opérateurs à
  graine égale.
* Marge de 18 px ignorée sur les bords (rayon de flou maximal 12 + rayon de support 3 +
  rayon des statistiques 3), identique pour tous les opérateurs.

À l'évaluation, chaque annotation humaine est traitée séparément puis les compteurs
d'appariement sont agrégés (protocole Berkeley, `boundaryPRfast.m`) ; ce n'est pas une
vérité consensus et le nombre d'annotations par image intervient dans l'agrégat.

### 3.2 Opérateurs : plan factoriel 2×2 + ablation

Le code contient déjà `flat3x3Weights()`, `flat7x7Weights()` et `weighted7x7Weights()`.
Le plan définitif les exploite :

| Opérateur | Support | Linéarité | Rôle |
|---|---:|---|---|
| Sobel 3×3 | 3×3 | linéaire (norme du gradient) | référence principale |
| Tropical plat 3×3 | 3×3 | non linéaire max-plus | isole la non-linéarité à support égal |
| Sobel 7×7 | 7×7 | linéaire | isole l'effet du support (implémenté) |
| Tropical plat 7×7 | 7×7 | non linéaire max-plus | opérateur tropical principal, sans paramètre |
| Tropical pondéré 7×7 | 7×7 | non linéaire max-plus | ablation de sensibilité aux poids |

Définitions :

```
Sobel r x r : G_S = sqrt(gx^2 + gy^2) / 8, noyaux separables derives d'une
              gaussienne; normalisation telle qu'une marche d'amplitude 1
              produise une reponse de 0,5 sur les deux supports.

Tropical plat : G_T(x) = max_{y in B} I(x+y) - min_{y in B} I(x+y),  B = 7x7 (ou 3x3).

Tropical pondéré :
  b(dx,dy) = u(|dx|) + u(|dy|)
  delta_b I(x) = max_{y in B} [ I(x+y) + b(y) ]
  epsilon_b I(x) = min_{y in B} [ I(x+y) - b(y) ]
  G_{T,w}(x) = delta_b I(x) - epsilon_b I(x)
```

* **Sobel 7×7** : dérivée de Gaussienne séparable 7×7 tronquée (σ ≈ 1,5), lissage de
  somme 1, dérivée normalisée à 0,5 sur une marche unité, comme Sobel 3×3.
* Le tropical plat 7×7 est **sans paramètre** : aucun réglage appris ailleurs.
* La variante pondérée est une ablation ; ses poids sont recalibrés sur des images
  synthétiques (annexe A), pas repris d'un travail antérieur.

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
* Régime de convergence : évaluation toutes les 5 époques (résolution de 5 époques sur
  les jalons), même régime pour tous les opérateurs.
* Graines : 12 345, 777, 2024, 42, 7 (5 graines ; 3 dans le run de référence pour
  rester dans le budget).
* Aucun réglage d'hyperparamètre par opérateur.

### 3.5 Calibration du seuil

* Seuil balayé de 0,01 à 0,99 par pas de 0,01 sur 25 images de validation, en maximisant
  le **F_BSDS global** (compteurs sommés sur les images et les annotations).
* Les 10 images de validation utilisées pour les trajectoires de convergence sont
  exclues de la calibration : le seuil est choisi sur des images disjointes.
* Seuil figé avant le test et pour toutes les époques des trajectoires.
* Analyse de sensibilité : 10 / 25 / 50 images de calibration ; grille 0,05 vs 0,01.

### 3.6 Métriques

**Précision** :

* P, R, F_BSDS avec **appariement biparti un-à-un de cardinalité maximale**
  (Hopcroft–Karp), annotation par annotation puis agrégation des compteurs ;
  τ = 0,0075 × diagonale (≈ 4,3 px pour BSDS500), marge 18 px.
* Le coût d'appariement des non-appariés vaut 100 > τ, donc la cardinalité détermine
  P/R ; l'algorithme reproduit le comportement de `correspondPixels.cc` sans solveur
  min-cost.
* ΔF_BSDS apparié par image (tropical − Sobel), IC bootstrap 95 % (10 000 tirages),
  nombre d'images gagnées, taille d'effet d_z.
* Métrique consensus plusieurs-pour-un du pilote conservée en secondaire, pour
  mesurer l'effet du changement de métrique et assurer la continuité.

**Convergence (métriques communes)** :

* AUC ROC, AP, F1 pixel au seuil 0,5 et F_BSDS de validation au seuil **fixe
  0,5**, calculés à chaque évaluation.
* Première époque où 95 % de la meilleure valeur est atteinte, pour chaque métrique ;
  première époque du minimum de perte de validation.
* La variante F_BSDS au seuil calibré (choisi une seule fois sur des images de
  validation disjointes, jamais réoptimisé par époque) est reportée comme analyse de
  sensibilité (`val_f1_tau_calibrated`).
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

* **Critère primaire pré-spécifié** : ΔF_BSDS test, tropical plat 7×7 vs Sobel 3×3,
  graine 12345, bootstrap apparié sur les 200 images. Les autres graines servent à la
  robustesse (moyenne ± écart-type, Δ par graine), pas à choisir le résultat.
* **Critères secondaires** : autres contrastes du plan 2×2, convergence, courbe
  d'apprentissage, NYU, coût. Correction de Holm–Bonferroni par famille ; les analyses
  non pré-spécifiées sont étiquetées exploratoires.
* **Puissance** : sur le run de référence BSDS un-à-un, l'écart-type des différences
  par image est ≈ 0,030 (d_z = −0,15 pour Δ = −0,0046, n = 200), soit une erreur-type
  d'environ 0,0021. L'IC bootstrap est cohérent. Le papier rapporte l'IC et la taille
  d'effet, pas seulement une p-valeur ; les contrôles 2×2 sont exécutés (voir §4.2)
  et la correction de Holm sur cette famille reste à appliquer dans l'analyse finale.
* **Multi-graines** : moyenne ± écart-type ; le Δ par graine est reporté ; pas de test
  inférentiel sur 3–5 graines.
* **Courbe** : bootstrap sur les images et les graines pour les IC des points et des
  paramètres ajustés.

### 3.8 Matrice des runs

| Run | Opérateurs | Graines | Tailles | Test | Statut |
|---|---|---|---:|---:|---|
| Pilote | Sobel3, Tropical7 pondéré | 3 | 1–200 | 50 / 200 | fait (métrique consensus, non définitif) |
| Principal | Sobel3, Tropical7 plat | 3 | 200 | 200 | **fait** (run de référence 2026-12-10) |
| Courbe | Sobel3, Tropical7 plat | 3 | 1–200 | 50 | **fait** (incluse dans le run de référence) |
| Convergence | Sobel3, Tropical7 plat | 3 | 200 | 200 | **fait** (incluse dans le run de référence) |
| Factoriel | + Tropical3, Sobel7 | 3 | 200 | 200 | **fait** (2026-12-10 ; `results/sobel7`, `results/tropical3` ; analyse `h3_compare` → `results/2x2`) |
| Ablations | pondéré, NMS (7×7, aucun), features, seuil | 3 | 200 | 200 | câblées ; non exécutées (seul NMS 3×3 est dans le run de référence) |
| NYU | Sobel3, Tropical7 plat | 1–3 | 200 | 50–200 | **fait** (50 images, 1 graine, 2 vérités) |

Budget mesuré : le run de référence complet (8 tailles, 3 graines, 200 images de test,
25 images de calibration, 50 images NYU) prend environ 25 minutes CPU sans GPU. Le
balayage de seuil BSDS domine le coût ; les entraînements font quelques secondes par
modèle. Les contrôles 2×2 ajoutent deux runs de la même taille.

---

## 4. Résultats à reporter

### 4.1 Précision (résultat principal)

Tableau : P, R, F_BSDS, IC bootstrap, images gagnées, d_z, seuil calibré.

Résultat du **run de référence** (métrique BSDS un-à-un, tropical plat 7×7, graine
12345, 200 images de test) :

* Sobel3 : seuil 0,84 ; P = 0,4163 ; R = 0,5239 ; F_BSDS global = 0,4640 ;
  F moyen/image = 0,4508.
* Tropical7 plat : seuil 0,72 ; P = 0,3848 ; R = 0,5519 ; F global = 0,4534 ;
  F moyen/image = 0,4462.
* ΔF_BSDS apparié par image = −0,0046 [−0,0086 ; −0,0005] ; d_z = −0,15 ;
  80 gains / 200 images ; −0,99 % relatif.
* Métrique consensus secondaire : 0,5840 (Sobel) contre 0,5885 (tropical), soit
  Δ = +0,0044 : le signe du petit effet dépend de la métrique.

Rappel historique, **non reporté comme résultat principal** : le pilote (consensus
plusieurs-pour-un, tropical pondéré) donnait +0,0035 [0,0013 ; 0,0058], 128/200
images. Le changement de métrique et d'opérateur inverse le signe ; c'est précisément
pourquoi le protocole corrigé remplace ce chiffre.

### 4.2 Décomposition 2×2 support × non-linéarité (résultats scientifiques principaux)

Contrôles exécutés avec le même protocole que le run de référence (3 graines,
200 images de test, NMS 3×3, marge 18 px). Les cellules sont lues dans les runs
`tropical3` (support 3) et `sobel7` (support 7) ; le run `full` sert de contrôle
de cohérence.

| Cellule | Seuil | F_BSDS global | F moyen/image |
|---|---:|---:|---:|
| Sobel 3×3 | 0,84 | 0,4640 | 0,4508 |
| Tropical 3×3 | 0,85 | 0,4638 | 0,4495 |
| Sobel 7×7 | 0,77 | 0,4598 | 0,4491 |
| Tropical 7×7 | 0,72 | 0,4534 | 0,4462 |

Contrastes appariés par image (graine 12345, Δ = gauche − droite, IC bootstrap
95 %, 10 000 tirages) :

| Contraste | ΔF | IC 95 % | d_z | Gains |
|---|---|---:|---:|---:|
| Support, Sobel (7×7 − 3×3) | −0,0017 | [−0,0048 ; 0,0014] | −0,08 | 88/200 |
| Support, tropical (7×7 − 3×3) | −0,0033 | [−0,0076 ; 0,0010] | −0,10 | 86/200 |
| Non-linéarité, 3×3 (T − S) | −0,0013 | [−0,0026 ; 0,0001] | −0,13 | 97/200 |
| Non-linéarité, 7×7 (T − S) | −0,0029 | [−0,0051 ; −0,0007] | −0,18 | 75/200 |
| Interaction (T7−T3) − (S7−S3) | −0,0016 | [−0,0043 ; 0,0011] | −0,08 | 92/200 |

* Tous les effets estimés sont négatifs pour le tropical et petits
  (|ΔF| < 0,0035). Le contraste pratique de −0,0046 se décompose en ~−0,0017
  de support et ~−0,0029 de non-linéarité, somme cohérente avec le contraste
  principal.
* Le seul contraste dont l'IC exclut zéro est la non-linéarité à support 7×7
  (−0,0029). L'interaction n'est pas significative : ces données ne montrent
  pas que l'effet de la non-linéarité dépend du support. Il ne faut donc
  conclure ni « l'écart vient du support » ni « l'écart vient de la
  non-linéarité » : les deux contributions sont petites et du même ordre.
* Contrôle de cohérence exact : les cellules partagées avec le run de
  référence (Sobel 3×3, tropical 7×7) donnent les mêmes valeurs par image
  (écart maximal 0). Les runs sont déterministes et comparables.
* Robustesse inter-graines (F moyen/image, 100 images de test par graine) :
  Sobel 3×3 = 0,4401 ± 0,0046 ; tropical 3×3 = 0,4389 ± 0,0031 ;
  Sobel 7×7 = 0,4409 ± 0,0020 ; tropical 7×7 = 0,4394 ± 0,0006.
  Δ tropical−Sobel : 3×3 = −0,0007 / −0,0052 / +0,0023 ; 7×7 = −0,0023 /
  −0,0024 / +0,0001. À 3×3 une graine inverse le signe ; à 7×7 le tropical
  reste derrière sur deux graines et pratiquement à égalité sur la troisième.
* Ces résultats sont descriptifs : 3 graines, un modèle linéaire, une seule
  métrique principale. Ils sont générés par `h3_compare` dans
  `results/2x2/RAPPORT_2X2.md` et `results/2x2/support_2x2.csv`.

### 4.3 Courbe d'apprentissage et efficacité en données

* Figure F_τ vs n (échelle log) avec IC.
* Ajustement puissance : F∞, a, b par opérateur ; test de différence des paramètres.
* Constat du run de référence : pas d'avantage tropical à petite taille
  (Δ moyen = −0,0075 pour n ≤ 10), et la courbe n'est pas monotone (n = 1 :
  +0,0089 ; n = 2 : −0,0362 ; n = 25 : +0,0088 ; n = 100 : −0,0097). Elle est
  calculée sur 50 images de test et reste bruitée ; l'étude définitive doit la
  recalculer sur 200 images et plusieurs graines avant tout ajustement puissance.

### 4.4 Convergence

* Courbes AUC/AP/F1 pixel/F_BSDS de validation vs époque (métriques communes,
  seuil fixe 0,5 ; variante calibrée en sensibilité).
* Tableau des époques et temps pour les jalons « 95 % du meilleur », avec censure.
* Constat du run de référence : le critère pré-spécifié « 95 % du maximum » sature.
  AUC, AP et F_τ@0,5 l'atteignent dès la première évaluation ; le F1 pixel l'atteint
  à l'époque 5 pour les deux opérateurs (0 critère gagné, 4 égalités), et le F_BSDS
  au seuil 0,5 culmine tôt puis dérive à la baisse. Ce critère ne peut donc pas,
  seul, mesurer la vitesse.
* Critère complémentaire descriptif (95 % du gain entre la première évaluation et le
  meilleur) : tropical plus tôt sur AUC (285 vs 315), AP (275 vs 300) et F_τ calibré
  (25 vs 70) ; Sobel plus tôt sur la perte de validation (110 vs 135) ; égalité sur
  le F1 pixel (30 vs 30). Une seule graine et 10 images de convergence : ces époques
  sont descriptives et sans IC.
* Les deux minima de perte tombent à l'époque 400, dernière époque évaluée : ce sont
  des minima **censurés**, pas des points de convergence ; la perte diminue encore en
  fin d'entraînement.
* Conclusion provisoire : pas de différence robuste de vitesse sur les métriques de
  tâche ; l'opérateur affecte l'asymptote et la dérive du seuil 0,5, pas clairement
  la vitesse. Le run définitif devra répéter les trajectoires sur plusieurs graines
  et plus d'images de validation.

### 4.5 Robustesse multi-graines

* Moyenne ± écart-type du F_τ par opérateur ; Δ par graine ; stabilité du seuil.
* Run de référence (3 graines, 100 images de test par graine, seuil propre) :
  Sobel = 0,4401 ± 0,0046 ; tropical = 0,4394 ± 0,0006.
  Δ par graine = −0,0033 / −0,0027 / +0,0039 : une graine inverse le signe.
  Seuils : 0,84 / 0,84 / 0,87 (Sobel) et 0,72 / 0,72 / 0,73 (tropical).
* Tableau des 5 graines si le budget le permet ; pas de surinterprétation sur 3.

### 4.6 Coût

* s/image d'extraction ; temps d'entraînement par époque ; temps de calibration ;
  temps d'évaluation de bout en bout.
* Gradient seul, moyenne des trois étapes d'extraction (train/validation/test) :
  Sobel 3×3 = 0,0093 s/image ; tropical 3×3 = 0,0074 (ratio 0,80×) ;
  Sobel 7×7 = 0,0140 ; tropical 7×7 = 0,0183 (ratio 1,31×).
* Les deux contrôles à support égal donnent des rapports opposés (0,80× et 1,31×),
  et le même Sobel 3×3 vaut 0,0093 s/image dans `tropical3` contre 0,0124 dans
  `full`. La variabilité inter-runs dépasse l'effet opérateur : **aucun surcoût
  fiable de la non-linéarité tropicale ne peut être tiré de ces runs**. Le support
  7×7 semble coûter ~1,5–2,5× le 3×3, à confirmer.
* Le ×1,36 du run de référence (0,0112 contre 0,0152 au test) n'est pas reproduit ;
  il ne doit pas être présenté comme le coût de l'opérateur.
* Mesure à refaire : benchmark isolé, répétitions alternées ou ordre randomisé,
  avec IC sur des mesures répétées.

### 4.7 Transfert hors distribution (NYU Depth V2)

* Vérité principale : discontinuités de profondeur (|∇profondeur| > seuil), plus proches
  de la notion de contour que les frontières de labels.
* Vérité secondaire : frontières de labels.
* Run de référence (50 images, 1 graine, seuil BSDS propre, F global) :
  profondeur = 0,4394 (Sobel) contre 0,4445 (tropical) ; labels = 0,4445 contre
  0,4509. Le tropical est légèrement devant, mais l'écart est petit et ces vérités
  ne sont pas des annotations humaines.
* Les scores NYU ne sont pas comparables aux scores BSDS ; le dire explicitement.

### 4.8 Ablations

1. **Support** : Sobel3 vs Sobel7 ; Tropical3 vs Tropical7 — *fait*, voir §4.2.
2. **Non-linéarité** : Sobel3 vs Tropical3 ; Sobel7 vs Tropical7 — *fait*, voir §4.2.
3. **Poids** : Tropical7 plat vs pondéré (poids calibrés en annexe A).
4. **NMS** : NMS 3×3 (référence), NMS 7×7 et aucun NMS (`--nms-radius 0`). Une
   direction dérivée de la réponse tropicale reste une extension possible ; elle n'est
   pas implémentée ici, et l'ablation actuelle mesure surtout l'effet de
   l'amincissement et de son support.
5. **Caractéristiques** : opérateur seul vs jeu complet 21-D.
6. **Calibration du seuil** : 10/25/50 images ; grille fine vs grossière.

Chaque ablation doit être présentée comme secondaire/exploratoire, avec la même
prudence statistique.

### 4.9 Analyse exploratoire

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
| 2 | Lancer runs principaux, courbe 200 images, convergence, 3 graines (5 si budget), factoriel 2×2, ablations ; figer les artefacts | CSV + figures |
| 3 | Analyse statistique, ajustements de courbe, tableaux, figures finales | Résultats verrouillés |
| 4 | Rédaction (intro, related work, méthode, résultats, discussion) | Draft complet |
| 5 | Relecture interne, reproduction depuis un clone propre, corrections, arXiv/soumission | Manuscrit + artefact |

### 9.2 Priorités en cas de temps limité

1. Run principal (Sobel3 vs Tropical7 plat), 3 graines, 200 images (5 si budget). — *fait*
2. Convergence sur métriques communes. — *fait*
3. Courbe d'apprentissage 200 images. — *fait* (50 images de test)
4. Ablation support/non-linéarité (Tropical3, Sobel7). — *fait* (plan 2×2, §4.2)
5. NMS et poids pondéré. — *à faire*
6. NYU profondeur. — *fait* (50 images, 1 graine)
7. Analyses exploratoires. — *à faire*

### 9.3 Risques et parades

| Risque | Parade |
|---|---|
| Le tropical plat est moins bon que le pondéré | C'est un résultat : l'opérateur sans paramètre est la référence honnête ; le pondéré devient ablation |
| Le désavantage tropical change avec Sobel7 (effet de support) | Résultat clé : l'écart vient du support, pas de la non-linéarité ; recentrer la discussion |
| Les métriques communes saturent à l'époque 1 | Conclusion « pas de différence de vitesse mesurable » ; évaluation dense précoce + perte en secondaire |
| Effet trop petit pour une conférence vision | Cibler IPOL/JMIV/GRETSI, insister sur la méthode et la reproductibilité |
| Temps de calcul | Prioriser §9.2 ; le run de référence prend ≈ 25 min CPU, les contrôles 2×2 ajoutent deux runs comparables |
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
> out-of-distribution transfer to NYU Depth V2. In the reference run, Sobel contours
> yield a small but statistically significant accuracy advantage (ΔF_τ = −0.0046, 95%
> CI [−0.0086, −0.0005]; 80/200 images favor tropical). A 2×2 support × nonlinearity
> design shows that all estimated effects are small and negative; only the 7×7
> nonlinearity contrast excludes zero (−0.0029, 95% CI [−0.0051, −0.0007]), and the
> interaction is inconclusive, so the gap cannot be cleanly attributed to support or
> to nonlinearity. The pre-specified convergence criterion
> saturates, and a complementary gain criterion is mixed; there is no robust
> speed advantage. Extraction-cost measurements are not reproducible across runs, so
> we do not claim a reliable operator overhead. A many-to-one
> consensus metric reverses the sign of the accuracy effect, so the small effect is
> metric-dependent. NYU transfer is slightly favorable to tropical but inconclusive.
> We conclude that tropical operators are not a free lunch for learned boundary
> detection; Sobel remains a strong default when accuracy matters.

Les valeurs sont celles des runs du 2026-12-10 (référence + plan 2×2). Ne pas
soumettre l'abstract sans avoir régénéré chaque chiffre depuis les CSV et exécuté
les ablations restantes.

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

État au 2026-12-10. Les décisions 1–4, 6 et 7 ont été appliquées au run de référence ;
les chiffres du §4 en dépendent. Les décisions 5, 8 et 9 ont été validées le
2026-12-10 : contrôles à support égal sur 3 graines et 200 images de test, cible
IPOL/JMIV (article complet), rédaction en français d'abord. La décision 10 (auteurs
et affiliations) reste à fournir avant la rédaction.

1. **Opérateur tropical primaire** — *appliqué au run de référence* : plat 7×7 sans
   paramètre (`--tropical-variant flat7`). Le pondéré 7×7 reste une ablation
   (`weighted7`), avec poids à recalibrer en annexe A avant toute revendication.
2. **Métrique principale** — *appliquée au run de référence* : F_BSDS un-à-un,
   annotation par annotation, agrégation des compteurs. La métrique consensus du
   pilote est secondaire. Revenir à la consensus comme critère primaire changerait
   le signe du résultat principal (+0,0044 au lieu de −0,0046) ; ce choix doit être
   explicite si vous le souhaitez.
3. **Tolérance et marge** — *proposé et implémenté* : τ = 0,0075 × diagonale et marge
   18 px (dérivée des rayons de flou/support/statistiques). Une valeur fixe `--tau`
   reste disponible pour reproduire d'anciens runs.
4. **Protocole d'annotations** — *proposé et implémenté* : entraînement avec seuil de
   3 votes (nombre d'annotations variable), évaluation par annotation. Si vous voulez
   un entraînement sur une seule annotation (plus proche de l'évaluation), c'est un
   changement de protocole à valider.
5. **Contrôles de support** — *validé et exécuté le 2026-12-10* : le contraste pratique
   Sobel 3×3 vs tropical plat 7×7 reste le résultat de référence ; les contrastes à
   support égal (Sobel 7×7 vs tropical 7×7, Sobel 3×3 vs tropical 3×3) sont les
   résultats scientifiques principaux et ont été exécutés avec 3 graines et 200 images
   de test (`results/sobel7`, `results/tropical3` ; analyse §4.2).
6. **NMS** — *fixé* : Sobel 3×3 pour les deux opérateurs ; ablations NMS 7×7 et
   aucun NMS. La direction tropicale n'est pas implémentée.
7. **Graines** — *proposé* : 3 graines (12 345, 777, 2024) pour le run de référence,
   5 pour la version papier si le budget le permet.
8. **Cible de publication** — *validé le 2026-12-10* : IPOL/JMIV, article complet.
   Le périmètre inclut les ablations, les annexes et l'artefact reproductible.
9. **Langue** — *validé le 2026-12-10* : français d'abord, version anglaise ensuite.
10. **Auteurs et affiliations** — à fournir avant la rédaction.
