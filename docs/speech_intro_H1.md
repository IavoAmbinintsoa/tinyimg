# Speech : introduction (diapos 1 à 10) + H1 (diapos 11 à 18)

Correspond au diaporama de la branche `presentation-ronhy`. Ouvre `docs/presentation/pres/index.html` dans un navigateur ; touche **N** pour les notes orateur, **M** pour le plan, **F** pour le plein écran.

Durée visée : **environ 7 minutes** pour ces 18 diapos (la soutenance entière fait 10 à 13 min, H2 et H3 viennent après).
Chaque diapo s'anime par clics : « [clic] » indique quand appuyer sur → .

Pour chaque diapo, tu trouveras :
- **À l'écran** : ce que le jury voit ;
- **Speech** : ce que tu dis (à apprendre à peu près, pas mot à mot) ;
- **Comprendre** : l'explication des termes, pour toi.

---

## 0. Le projet en 2 minutes (à lire avant tout)

**Une image**, c'est un tableau de nombres. Chaque case (pixel) a une intensité : 0 = noir, 255 = blanc.

**Un contour**, c'est l'endroit où l'intensité change brusquement. Exemple : une ligne de pixels `10 10 10 90 90 90` → le contour est entre le 10 et le 90.

**Détecter un contour**, c'est calculer en chaque pixel un nombre (le « gradient ») qui est grand quand ça change beaucoup autour, petit quand c'est uniforme. Ensuite on garde les pixels où ce nombre est grand.

**La méthode classique : Sobel.** On regarde un carré 3×3 autour du pixel, on multiplie chaque valeur par un poids, et on **additionne**. C'est l'algèbre « normale » : addition (Σ) et multiplication (×).

**L'idée du projet : l'algèbre tropicale (ou « max-plus »).** On garde la même idée mais on change les deux opérations :
- l'**addition** devient **max** ;
- la **multiplication** devient **+**.

Concrètement, au lieu de « somme pondérée », on calcule le **max** des valeurs de la fenêtre (= dilatation) et le **min** (= érosion). La différence **max − min** est le **gradient tropical (TG)**. Si dans la fenêtre il y a du 10 et du 90, TG = 90 − 10 = 80 : il y a un contour.

> Pourquoi « tropical » ? Le nom vient du mathématicien brésilien Imre Simon (São Paulo, près du tropique). Ça n'a rien à voir avec la météo.

**Le projet se découpe en 3 hypothèses :**
- **H1 (toi)** : le tropical est-il **plus précis** que Sobel ?
- **H2** : est-il **plus rapide / moins coûteux** ?
- **H3** : peut-on l'**apprendre** (réseau de neurones) aussi bien ?

**Ta conclusion H1 :** oui, sur des images synthétiques, le tropical **pondéré 7×7** trouve significativement mieux les contours que Sobel (+0,03 de score F), surtout parce qu'il **rate moins de contours** (meilleur rappel).

---

## Diapo 1 — Titre

**À l'écran :** le titre, les trois noms et leur hypothèse. À droite, une ligne balaie une image et la remplace par ses contours, calculés en direct avec max − min.

**Speech :**
> « Bonjour. Nous allons vous présenter notre projet : la détection de contours par l'algèbre tropicale. Je suis Ronhy, je m'occupe de l'hypothèse H1 sur la précision ; Iavonirina présentera H2 sur le coût de calcul, et Mbolamamy H3 sur l'apprentissage.
> À droite, vous voyez exactement ce qu'on fait : une image qui se transforme en carte de ses contours. Et ce calcul utilise seulement des maximums et des minimums. »

---

## Diapo 2 — Contexte : Sobel, la référence, et notre idée

**À l'écran (3 clics) :** pourquoi les contours comptent ; puis l'encadré bleu « La référence : le filtre de Sobel » avec sa formule (somme de produits) ; puis la formule tropicale (max de sommes) et Σ → max, × → + ; enfin la note sur le nom « tropical ».

