// Données saisies une seule fois (valeurs exactes de l'article et du projet).
const OFF = -Infinity, T = String.raw;

const P = {
  A: [[10, 10, 90], [10, 10, 90], [10, 10, 90]],
  B: [[10, 30, 50], [30, 50, 70], [50, 70, 90]],
  C: [[10, 10, 10], [10, 90, 10], [10, 10, 10]],
  R: [[10, 90], [10, 90]],
  STAR: [[0, 0, 0], [0, 0, 1], [1, 1, 1]]
};

const SIG = [10, 10, 10, 10, 90, 90, 90], UW = [0, -2, -5, -10], PROF = [5, 20, 40, 25, 8];

const MAT_I = [
  [10, 10, 50, 90, 90],
  [10, 20, 60, 90, 90],
  [10, 20, 70, 90, 90],
  [10, 10, 50, 80, 80],
  [10, 10, 30, 40, 40]
];

const RES = {
  h1: {
    f43: [.948, .974, .982],
    f2: [.925, .938, .958],
    df: [
      { l: 'Plat 3×3 (τ = 4,3)', lo: .016, hi: .040, m: .026, c: '#e08e36' },
      { l: 'Pondéré 7×7 (τ = 4,3)', lo: .022, hi: .047, m: .033, c: '#d9730d' },
      { l: 'Plat 3×3 (τ = 2)', lo: .003, hi: .022, m: .013, c: '#e08e36' },
      { l: 'Pondéré 7×7 (τ = 2)', lo: .021, hi: .046, m: .032, c: '#d9730d' }
    ]
  },
  h2: {
    "-O2": [[.79, .79], [2.50, 2.51], [1.51, 1.65]],
    "-O3": [[1.81, 1.87], [2.14, 2.49], [1.51, 1.70]],
    "-O3 -march=native": [[1.01, 1.02], [.97, .97], [1.63, 1.74]]
  },
  h3: {
    F: [.4508, .4495], P: [.4678, .4690], R: [.5077, .5031],
    d: [-.0013, -.0026, .0001]
  },
  pk: [
    ["Plat 3×3, τ = 4,3", 51, 31, 18],
    ["Plat 3×3, τ = 2", 66, 7, 27],
    ["Pondéré 7×7, τ = 4,3", 55, 22, 23],
    ["Pondéré 7×7, τ = 2", 62, 7, 31]
  ]
};

// Pseudo-code mathématique ($...$ rendu par KaTeX)
const DIL = [
  T`$\delta = -\infty,\quad \varepsilon = +\infty$  // neutres`,
  T`pour $d_y = -r$ à $r$ :`,
  T`  pour $d_x = -r$ à $r$ :`,
  T`    $b = u(|d_x|) + u(|d_y|)$`,
  T`    si $b \le -\infty$ : continuer`,
  T`    $v = I(x + d_x,\, y + d_y)$`,
  T`    $\delta = \max(\delta,\, v + b)$`,
  T`    $\varepsilon = \min(\varepsilon,\, v - b)$`,
  T`$\mathrm{TG}(x, y) = \delta - \varepsilon$`
];

const THIN = [
  T`$a = \theta(x, y) \in [0^\circ, 180^\circ[$`,
  T`si $a \in [22{,}5^\circ ; 67{,}5^\circ[$ : $(d_x, d_y) = (1, 1)$`,
  T`sinon si $[67{,}5^\circ ; 112{,}5^\circ[$ : $(d_x, d_y) = (0, 1)$`,
  T`sinon si $[112{,}5^\circ ; 157{,}5^\circ[$ : $(d_x, d_y) = (-1, 1)$`,
  T`sinon : $(d_x, d_y) = (1, 0)$`,
  T`$m = G(x, y)$`,
  T`si $m \ge G(x+d_x, y+d_y)$ et $m \ge G(x-d_x, y-d_y)$ :`,
  T`  $R(x, y) = m$`
];

