# H3 - Impact de l'operateur de contours sur l'apprentissage

> **Question.** Un modele entraine sur les contours tropicaux converge-t-il
> plus vite et avec une meilleure precision qu'un modele entraine sur les
> contours de Sobel ?

## Note sur le PDF

Le seul PDF du depot, `docs/cs180_disc2_solutions.pdf`, est un corrige CS180
sur le stenope et le RGB. Il ne contient aucun resultat H3, ni aucun chiffre
sur Sobel, l'algebre tropicale, les contours ou la regression logistique.
**Il n'y a donc pas de resultat H3 anterieur a reverifier** : les chiffres
ci-dessous sont des mesures nouvelles, produites avec les donnees
BSDS500 et NYU Depth V2 presentes sur le disque.

## Protocole

- Entrainement : BSDS500 `train` (200 images), validation : `val` (100 images),
  test final : `test` (200 images). NYU Depth V2 sert de transfert hors distribution.
- Positifs : pixels marques par au moins 3 des 6 annotateurs. Negatifs : pixels
  a plus de 3 px de toute annotation. 400 positifs et 400 negatifs par image.
- 21 caracteristiques par pixel : gradient a 3 echelles, moyenne/max/ecart-type
  sur des fenetres 3x3 et 7x7, plus des statistiques de gris. Les deux modeles
  ont exactement les memes caracteristiques, sauf l'operateur de gradient.
- Regression logistique L2, Adam full-batch, lr = 0,02, 400 epoques, memes
  hyperparametres pour les deux operateurs (aucun arret precoce).
- Seuil calibre sur 25 images de validation en maximisant F_tau, puis fige
  pour le test. Test : F_tau avec tau = 4,3 px et marge de 16 px (protocole H1).
- Trois graines d'echantillonnage (12 345, 777, 2024) pour la robustesse.

## 1. Precision finale (200 images de test)

| Operateur | Seuil | Precision | Rappel | F_tau | Temps (s) |
|---|---:|---:|---:|---:|---:|
| Sobel | 0,58 | 0,6392 | 0,7317 | **0,6588** | 13,9 |
| Tropical | 0,61 | 0,6526 | 0,7230 | **0,6623** | 27,1 |

**Delta F (tropical - Sobel) = 0,0035** [IC 95 % bootstrap : 0,0013 ; 0,0058]. Images ou tropical gagne : 128 / 200 (egalites : 0).

Verdict precision : **tropical est significativement plus precis**.

## 2. Courbe d'apprentissage

F_tau de test (sous-ensemble de test) en fonction du nombre d'images
d'entrainement, graine 12345.

| Images | Sobel | Tropical | Delta |
|---:|---:|---:|---:|
| 1 | 0,6250 | 0,6167 | -0,0083 |
| 2 | 0,6593 | 0,6672 | +0,0079 |
| 5 | 0,6265 | 0,6235 | -0,0030 |
| 10 | 0,6284 | 0,6315 | +0,0031 |
| 25 | 0,6305 | 0,6345 | +0,0040 |
| 50 | 0,6304 | 0,6274 | -0,0030 |
| 100 | 0,6375 | 0,6428 | +0,0053 |
| 200 | 0,6404 | 0,6439 | +0,0035 |

Sur les petites tailles (<= 10 images), Delta F moyen = -0,0001.

Courbe : `learning_curve.svg`.

## 3. Vitesse de convergence

Premiere epoque ou la perte de validation atteint la cible (modele plein,
graine 12345). 0 = cible non atteinte.

| Operateur | <= 0,50 | <= 0,47 | <= 0,45 | <= 0,44 | Perte val min |
|---|---:|---:|---:|---:|---:|
| Sobel | 5 | 5 | 25 | 45 | 0,42420 |
| Tropical | 5 | 10 | 75 | 180 | 0,43298 |

Verdict convergence : **Sobel converge plus vite** (0 criteres gagnes par tropical, 4 par Sobel, 1 a egalite, sur 5).

Epoque ou 95 % de la baisse de perte est realisee : Sobel = 110, Tropical = 155.

Courbe : `convergence.svg`.

## 4. Robustesse multi-graines

Modele plein, 100 images de test, trois tirages d'echantillons.

| Operateur | F_tau moyen | Ecart-type | Graines |
|---|---:|---:|---:|
| Sobel | 0,6514 | 0,0006 | 3 |
| Tropical | 0,6549 | 0,0014 | 3 |