**Speech :**
> « Un contour sépare deux régions. C'est l'information la plus compacte d'une image, et c'est la première étape de la segmentation, de la reconnaissance d'objets ou de l'imagerie médicale.
> [clic] La méthode de référence, c'est le **filtre de Sobel**, proposé en 1968. Il est simple, rapide, présent dans toutes les bibliothèques. Il calcule une **somme de produits** : chaque voisin est multiplié par un poids, puis on additionne. **C'est contre Sobel que nous comparons tout notre travail.**
> [clic] Notre idée : garder la même structure, mais changer les opérations. La somme devient un **maximum**, le produit devient une **addition**. On obtient un « max de sommes » : c'est l'algèbre max-plus, dite tropicale.
> [clic] Le mot « tropical » est un hommage au mathématicien brésilien Imre Simon. Ça n'a rien à voir avec la météo. »

**Comprendre :**
- **(Σ, ×)** = l'algèbre habituelle. **(max, +)** = l'algèbre tropicale. En maths, chacune est un *semi-anneau* : un ensemble muni d'une « addition » et d'une « multiplication ».
- Dans le max-plus, l'élément neutre du max est **−∞** (max(a, −∞) = a), comme 0 pour l'addition.
- K(y) = poids de Sobel, b(y) = poids tropical, I(x − y) = valeur du voisin.

---

## Diapo 3 — Une question, trois hypothèses

**À l'écran (3 clics) :** la question « … un meilleur détecteur **que Sobel** ? », puis trois colonnes H1, H2, H3, chacune avec sa question et son auteur.

**Speech :**
> « Toute l'étude tient en une question : remplacer somme et produit par max et plus, est-ce que ça donne un meilleur détecteur que Sobel ?
> On l'a découpée en trois hypothèses, toutes testées face à Sobel. [clic] **H1, la précision** : le tropical trouve-t-il les contours plus précisément ? C'est ma partie. [clic] **H2, le coût** : sans multiplication, est-il moins cher à calculer ? [clic] **H3, l'apprentissage** : dans un détecteur appris, fait-il mieux ?
> Tous les algorithmes sont écrits par nous, en C++. »

---

## Diapo 4 — Plan de la soutenance

**À l'écran :** les cinq parties numérotées, avec l'orateur de chacune.

**Speech :**
> « Voici notre plan. D'abord le **cadre commun** : les outils que les trois hypothèses partagent. Ensuite chaque hypothèse, présentée par son auteur : **H1** la précision, **H2** le coût de calcul, **H3** l'apprentissage. Enfin un **bilan** qui croise les trois réponses. »

---

## Diapo 5 — Transition : Partie 1, Cadre commun

**À l'écran :** fond noir, grand « 1 », la question « Quelles briques les trois hypothèses partagent-elles ? ». À droite, un champ de pixels en mouvement dont les contours sont recalculés en direct.

**Speech :**
> « Commençons par le cadre commun : ce qu'est un contour, comment Sobel le mesure, comment l'algèbre max-plus le mesure, et comment on juge la qualité d'une détection. »

---

## Diapo 6 — Contour, fenêtre et Sobel

**À l'écran (5 clics) :** une image synthétique, puis la formule I : Ω → ℝ et une matrice 3×3 `10 10 90`, puis la notion de fenêtre k×k, puis les noyaux de Sobel et le calcul G_S = 40.

**Speech :**
> « Une image en niveaux de gris, comme celle-ci, c'est une fonction I qui à chaque pixel associe une intensité. Un contour, c'est une variation brusque de cette intensité. [clic]
> Si on zoome sur un bord, on voit des nombres : 10 d'un côté, 90 de l'autre. [clic] Le contour est là, entre les deux.
> [clic] Pour le détecter, un opérateur lit une **fenêtre** autour de chaque pixel : un carré de côté k = 2r + 1. Sobel utilise une fenêtre 3×3 ; notre version tropicale pondérée va jusqu'à 7×7.
> [clic] Sobel, c'est deux masques : K_x mesure la variation horizontale, K_y la verticale. Sur notre patch, g_x = 40, g_y = 0, donc la force du contour G_S vaut 40. [clic] On garde aussi la direction θ, qui servira à amincir les contours. »

