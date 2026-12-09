# Hypothèse H1 (précision) : le gradient tropical trouve-t-il mieux les contours que Sobel ?

Projet d'analyse numérique, L3 MI. Partie H1 : Ronhy.

---

## 1. Question et critère

**H1** : le gradient tropical donne-t-il une erreur `1 − F_τ` plus petite que Sobel sur des images **jamais vues** ?

- `P` : part des pixels détectés qui sont à une distance ≤ τ d'un pixel annoté.
- `R` : part des pixels annotés qui sont à une distance ≤ τ d'un pixel détecté.
- `F_τ = 2PR / (P + R)`, erreur = `1 − F_τ`. Appariement « plusieurs-pour-un ».
- Tolérances : τ = 4,3 px (valeur standard) et τ = 2 px.

## 2. Ce qui a été fait

### 2.1 Une seule chaîne, seul l'opérateur change

```
lissage gaussien σ ──► opérateur de gradient ──► amincissement (NMS) ──► seuil
                       Sobel  OU  Tropical
```

| Étape | Fichier | Rôle |
|---|---|---|
| Lissage | [include/utils/gaussian.h](../include/utils/gaussian.h) | noyau gaussien de rayon ⌈3σ⌉, de somme 1 |
| Sobel | [include/method/sobel.h:36](../include/method/sobel.h#L36) | `‖∇I‖ ≈ √(gx²+gy²)/8` (la division par 8 donne exactement ‖g‖₂ sur une image affine) |
| Tropical | [include/method/tropical.h:32](../include/method/tropical.h#L32) | `TG = δ_b − ε_b`, avec seulement des `+`, des `max` et des `min` |
| Amincissement + seuil | [include/utils/edges.h](../include/utils/edges.h) | identiques pour les deux méthodes |
| Mesure F_τ | [include/utils/metrics.h:38](../include/utils/metrics.h#L38) | P, R, F avec tolérance τ |
| Données | [include/utils/synthetic.h:24](../include/utils/synthetic.h#L24) | images synthétiques avec contours exacts |
| Expérience | [h1.cpp](../h1.cpp) | vérifications mathématiques, réglage, test, bootstrap |

Le cœur du gradient tropical ([include/method/tropical.h](../include/method/tropical.h)) :

```cpp
// fenêtre 7x7, poids séparables b(y1, y2) = u[|y1|] + u[|y2|], u[0] = 0, u[i] <= 0
const double b = u[std::abs(dx)] + u[std::abs(dy)];
const double v = image.at(x + dx, y + dy);
dilation = std::max(dilation, v + b);   // δ_b(I)(x) = max_y [ I(x−y) + b(y) ]
erosion  = std::min(erosion,  v - b);   // ε_b(I)(x) = min_y [ I(x+y) − b(y) ]
...
result.at(x, y) = dilation - erosion;   // TG = δ_b − ε_b
```

Trois opérateurs sont comparés :

- **Sobel** : réglage de σ et du seuil.
- **Tropical plat 3×3** (`b = 0`, gradient de Beucher) : réglage de σ et du seuil, aucun poids.
- **Tropical pondéré 7×7** : réglage de σ, du seuil et de 3 poids `u1, u2, u3 ≤ 0`, par **recherche par motifs** ([h1.cpp:113](../h1.cpp#L113)). On essaie `u_i ± pas`, on garde toute amélioration et on divise le pas par 2 sinon. L'objectif est constant par morceaux, donc on ne peut pas utiliser de gradient.

**Choix d'amincissement.** Le gradient tropical est un scalaire et n'a pas de direction. La suppression des non-maxima utilise donc la direction de Sobel pour les **deux** méthodes ([include/utils/edges.h:51](../include/utils/edges.h#L51)). Ainsi, seule la **force** du contour diffère entre les deux chaînes.

### 2.2 Données

Les images BSDS500 n'ont pas été téléchargées. Nous utilisons des **images synthétiques** à vérité terrain exacte ([include/utils/synthetic.h](../include/utils/synthetic.h)), en niveaux de gris, de taille 128×128. Chaque image contient :

- un fond et 4 formes (disques et rectangles tournés, donc des contours obliques et courbes) ;
- une rampe d'éclairage, qui crée des variations lentes qui ne sont pas des contours ;
- un flou σ = 0,8, comme une caméra ;
- un bruit gaussien d'écart-type tiré dans [4, 24].

La vérité terrain est formée des pixels où l'étiquette de forme change.

- **40 images** pour régler (graines 1 à 40), **100 images disjointes** pour tester (graines 1001 à 1100).
- On ignore une bordure de 16 px, car les filtres laissent un bord à 0. La règle est la même pour toutes les méthodes.
- Tout est déterministe : on obtient les mêmes chiffres à chaque exécution.

## 3. Vérifications mathématiques (partie 1 de `h1.cpp`)

Les trois résultats théoriques de la section 4 du sujet ont été **vérifiés numériquement** ([h1.cpp:26](../h1.cpp#L26)). Sortie complète : [results/h1/output.txt](../results/h1/output.txt).

| Résultat | Théorie | Mesuré |
|---|---|---|
| (a) Image affine `I = 50 + 3x − 2y` : TG plat 3×3 = `2r‖g‖₁` | 10 | **10,0000** |
| (a) TG plat 7×7 (r = 3) | 30 | **30,0000** |
| (a) Sobel/8 = `‖g‖₂` | √13 = 3,6056 | **3,6056** |
| (b) Bruit pur : `E[TG plat]/σ = 2·E[max_{i≤9} Z_i]` | 2,970 | **2,963** |
| (b) Bruit pur : `E[Sobel/8]/σ` | 0,543 | **0,542** |
| (b) Rapport contraste/bruit, TG plat | 0,34 h/σ | **0,337 h/σ** |
| (b) Rapport contraste/bruit, Sobel | 0,92 h/σ | **0,922 h/σ** |
| (c) `max\|TG(I)−TG(J)\| ≤ osc(I−J) ≤ 2‖I−J‖∞` | inégalités | **9,793 ≤ 9,990 ≤ 9,992** |

Comment lire ces chiffres :

- **(a)** Les deux opérateurs estiment bien le gradient. Le tropical mesure la norme ℓ¹ multipliée par `2r`, Sobel mesure la norme ℓ². C'est exact sur une image affine.
- **(b)** Sur une image **non lissée**, le tropical plat est environ **2,7 fois plus sensible au bruit** (0,92 / 0,337). Pris seul, il devrait donc perdre.
- **(c)** Le gradient tropical est stable : une perturbation bornée de l'image donne une variation bornée du gradient. La borne est presque atteinte (9,79 contre 9,99).

## 4. Résultats expérimentaux (partie 2 de `h1.cpp`)

Pour chaque τ, tous les paramètres sont réglés sur les 40 images d'entraînement. Ils sont ensuite **figés** et appliqués aux 100 images de test. `ΔF` est la différence moyenne par image avec Sobel (comparaison **appariée**). L'intervalle de confiance à 95 % vient d'un bootstrap à 2000 tirages ([h1.cpp:140](../h1.cpp#L140)).

### τ = 4,3 px

| Opérateur | σ | seuil | u (u1, u2, u3) | P | R | **F_τ** | **ΔF vs Sobel [IC 95 %]** |
|---|---|---|---|---|---|---|---|
| Sobel | 2,0 | 0,06 | – | 0,983 | 0,926 | **0,948** | – |
| Tropical plat 3×3 | 2,8 | 0,04 | (0, −∞, −∞) | 0,997 | 0,956 | **0,974** | **+0,026 [+0,016 ; +0,040]** |
| Tropical pondéré 7×7 | 2,8 | 0,02 | (−4,0 ; −1,5 ; −13,5) | 0,992 | 0,972 | **0,982** | **+0,033 [+0,022 ; +0,047]** |

### τ = 2 px (tout réglé de nouveau)

| Opérateur | σ | seuil | u (u1, u2, u3) | P | R | **F_τ** | **ΔF vs Sobel [IC 95 %]** |
|---|---|---|---|---|---|---|---|
| Sobel | 2,0 | 0,06 | – | 0,982 | 0,887 | **0,925** | – |
| Tropical plat 3×3 | 2,0 | 0,06 | (0, −∞, −∞) | 0,967 | 0,922 | **0,938** | **+0,013 [+0,003 ; +0,022]** |
| Tropical pondéré 7×7 | 2,0 | 0,02 | (−5,5 ; −4,0 ; −15,0) | 0,988 | 0,931 | **0,958** | **+0,032 [+0,021 ; +0,046]** |

### Effet du niveau de bruit (τ = 2 px)

| Opérateur | bruit < 14 | bruit ≥ 14 |
|---|---|---|
| Tropical plat 3×3 | +0,026 [+0,015 ; +0,039] | **−0,002 [−0,016 ; +0,012]** (pas de différence) |
| Tropical pondéré 7×7 | +0,034 [+0,022 ; +0,050] | **+0,030 [+0,011 ; +0,055]** |

Comptage image par image à τ = 2 px : le tropical pondéré bat Sobel sur 62 images de test sur 100, le tropical plat sur 66 sur 100. Les scores par image sont dans `results/h1/test_tau20.csv` et `results/h1/test_tau43.csv`.

### Exemple (première image de test, τ = 2 px, bordure ignorée retirée)

![exemple](h1/exemple.png)

Sobel coupe plus souvent les contours, d'où un rappel plus faible (0,887 contre 0,931). Les trois méthodes ratent le contour du rectangle central, dont le contraste est trop faible.

## 5. Interprétation

1. **Le gain vient du rappel.** La précision P est déjà proche de 1 pour les trois opérateurs. Le tropical retrouve davantage de pixels annotés : R passe de 0,887 à 0,931 à τ = 2 px.
2. **Lien avec (a).** Après lissage, un saut devient une rampe. Sobel mesure la **pente locale**. Le tropical mesure `max − min` sur la fenêtre, donc la variation **cumulée** sur `2r+1` pixels (`≈ 2r‖∇I‖₁`). Pour un contour faible, le signal tropical grandit avec la fenêtre.
3. **Lien avec (b).** Le défaut de sensibilité au bruit du tropical **plat** se voit bien. Sur les images très bruitées (bruit ≥ 14), son avantage disparaît (−0,002, intervalle qui contient 0). Les **poids** `u ≤ 0` pénalisent les pixels lointains et coupent ce bruit : le tropical **pondéré** garde +0,030 même avec un bruit fort. C'est exactement ce que prévoit le sujet : « pour gagner, il faut des poids b qui coupent le bruit ».
4. **Lien avec (c).** La stabilité `|TG(I)−TG(J)| ≤ 2‖I−J‖∞` garantit qu'un petit bruit ne peut changer la réponse que d'une quantité bornée. Combinée au lissage, cela explique que le tropical pondéré reste robuste.

## 6. Limites (à dire honnêtement)

- **Données synthétiques seulement.** Les images sont constantes par morceaux, avec des contours nets : c'est le cas idéal pour un gradient morphologique `max − min`. Le sujet, sur BSDS500, obtient **aucune différence significative à τ = 4,3 px** et un gain de +0,026 seulement pour le tropical pondéré à τ = 2 px, donc « H1 mitigée ». Nos chiffres absolus (F ≈ 0,93–0,98) sont aussi bien plus élevés que sur des images naturelles. Ils ne sont **pas comparables** à ceux de BSDS500.
- **Seuil en bord de grille.** Le tropical pondéré choisit le seuil 0,02, la plus petite valeur de la grille. Une grille plus fine pourrait encore légèrement augmenter son score. Cela ne peut qu'aller dans le sens de H1.
- **Direction de Sobel partagée.** Pour l'amincissement, le tropical utilise la direction de Sobel. On compare donc la force du contour, pas une chaîne 100 % tropicale.
- **Appariement « plusieurs-pour-un ».** Il est plus simple que l'appariement officiel de BSDS, mais la règle est la même pour toutes les méthodes. Nous avons vérifié que les épaisseurs sont comparables : sur l'image d'exemple, il y a 378, 379 et 384 pixels détectés pour 388 pixels annotés. Le tropical ne gagne donc pas en produisant des contours plus épais.
- **Un seul tirage du jeu de données** (graines fixes). Il n'y a pas de répétition sur plusieurs jeux d'entraînement.

## 7. Conclusion pour H1

> **Sur images synthétiques à vérité terrain exacte, H1 est soutenue.** Avec des paramètres réglés sur 40 images et testés sur 100 images jamais vues :
>
> - le **tropical pondéré** (3 paramètres) réduit l'erreur `1 − F` de façon significative : ΔF = **+0,033** à τ = 4,3 px et **+0,032** à τ = 2 px, intervalles qui ne contiennent pas 0 ;
> - le **tropical plat** gagne moins (+0,026 et +0,013) et **ne gagne plus quand le bruit est fort**, comme le prévoit la borne (b).
>
> Le gain vient du rappel et des **poids**, pas du seul remplacement de la somme par max/min. Comme sur BSDS500 le sujet obtient un résultat seulement mitigé, on ne peut pas généraliser aux images naturelles. La conclusion prudente est : *le gradient tropical pondéré est au moins aussi précis que Sobel, et meilleur sur des contours nets et bruités*.

## 8. Reproduire

```bash
g++ -std=c++17 -O2 h1.cpp -o h1
mkdir -p results/h1
./h1 | tee results/h1/output.txt     # ≈ 9 minutes sur 1 cœur
```

Le programme écrit :

- `results/h1/output.txt` : tableaux de la partie 3 et de la partie 4 ;
- `results/h1/test_tau43.csv` et `results/h1/test_tau20.csv` : F par image et par méthode ;
- `results/h1/example_*.ppm` : images de l'exemple (non commitées).

**Code commun et code propre à H1.** La chaîne commune est partagée avec H2 et H3 et se trouve déjà dans `main` :

- `include/utils/` : `convolution.h`, `gaussian.h`, `edges.h` ;
- `include/method/` : `sobel.h`, `tropical.h`.

H1 ajoute seulement :

- `include/utils/metrics.h` : la F-mesure ;
- `include/utils/synthetic.h` : les images synthétiques ;
- `h1.cpp` : l'expérience ;
- `results/h1/` : les résultats ;
- ce rapport.

Références : Sobel et Feldman (1968) ; Beucher et Lantuéjoul (1979) ; Maragos, Charisopoulos et Theodosis, *Tropical geometry and machine learning*, Proc. IEEE 109(5), 2021 ; Arbeláez et al., IEEE TPAMI 33(5), 2011.