const CODE_SOBEL_GEN = [
  T`$v_0 = I(x-1,\, y-1)$`,
  T`$g_x = v_0 \cdot K_x(0,0)$  // 1er terme`,
  T`$g_y = v_0 \cdot K_y(0,0)$  // 1er terme`,
  T`pour $(d_x, d_y) \ne (-1, -1)$ :`,
  T`  $v = I(x + d_x,\, y + d_y)$`,
  T`  $g_x = g_x + v \cdot K_x(d_y+1,\, d_x+1)$`,
  T`  $g_y = g_y + v \cdot K_y(d_y+1,\, d_x+1)$`,
  T`$G_S(x, y) = \sqrt{g_x^2 + g_y^2}$`
];

const CODE_TROP_GEN = [
  T`$v_0 = I(x-1,\, y-1)$`,
  T`$\delta = v_0 + b(0,0)$  // 1er terme`,
  T`$\varepsilon = v_0 - b(0,0)$  // 1er terme`,
  T`pour $(d_x, d_y) \ne (-1, -1)$ :`,
  T`  $v = I(x + d_x,\, y + d_y)$`,
  T`  $\delta = \max(\delta,\, v + b(d_x, d_y))$`,
  T`  $\varepsilon = \min(\varepsilon,\, v - b(d_x, d_y))$`,
  T`$\mathrm{TG}(x, y) = \delta - \varepsilon$`
];

const H2G = [
  ["Sobel 3×3", [18, 12], ["0,62–0,67", "0,40–0,44", "0,24–0,26"]],
  ["Plat 3×3", [17, 9], ["1,02", "0,59–0,63", "0,14–0,15"]],
  ["Pondéré 3×3", [35, 21], ["0,76–0,78", "0,40", "0,09–0,10"]],
  ["Plat 7×7", [97, 25], ["3,49–3,53", "2,72–2,76", "3,47–3,74"]],
  ["Pondéré 7×7", [195, 53], ["1,99–2,01", "2,06–2,08", "1,44–1,45"]]
];

const H2_TIMES_900 = [
  ["Sobel, générique, 3×3", "22,34 ± 0,40", "4,89 ± 0,54", "2,28 ± 0,29"],
  ["Trop. pondéré, générique, 3×3", "17,60 ± 0,31", "8,84 ± 0,51", "2,30 ± 0,33"],
  ["Sobel, directe simplifiée, 3×3", "5,44 ± 0,38", "3,66 ± 0,28", "1,92 ± 0,19"],
  ["Trop. plat, dir. simplifiée, 3×3", "13,58 ± 0,52", "7,83 ± 0,23", "1,87 ± 0,15"],
  ["Sobel, séparable, 3×3", "8,83 ± 1,33", "8,23 ± 1,43", "7,93 ± 1,22"],
  ["Trop. plat, séparable, 3×3", "13,32 ± 1,25", "12,44 ± 1,93", "12,94 ± 1,37"],
  ["Trop. pondéré, directe, 7×7", "86,17 ± 1,05", "92,70 ± 1,41", "63,64 ± 0,92"],
  ["Trop. pondéré, séparable, 7×7", "43,22 ± 1,15", "45,03 ± 1,92", "44,13 ± 1,06"],
  ["Trop. plat, séparable, 7×7", "20,46 ± 1,84", "19,28 ± 1,34", "12,38 ± 1,57"]
];

const PY_512 = [
  T`$\widetilde{K}_x = (-1, 0, 1, -2, 0, 2, -1, 0, 1)$`,
  T`$\widetilde{K}_y = (-1, -2, -1, 0, 0, 0, 1, 2, 1)$`,
  T`$\text{best} = 0$`,
  T`pour $P \in \{0, 1\}^9$ :`,
  T`  $D_x = \langle \widetilde{K}_x, P \rangle,\quad D_y = \langle \widetilde{K}_y, P \rangle$`,
  T`  si $\max(P) > \min(P)$ :`,
  T`    $\rho = \sqrt{D_x^2 + D_y^2} \;/\; \big(8\,(\max(P) - \min(P))\big)$`,
  T`    $\text{best} = \max(\text{best},\, \rho)$  // $= \sqrt{5}/4$`
];