**Comprendre :**
- **I : Ω ⊂ ℤ² → ℝ** : Ω est la grille des pixels (coordonnées entières), ℝ l'intensité.
- **Fenêtre k×k, rayon r** : r = 1 → 3×3 ; r = 3 → 7×7. m = k² = nombre de pixels de la fenêtre.
- **Masque K_x** : `(-1 0 1 / -2 0 2 / -1 0 1) × 1/8`. On fait (colonne droite − colonne gauche), en donnant un poids 2 à la ligne du milieu (ça lisse un peu). Le 1/8 normalise.
  Calcul : chaque ligne donne −10 + 90 = 80 ; avec les poids 1, 2, 1 : 80 + 160 + 80 = 320 ; 320 / 8 = **40**.
- **K_y = K_xᵀ** (transposée) : même chose verticalement. Ici les lignes sont identiques → g_y = 0.
- **G_S = √(g_x² + g_y²)** : la longueur du vecteur gradient = force du contour.
- **θ = atan2(g_y, g_x)** : l'angle du gradient, il dit dans quelle direction l'intensité monte.

---

## Diapo 7 — Max-plus : dilatation et érosion  *(badge « Démontré »)*

**À l'écran (10 étapes) :** les formules δ, ε, TG ; à gauche l'« Algorithme 1 » ; à droite on parcourt le patch case par case, δ et ε se mettent à jour ; à la fin TG₀ = 80 contre G_S = 40.

**Speech :**
> « Passons au max-plus. La somme devient un max, le produit devient un plus. Ça donne deux opérations : la **dilatation** δ, qui prend le maximum de l'image plus un poids b, et l'**érosion** ε, le minimum de l'image moins ce poids. Le gradient tropical, c'est la différence : TG = δ − ε.
> On démarre avec δ = −∞ et ε = +∞, les éléments neutres. [clics successifs] On parcourt les 9 cases : dès la troisième case, on rencontre 90, la dilatation vaut 90 ; l'érosion reste à 10.
> [dernier clic] Résultat : TG₀ = 90 − 10 = 80, c'est le gradient de Beucher, contre 40 pour Sobel. »

**Comprendre :**
- **Dilatation** = « le plus clair du voisinage ». **Érosion** = « le plus sombre du voisinage ». Ce sont les opérations de base de la **morphologie mathématique**.
- **TG = max − min** = l'écart de luminosité dans la fenêtre. Uniforme → 0 ; contour → grand.
- **TG₀ / gradient de Beucher** : cas « plat », b = 0 partout sur une fenêtre 3×3 (Beucher et Lantuéjoul, 1979).
- **b(y)** : le « poids » tropical. Comme on additionne au lieu de multiplier, un poids 0 veut dire « pixel pris tel quel », un poids négatif veut dire « pixel pénalisé », −∞ veut dire « pixel ignoré ».
- Attention : 80 vs 40 ne veut pas dire « le tropical est meilleur » ; les échelles sont différentes. Ce qui compte, c'est le rapport contour/bruit (diapo 9) et le score final (diapo 10).

---

## Diapo 8 — La pondération 7×7  *(badge « Démontré »)*

**À l'écran (3 étapes) :** formule b = u(|y₁|) + u(|y₂|) ; un signal 1D `10 10 10 10 90 90 90` ; deux diagrammes en barres (dilatation, érosion) ; TG = 88 − 10 = 78.

**Speech :**
> « La vraie méthode qu'on propose est **pondérée**. Le poids b dépend de la distance au centre, et il est **séparable** : b = u(|y₁|) + u(|y₂|), avec u(0) = 0 et u négatif. Plus un pixel est loin, plus il est pénalisé.
> Exemple en une dimension, sur ce signal, avec u = 0, −2, −5, −10. [clic] Pour la dilatation, le 90 le plus proche est à distance 1, il vaut 90 − 2 = 88. [clic] Pour l'érosion, le pixel central vaut 10, sans pénalité. [clic] TG = 88 − 10 = 78, au lieu de 80 en plat.
> Le 3×3 plat est juste un cas particulier : u vaut −∞ dès la distance 2. »