| Graine | Sobel | Tropical | Delta |
|---|---:|---:|---:|
| 12345 | 0,6521 | 0,6566 | +0,0045 |
| 2024 | 0,6512 | 0,6542 | +0,0030 |
| 777 | 0,6510 | 0,6540 | +0,0030 |

Delta F moyen sur les graines = 0,0035 +/- 0,0009 (n = 3).

## 5. Cout

| Operateur | Etape | Images | Secondes | s / image |
|---|---|---:|---:|---:|
| Sobel | train_pool | 200 | 11,5 | 0,0576 |
| Sobel | val_pool | 100 | 5,5 | 0,0547 |
| Tropical | train_pool | 200 | 19,8 | 0,0990 |
| Tropical | val_pool | 100 | 10,4 | 0,1036 |

Temps d'entrainement du modele plein : Sobel = 6,3 s, Tropical = 5,3 s.

## 6. Transfert hors distribution (NYU Depth V2)

| Operateur | Images | Seuil | Precision | Rappel | F_tau |
|---|---:|---:|---:|---:|---:|
| Sobel | 50 | 0,58 | 0,5383 | 0,6404 | 0,5706 |
| Tropical | 50 | 0,61 | 0,5577 | 0,6395 | 0,5811 |

Les frontieres NYU sont deduites des labels de segmentation, pas
d'annotations humaines : ces scores sont indicatifs.

## 7. Reponse a H3

**Precision : oui, mais l'effet est petit.** Le tropical obtient 0,0035 de F_tau en plus (IC 95 % : 0,0013 ; 0,0058), soit 0,53 % relatif, et gagne sur 128 des 200 images.

**Convergence : non.** Sobel converge plus vite. La perte de
validation du tropical met plus d'epoques a descendre : 155 contre 110 pour 95 % de la baisse. Le jalon F1 (95 % du meilleur F1 pixel)
est atteint a l'epoque 1 (Sobel) et 1 (tropical) : il ne discrimine pas.

**Compromis.** Ce gain de precision s'accompagne d'un surcout
d'extraction : le tropical est 1,72 fois plus lent par image.

## 8. Interpretation

- **Precision.** tropical est significativement plus precis : Delta F = 0,0035 [0,0013 ; 0,0058].
- **Convergence.** Sobel converge plus vite sur les cibles de perte de
  validation. Les deux modeles atteignent leur perte minimale apres un
  regime transitoire domine par la meme optimisation Adam.
- **Efficacite en donnees.** Delta F moyen sur les petites tailles = -0,0001 ; la courbe d'apprentissage montre si l'un des deux
  operateurs atteint son plateau avec moins d'images.
- **Cout.** Extraction par image : Sobel = 0,0576 s, Tropical = 0,0990 s, soit un facteur 1,72. Le gain de precision du tropical s'accompagne de ce surcout.
- **Piste mecanistique.** La fenetre tropicale 7x7 agrege une variation
  cumulee sur une zone plus large que Sobel 3x3 ; elle peut mieux capter les
  frontieres floues mais diluer la localisation fine. Comme le modele recoit
  deja des moyennes/max 3x3 et 7x7, une partie de cet avantage de contexte
  est accessible aux deux operateurs. Cette explication reste une hypothese :
  l'experience ne separe pas taille de fenetre et non-linearite tropicale.

## 9. Limites

- Un seul modele lineaire (regression logistique). Les conclusions ne
  s'etendent pas directement a un CNN.
- La fenetre tropicale 7x7 et la fenetre Sobel 3x3 ne sont pas appariees :
  le confondant taille de fenetre n'est pas isole.
- Les annotations BSDS500 sont humaines et incompletes ; le seuil de
  consensus (>= 3 votes) est un choix de protocole.
- NYU n'a pas de verite terrain humaine : c'est un test indicatif.
- Les courbes d'apprentissage utilisent 50 images de test ; le resultat
  final en utilise 200.

## 10. Reproduire

```bash
cd h3 && cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
./build/h3_experiment --bsr-root data/BSR/BSDS500/data \
  --nyu /mnt/disk/Download/nyu_depth_v2_labeled.mat --out results/full \
  --train-sizes 1,2,5,10,25,50,100,200 --max-epochs 400 --eval-every 5 \
  --lr 0.02 --threshold-images 25 --test-curve-limit 50 --test-final-limit 0 \
  --seed-test-limit 100 --nyu-limit 50 --seeds 12345,777,2024
./build/h3_report results/full
./build/h3_plot results/full
cp results/full/RAPPORT_H3.md RAPPORT_H3.md
```
