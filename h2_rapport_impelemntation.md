# Rapport d'implémentation H2 — Sobel vs Gradient Tropical

Les 5 corrections demandées ont été appliquées, l'équivalence vérifiée (`TOUT EST OK` dans `tests/separable_test.cpp`), et les trois compilations (`-O2`, `-O3`, `-O3 -march=native`) ont été relancées (60 exécutions, `taskset -c 0`, tampons préalloués).

---

## Corrections appliquées et décompte lu dans le code

1. **`std::sqrt(gx*gx + gy*gy)`** remplace `std::hypot` dans `Sobel::magnitudeDirectInto` (`include/method/sobel.h`) et `SobelSep::magnitudeInto` (`include/method/separable.h`).
2. **Initialisation au 1er candidat** (plus de `±1e18`) dans `passe1DInto`, `gradientGeneric3x3Into`, `gradientDirectInto` (et déjà présente dans `plat1DInto`, `gradientPlatDirectInto`) dans `include/method/separable.h`. `Sobel::magnitudeGenericInto` (`include/method/sobel.h`) initialise aussi `gx`, `gy` sur le 1er voisin.
3. **Précalcul des poids `b[dy][dx]` hors boucle pixel** dans `TropicalSep::gradientDirectInto` (`include/method/separable.h`).
4. **Sobel directe simplifiée** : `Sobel::magnitudeDirectInto` écrit directement les 6 termes non nuls de `gx` et de `gy` à la main (zéros et `±1` supprimés).
5. **Vectorisation (`-O3 -march=native`)** : `Sobel::magnitudeDirectInto`, `Sobel::magnitudeGenericInto`, `SobelSep::magnitudeInto` (les 3 passes), `TropicalSep::gradientGeneric3x3Into`, `TropicalSep::gradientDirectInto`, `TropicalSep::gradientPlatDirectInto` et `plat1DInto` sont désormais toutes vectorisées (16 B et 32 B AVX2).

| Variante (étiquette) | Décompte attendu | Décompte lu dans le code |
|---|---|---|
| `Sobel::magnitudeGeneric` (générique 3×3) | `20M+17A+1R = 38` | **`20M+17A+1R = 38`** (2M init + 8×(2M+2A) + 2M+1A+1R) |
| `TropicalSep::gradientGeneric3x3` pondéré 3×3 (générique) | `19A+16C = 35` | **`19A+16C = 35`** (2A init + 8×(2A+2C) + 1A) |
| `TropicalSep::gradientGeneric3x3` plat 3×3 (générique) | `19A+16C = 35` | **`19A+16C = 35`** (2A init + 8×(2A+2C) + 1A) |
| `Sobel::magnitudeDirect` (directe simplifiée 3×3) | — | **`6M+11A+1R (+1 div /8)`** (2×(2M+5A) + 2M+1A+1R + `/8.0`) |
| `TropicalSep::gradientPlatDirect` 3×3 (directe simplifiée) | `1A+16C = 17` | **`1A+16C = 17`** (8 max + 8 min + 1 sub) |
| `TropicalSep::gradientDirect` plat 3×3 (existant, générique) | `19A+16C = 35` | **`19A+16C = 35`** (2A init + 8×(2A+2C) + 1A) |
| `SobelSep::magnitude` (optimisé 3×3) | `4M+7A+1R = 12` | **`4M+7A+1R (+1 div /8)`** (1A + 1A + 2×(1M+2A) + 2M+1A+1R + `/8.0`) |
| `TropicalSep::gradient` pondéré 3×3 (optimisé) | `13A+8C = 21` | **`13A+8C = 21`** (4×(1A init + 2×(1A+1C)) + 1A) |
| `TropicalSep::gradientPlat` 3×3 (optimisé) | `1A+8C = 9` | **`1A+8C = 9`** (4×2C + 1A) |
| `TropicalSep::gradientDirect` pondéré 7×7 (existant, générique) | `99A+96C = 195` | **`99A+96C = 195`** (2A init + 48×(2A+2C) + 1A) |
| `TropicalSep::gradient` pondéré 7×7 (optimisé) | `29A+24C = 53` | **`29A+24C = 53`** (4×(1A init + 6×(1A+1C)) + 1A) |
| `TropicalSep::gradientPlatDirect` 7×7 (directe simplifiée) | `1A+96C = 97` | **`1A+96C = 97`** (48 max + 48 min + 1 sub) |
| `TropicalSep::gradientPlat` 7×7 (optimisé) | `1A+24C = 25` | **`1A+24C = 25`** (4×6C + 1A) |

---

## Résultats (médiane ± MAD en ms, 60 exécutions, `taskset -c 0`)