**Comprendre :**
- **Séparable** : le poids 2D est la somme d'un poids horizontal et d'un poids vertical. Il n'y a donc que **3 paramètres** à choisir : u(1), u(2), u(3) (u(0) = 0 fixé).
- **Pourquoi pénaliser les pixels lointains ?** Dans une grande fenêtre 7×7, la probabilité de tomber sur un pixel très bruité augmente. Les poids négatifs réduisent leur influence → **moins sensible au bruit**.
- Calcul complet de la dilatation : distances 1, 2, 3 côté droit → 90−2 = 88, 90−5 = 85, 90−10 = 80 ; côté gauche → 10, 10−2… → max = **88**. Érosion : min de 10, 10+2, 10+5, 10+10, 90+2… → **10**.

---

## Diapo 9 — Chaîne commune et amincissement

**À l'écran (5 étapes) :** deux chaînes : Gris → Flou G_σ → **Sobel** / **Tropical** → Amincissement → Seuil. Un profil de barres `5 20 40 25 8` devient `0 0 40 0 0`.

**Speech :**
> « Pour comparer honnêtement avec Sobel, on utilise la même chaîne de traitement : passage en gris, flou gaussien, opérateur de gradient, amincissement, seuil. **Seule l'étape du gradient change.**
> L'amincissement garde un pixel seulement s'il est plus fort que ses deux voisins dans la direction du gradient. [clics] Ici, sur le profil 5, 20, 40, 25, 8, seul le 40 survit : le contour fait un pixel d'épaisseur.
> Le gradient tropical n'a pas de direction ; on utilise donc la direction de Sobel pour les deux méthodes. On ne compare que la **force** du contour. »

**Comprendre :**
- **Flou gaussien G_σ** : on moyenne chaque pixel avec ses voisins (poids en cloche). σ règle la force du flou. Ça enlève une partie du bruit.
- **Amincissement = NMS (Non-Maximum Suppression)** : un contour réel donne une « bosse » de plusieurs pixels ; on ne garde que le sommet. La direction θ est arrondie à 0°, 45°, 90° ou 135°, et on compare avec les 2 voisins dans cette direction.
- **Seuil** : après l'amincissement, on garde les pixels dont la valeur dépasse un seuil (paramètre à régler).

---

## Diapo 10 — Mesurer la qualité

**À l'écran (5 étapes) :** une grille 8×8 ; gris = vrai contour V ; ● = pixels détectés D ; vert = bons (TP), rouge = faux (FP), violet = manqués (FN) ; formules P, R, F = 0,74.

**Speech :**
> « Comment dire qu'une détection est bonne ? [clic] En gris, le vrai contour, qu'on connaît. [clic] Les points, ce que l'algorithme a détecté.
> [clic] Un point détecté est **correct** s'il est à une distance au plus τ d'un vrai contour : ici 4 vrais positifs, et 2 faux positifs, trop loin. [clic] Et un pixel du vrai contour qu'aucun point ne couvre est un **manqué** : 1 faux négatif.
> [clic] On en tire la **précision** P, la part des détections justes, le **rappel** R, la part du vrai contour retrouvée, et le **score F**, qui combine les deux : ici 0,74. Plus F est proche de 1, mieux c'est. »

**Comprendre :**
- **TP (true positive)** : détecté ET vrai contour à côté. **FP (false positive)** : détecté mais rien à côté (fausse alarme). **FN (false negative)** : vrai contour non trouvé (oubli).
- **Précision P = TP / (TP + FP)** = « quand je dis contour, ai-je raison ? » Ici 4/6 = 0,67.
- **Rappel R = TP / (TP + FN)** = « ai-je trouvé tous les contours ? » Ici 5/6 = 0,83.
- **F = 2PR / (P + R)** = moyenne harmonique ; elle est faible si l'un des deux est faible. Ici 0,74.
- **Tolérance τ** : on accepte un petit décalage (un contour décalé d'un pixel reste « bon »). On a testé τ = 4,3 px (valeur standard de la littérature, BSDS500) et τ = 2 px (plus exigeant).
- **Erreur** = 1 − F. H1 dit : « le tropical a une erreur plus petite ».

---

# Partie H1 — Précision

## Diapo 11 — Transition : Partie 2, Hypothèse H1

**À l'écran :** fond noir, grand « 2 », « Précision », la question de H1 et le critère ΔF > 0.

**Speech :**
> « J'en viens à ma partie, **H1 : la précision**. La question : le gradient tropical détecte-t-il les contours plus précisément que Sobel ?
> Mon critère est simple : ΔF, la différence de score F entre tropical et Sobel. H1 est soutenue si ΔF est positif sur 100 images jamais vues, avec un intervalle de confiance à 95 % entièrement au-dessus de zéro. »

---

## Diapo 12 — Trois détecteurs face à face

**À l'écran (3 clics) :** trois colonnes, chacune avec sa fenêtre de poids dessinée : Sobel 3×3 (les poids −1 0 1 / −2 0 2 / −1 0 1), tropical plat 3×3 (des 0 au centre), tropical pondéré 7×7 (des poids négatifs qui grandissent avec la distance).

**Speech :**
> « Je compare trois détecteurs. [clic] **Sobel 3×3**, la référence : une somme pondérée des voisins, avec deux réglages, le flou et le seuil.
> [clic] **Le tropical plat 3×3**, ou gradient de Beucher : max moins min, sans aucun poids. Lui aussi n'a que deux réglages.
> [clic] **Le tropical pondéré 7×7**, notre version : max moins min sur une fenêtre plus grande, avec une pénalité qui augmente avec la distance au centre. Il a trois réglages de plus : les poids u₁, u₂, u₃. »

**Comprendre :**
- Les nombres de la fenêtre pondérée sont b = u(|i|) + u(|j|), avec les poids réglés à τ = 2 : u = (0 ; −5,5 ; −4 ; −15). Plus la case est foncée, plus le pixel compte.
- Le plat 3×3 est un cas particulier du pondéré : poids 0 au centre, −∞ (pixel ignoré) ailleurs.

---

## Diapo 13 — Protocole et données synthétiques

**À l'écran (5 clics) :** une image se construit couche par couche, la liste des couches s'allume au fur et à mesure ; puis la chaîne « 40 images de réglage → paramètres figés → 100 images de test ».

**Speech :**
> « Pour les comparer, il faut connaître la vérité. Les données : des images 128×128 que je fabrique moi-même, couche par couche. [clic] Un fond, [clic] quatre formes, disques et rectangles tournés, ce qui donne le vrai contour **exact** ; [clic] une rampe d'éclairage, qui varie sans être un contour ; [clic] un léger flou, comme une caméra ; [clic] et du bruit, plus ou moins fort.
> [clic] Méthode : je règle tous les paramètres sur 40 images ; je les **fige** ; puis je teste sur 100 autres images jamais vues, avec τ = 4,3 puis 2 pixels. »

**Comprendre :**
- **Pourquoi des images synthétiques ?** Parce qu'on connaît le vrai contour parfaitement (pixels où on change de forme). Sur des photos réelles (base BSDS500), le contour est dessiné à la main par des humains, donc imparfait — et on ne l'a pas téléchargée.
- **Rampe d'éclairage** : un dégradé lent ; un bon détecteur ne doit **pas** le prendre pour un contour.
- **Bruit σ ∈ [4 ; 24]** : on ajoute à chaque pixel un nombre aléatoire (loi normale) d'écart-type entre 4 et 24, tiré au hasard pour chaque image.
- **Réglage / test (« paramètres figés »)** : comme à un examen, on n'a pas le droit de régler les paramètres sur les images qui servent à noter. Sinon on « triche » (sur-apprentissage).
- **Paramètres réglés** : σ du flou et seuil pour tous ; en plus u(1), u(2), u(3) pour le pondéré, par **recherche par motifs** : on essaie chaque poids ± un pas, on garde si ça améliore, sinon on divise le pas par 2. (On ne peut pas dériver le score F, il fait des « marches ».)
- **IC 95 % (intervalle de confiance)** : la fourchette dans laquelle se trouve probablement le vrai gain. S'il ne contient pas 0, le gain n'est pas dû au hasard.
- Tout est **déterministe** (graines fixes) : mêmes chiffres à chaque exécution. On ignore une bordure de 16 px, pareil pour toutes les méthodes.

---

## Diapo 14 — Théorie : pente, bruit et stabilité  *(badge « Démontré »)*

**À l'écran (3 étapes) :** trois encadrés (a) Pente, (b) Bruit pur, (c) Stabilité.

**Speech :**
> « Avant les expériences, trois résultats théoriques, que j'ai aussi vérifiés numériquement.
> (a) Sur une **pente** régulière, les deux opérateurs mesurent bien le gradient : le tropical donne 2r fois la norme 1 du gradient, Sobel la norme 2. Sur notre exemple : 10 en 3×3, 30 en 7×7, contre 3,61 pour Sobel. Le tropical **grandit avec la fenêtre**.
> [clic] (b) Sur du **bruit pur**, sans lissage, le tropical réagit beaucoup plus : 2,97 σ contre 0,54 σ. Le rapport contour sur bruit est 0,34 contre 0,92 : sur image brute, le tropical plat est environ **2,7 fois plus sensible au bruit**. Il devrait donc perdre — sauf si le lissage et les poids corrigent ça.
> [clic] (c) **Stabilité** : si on perturbe l'image d'au plus ε en chaque pixel, le gradient tropical bouge d'au plus 2ε. [clic] Sobel a une borne comparable, √5/2. »

**Comprendre :**
- **(a)** Image test : I = 50 + 3x − 2y, gradient g = (3, −2).
  - **Norme 1** ‖g‖₁ = |3| + |−2| = 5 ; avec r = 1 : 2·1·5 = **10** ; r = 3 : 2·3·5 = **30**.
  - **Norme 2** ‖g‖₂ = √(9 + 4) = √13 = **3,61** (Sobel).
  - Intuition : sur une pente, max − min dans la fenêtre = pente × largeur de la fenêtre.
- **(b)** Avec seulement du bruit, max − min de 9 valeurs aléatoires est grand (un max et un min extrêmes), alors que Sobel fait une moyenne pondérée qui compense. **h** = hauteur du saut d'un contour, **σ** = force du bruit. « h/σ » = qualité du signal.
- **(c)** **‖I − J‖∞** = la plus grande différence pixel par pixel entre deux images. La borne dit : petite perturbation → petite variation du gradient. Mesuré : 9,79 ≤ 9,99, la borne est presque atteinte.
- Badge **« Démontré »** = résultat mathématique ; **« Mesuré »** = résultat expérimental ; **« Complément »** = ajouté par nous.

---

## Diapo 15 — Résultats et bootstrap  *(badge « Mesuré »)*

**À l'écran (3 clics) :** barres F à τ = 4,3 (dès l'arrivée) (0,948 / 0,974 / 0,982), à τ = 2 (0,925 / 0,938 / 0,958), puis 4 intervalles de confiance de ΔF, tous à droite de 0.