### Compilation `-O2`
| Variante | `input_1.ppm` (450×371) | `input2.ppm` (900×1200) | `input3.ppm` (834×1200) |
|---|---:|---:|---:|
| `Sobel::magnitudeGeneric` | 3.490 ± 0.151 | 22.337 ± 0.403 | 20.665 ± 0.483 |
| `TropicalSep::gradientGeneric3x3` pondéré | 2.689 ± 0.098 | 17.604 ± 0.310 | 16.388 ± 0.293 |
| `TropicalSep::gradientGeneric3x3` plat | 2.702 ± 0.101 | 17.782 ± 0.401 | 16.414 ± 0.339 |
| `Sobel::magnitudeDirect` | 0.832 ± 0.028 | 5.435 ± 0.380 | 5.098 ± 0.374 |
| `TropicalSep::gradientPlatDirect` 3×3 | 2.140 ± 0.092 | 13.578 ± 0.521 | 12.783 ± 0.486 |
| `TropicalSep::gradientDirect` plat 3×3 | 2.528 ± 0.063 | 16.136 ± 0.587 | 15.309 ± 0.489 |
| `SobelSep::magnitude` | 1.016 ± 0.229 | 8.825 ± 1.327 | 7.640 ± 0.975 |
| `TropicalSep::gradient` pondéré 3×3 | 3.395 ± 0.403 | 23.244 ± 1.172 | 21.047 ± 1.507 |
| `TropicalSep::gradientPlat` 3×3 | 1.370 ± 0.412 | 13.315 ± 1.248 | 12.589 ± 1.648 |
| `TropicalSep::gradientDirect` pondéré 7×7 | 12.909 ± 0.472 | 86.174 ± 1.051 | 80.545 ± 1.166 |
| `TropicalSep::gradient` pondéré 7×7 | 6.457 ± 0.382 | 43.223 ± 1.148 | 40.022 ± 1.254 |
| `TropicalSep::gradientPlatDirect` 7×7 | 10.843 ± 0.415 | 71.413 ± 1.234 | 66.989 ± 0.779 |
| `TropicalSep::gradientPlat` 7×7 | 2.822 ± 0.259 | 20.459 ± 1.837 | 18.977 ± 1.522 |

### Compilation `-O3`
| Variante | `input_1.ppm` (450×371) | `input2.ppm` (900×1200) | `input3.ppm` (834×1200) |
|---|---:|---:|---:|
| `Sobel::magnitudeGeneric` | 0.658 ± 0.079 | 4.890 ± 0.540 | 4.450 ± 0.526 |
| `TropicalSep::gradientGeneric3x3` pondéré | 1.315 ± 0.104 | 8.842 ± 0.511 | 8.328 ± 0.596 |
| `TropicalSep::gradientGeneric3x3` plat | 1.401 ± 0.180 | 8.883 ± 0.421 | 8.295 ± 0.450 |
| `Sobel::magnitudeDirect` | 0.364 ± 0.008 | 3.656 ± 0.275 | 2.891 ± 0.347 |
| `TropicalSep::gradientPlatDirect` 3×3 | 1.105 ± 0.068 | 7.826 ± 0.231 | 7.193 ± 0.349 |
| `TropicalSep::gradientDirect` plat 3×3 | 2.226 ± 0.092 | 15.747 ± 0.633 | 14.688 ± 0.566 |
| `SobelSep::magnitude` | 0.526 ± 0.068 | 8.226 ± 1.425 | 7.218 ± 0.839 |
| `TropicalSep::gradient` pondéré 3×3 | 2.724 ± 0.150 | 22.199 ± 1.882 | 21.012 ± 1.524 |
| `TropicalSep::gradientPlat` 3×3 | 0.848 ± 0.074 | 12.441 ± 1.929 | 12.237 ± 1.489 |
| `TropicalSep::gradientDirect` pondéré 7×7 | 13.892 ± 0.335 | 92.695 ± 1.412 | 86.083 ± 1.216 |
| `TropicalSep::gradient` pondéré 7×7 | 6.939 ± 0.609 | 45.028 ± 1.922 | 41.481 ± 1.313 |
| `TropicalSep::gradientPlatDirect` 7×7 | 7.660 ± 0.354 | 52.423 ± 0.875 | 48.755 ± 0.652 |
| `TropicalSep::gradientPlat` 7×7 | 2.634 ± 0.413 | 19.278 ± 1.341 | 17.669 ± 0.973 |

### Compilation `-O3 -march=native`
| Variante | `input_1.ppm` (450×371) | `input2.ppm` (900×1200) | `input3.ppm` (834×1200) |
|---|---:|---:|---:|
| `Sobel::magnitudeGeneric` | 0.280 ± 0.049 | 2.275 ± 0.288 | 1.830 ± 0.110 |
| `TropicalSep::gradientGeneric3x3` pondéré | 0.305 ± 0.050 | 2.296 ± 0.331 | 1.861 ± 0.080 |
| `TropicalSep::gradientGeneric3x3` plat | 0.281 ± 0.026 | 2.447 ± 0.448 | 1.997 ± 0.181 |
| `Sobel::magnitudeDirect` | 0.230 ± 0.056 | 1.920 ± 0.193 | 1.760 ± 0.270 |
| `TropicalSep::gradientPlatDirect` 3×3 | 0.243 ± 0.070 | 1.866 ± 0.151 | 1.706 ± 0.245 |
| `TropicalSep::gradientDirect` plat 3×3 | 2.121 ± 0.216 | 13.305 ± 0.541 | 12.500 ± 0.317 |
| `SobelSep::magnitude` | 0.410 ± 0.049 | 7.934 ± 1.221 | 6.707 ± 1.365 |
| `TropicalSep::gradient` pondéré 3×3 | 2.721 ± 0.084 | 22.691 ± 1.548 | 20.999 ± 1.547 |
| `TropicalSep::gradientPlat` 3×3 | 0.624 ± 0.075 | 12.940 ± 1.365 | 11.671 ± 1.980 |
| `TropicalSep::gradientDirect` pondéré 7×7 | 10.366 ± 0.367 | 63.641 ± 0.922 | 59.297 ± 1.001 |
| `TropicalSep::gradient` pondéré 7×7 | 6.748 ± 0.574 | 44.132 ± 1.058 | 40.991 ± 1.313 |
| `TropicalSep::gradientPlatDirect` 7×7 | 7.260 ± 0.330 | 46.330 ± 0.596 | 42.635 ± 0.787 |
| `TropicalSep::gradientPlat` 7×7 | 1.214 ± 0.279 | 12.375 ± 1.568 | 12.280 ± 1.792 |