**Speech :**
> « Les résultats sur les 100 images de test. À τ = 4,3 pixels : Sobel 0,948, tropical plat 0,974, tropical pondéré 0,982. [clic] À τ = 2 pixels, plus strict : 0,925, 0,938 et 0,958. Le pondéré est le meilleur dans les deux cas.
> [clic] Pour savoir si c'est significatif, j'ai fait un **bootstrap** avec 2000 tirages. Les quatre intervalles de ΔF excluent zéro : environ +0,03 pour le pondéré, aux deux tolérances.
> Une nuance : le tropical plat, à τ = 2 et avec un bruit fort, n'apporte plus rien : −0,002, intervalle qui contient zéro. C'est exactement ce que prévoyait le résultat (b). »

**Comprendre :**
- **ΔF apparié** : pour chaque image de test, on calcule F_trop − F_Sobel, puis la moyenne sur les 100 images. « Apparié » = on compare sur les mêmes images.
- **Bootstrap** : on tire au hasard 100 images parmi les 100 **avec remise** (certaines plusieurs fois, d'autres pas du tout), on recalcule la moyenne de ΔF, et on recommence 2000 fois. On trie les 2000 moyennes : la 50ᵉ et la 1950ᵉ donnent l'IC à 95 %. Ça évite d'avoir à supposer une loi normale.
- Chiffres ΔF [IC 95 %] :
  - plat τ=4,3 : +0,026 [0,016 ; 0,040] ; pondéré τ=4,3 : +0,033 [0,022 ; 0,047]
  - plat τ=2 : +0,013 [0,003 ; 0,022] ; pondéré τ=2 : +0,032 [0,021 ; 0,046]
- Image par image (τ = 2) : le pondéré bat Sobel sur 62 images sur 100.

---

## Diapo 16 — Sur une image de test

**À l'écran (3 clics) :** cinq vignettes de la première image de test (τ = 2 px) : image bruitée et vérité terrain, puis [clic] Sobel, [clic] tropical plat, [clic] tropical pondéré, avec le nombre de pixels détectés ; enfin deux encadrés sur le rappel.

**Speech :**
> « Voici ce que ça donne sur une vraie image de test. À gauche l'image bruitée, puis la vérité terrain, 388 pixels de contour.
> [clic] Sobel : il **coupe** plusieurs contours, regardez le haut du losange et le petit disque. [clic] Le tropical plat fait un peu mieux. [clic] Le pondéré suit davantage les contours.
> Les trois détectent à peu près le même nombre de pixels, 378, 379 et 384 : le tropical ne gagne donc pas en épaississant les traits. Et les trois ratent le rectangle central, trop peu contrasté.
> [clic] En moyenne, le rappel passe de 0,887 pour Sobel à 0,931 pour le pondéré. »

**Comprendre :**
- Cette image est la vraie sortie du programme `h1.cpp` (fichier `docs/h1/exemple.png`).
- 0,887 et 0,931 sont les rappels moyens sur les 100 images (τ = 2 px), pas ceux de cette seule image.

---

## Diapo 17 — D'où vient le gain ?  *(badge « Mesuré »)*

**À l'écran (3 étapes) :** un profil en rampe `10 10 10 10 30 50 70 90 90 90 90` ; Sobel lit 3 px (pente 20) ; tropical lit 7 px (variation 80) ; rappel 0,887 → 0,931.

**Speech :**
> « D'où vient ce gain ? Après le flou, un saut net devient une **rampe**. [clic] Sobel, sur 3 pixels, ne voit que la pente locale : 20. [clic] Le tropical, sur 7 pixels, mesure toute la variation cumulée : 80.
> [clic] Résultat : les contours faibles ressortent mieux, et le tropical en **rate moins**. Le rappel passe de 0,887 à 0,931. La précision, elle, était déjà proche de 1 pour tout le monde.
> Les poids jouent sûrement un rôle contre le bruit, mais nous ne l'avons pas isolé expérimentalement. »

**Comprendre :**
- Pente Sobel au pixel central (valeur 50) : (70 − 30) / 2 = **20**.
- Tropical 7×7 : max − min sur les 7 pixels autour = 90 − 10 = **80**. C'est le résultat (a) en action : TG ≈ 2r × pente.
- **Le gain vient du rappel** : Sobel coupe des morceaux de contours faibles (sous le seuil) ; le tropical les garde.
- « Plausible, non isolé » : on n'a pas fait l'expérience « pondéré 7×7 vs plat 7×7 » pour prouver que ce sont les poids qui coupent le bruit.

---

## Diapo 18 — Limites et verdict  *(badge « Mesuré »)*

**À l'écran (2 clics) :** un tableau des six limites ; puis « Ce qu'on retient » ; puis le verdict « H1 soutenue », souligné en vert, avec sa réserve.

**Speech :**
> « Il faut être honnête sur les limites. Nos images sont favorables : des formes nettes, c'est le cas idéal pour un max − min. Le pondéré a 5 paramètres contre 2 pour Sobel. Son seuil optimal est au bord de la grille testée. Il utilise la direction de Sobel pour l'amincissement. Notre appariement est simplifié par rapport au standard. Et on n'a fait qu'un seul tirage du jeu de données.
> [clic] Ce qu'on retient : le tropical pondéré bat Sobel d'environ 0,03 de score F, aux deux tolérances, grâce au rappel et aux poids.
> [clic] Verdict : **H1 est soutenue, sur images synthétiques.** Le tropical pondéré réduit l'erreur de façon significative. Sur des images naturelles, l'article de référence n'obtient qu'un résultat mitigé, donc on ne généralise pas.
> Je laisse la parole à Iavonirina pour H2, le coût de calcul. »

**Comprendre chaque limite :**
- **Images favorables** : formes constantes par morceaux, contours nets ; sur photos réelles (textures, ombres), l'avantage peut disparaître.
- **5 paramètres contre 2** : pondéré = σ, seuil, u1, u2, u3 ; Sobel = σ, seuil. Plus de paramètres = plus de facilité à bien s'adapter, donc comparaison un peu en faveur du tropical (mais le test sur images jamais vues limite ce biais).
- **Seuil au bord** : le meilleur seuil trouvé (0,02) est la plus petite valeur essayée ; une grille plus fine aurait pu donner encore mieux au tropical (ça ne nuit donc pas à H1).
- **Direction de Sobel** : la chaîne n'est pas 100 % tropicale.
- **Appariement simplifié** : plusieurs détections peuvent compter pour un même vrai pixel (« plusieurs-pour-un »), alors que le standard BSDS fait un appariement un-pour-un. On a vérifié que les épaisseurs sont comparables (378, 379, 384 pixels détectés pour 388 vrais), donc le tropical ne gagne pas en « épaississant ».
- **Un seul tirage** : graines fixes, pas de répétition avec d'autres jeux d'entraînement.

---

## Questions probables du jury (et réponses courtes)

**« Pourquoi TG vaut 80 et Sobel 40, c'est donc meilleur ? »**
> Non, les échelles sont différentes. Ce qui compte, c'est le seuil réglé et le score F sur le test.

**« Pourquoi ne pas avoir utilisé de vraies images ? »**
> Pour avoir une vérité terrain exacte. C'est la limite principale : l'article de référence, sur BSDS500, trouve un résultat mitigé.

**« Comment avez-vous choisi les poids u ? »**
> Par recherche par motifs sur les 40 images de réglage : on essaie u_i ± pas, on garde ce qui améliore F, sinon on divise le pas par 2. Le score F n'est pas dérivable, donc pas de descente de gradient.

**« Qu'est-ce que le bootstrap ? »**
> On rééchantillonne les 100 images avec remise, 2000 fois, on recalcule la moyenne de ΔF, et on prend les percentiles 2,5 % et 97,5 %.

**« Le tropical est plus sensible au bruit (b), alors pourquoi il gagne ? »**
> Parce que (b) est sans lissage. Avec le flou gaussien et les poids négatifs, le bruit est réduit, et le tropical profite de sa grande fenêtre (a). Le plat, sans poids, perd effectivement son avantage quand le bruit est fort.

**« Pourquoi utiliser la direction de Sobel ? »**
> Le gradient tropical est un nombre, pas un vecteur : il n'a pas de direction. On a pris la même direction pour les deux pour ne comparer que la force du contour.

**« Que signifie τ = 4,3 px ? »**
> C'est la tolérance standard de BSDS500 (0,75 % de la diagonale de l'image). On a aussi testé 2 px, plus strict.

**Fichiers à connaître :** `include/method/tropical.h` (le gradient tropical), `include/method/sobel.h`, `include/utils/edges.h` (amincissement + seuil), `include/utils/metrics.h` (score F), `include/utils/synthetic.h` (images), `h1.cpp` (vérifications, réglage, test, bootstrap), `docs/H1_rapport.md` (rapport complet).
