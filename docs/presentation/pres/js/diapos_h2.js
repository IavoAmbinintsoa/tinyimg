const H2 = 'H2 · Coût de calcul';

const SOB_DX = MAT_I.map(r => r.map((_, x) => (x >= 1 && x <= 3) ? r[x + 1] - r[x - 1] : null));
const SOB_GX = SOB_DX.map((r, y) => r.map((_, x) => (y >= 1 && y <= 3 && x >= 1 && x <= 3) ? (SOB_DX[y - 1][x] + 2 * SOB_DX[y][x] + SOB_DX[y + 1][x]) / 8 : null));
const TR_U = [0, -5];
const TR_J = MAT_I.map(r => r.map((_, x) => (x >= 1 && x <= 3) ? Math.max(r[x - 1] + TR_U[1], r[x] + TR_U[0], r[x + 1] + TR_U[1]) : null));
const TR_D = TR_J.map((r, y) => r.map((_, x) => (y >= 1 && y <= 3 && x >= 1 && x <= 3) ? Math.max(TR_J[y - 1][x] + TR_U[1], TR_J[y][x] + TR_U[0], TR_J[y + 1][x] + TR_U[1]) : null));
{
  let d2 = -Infinity;
  for (let dy = -1; dy <= 1; dy++) for (let dx = -1; dx <= 1; dx++) d2 = Math.max(d2, MAT_I[2 + dy][2 + dx] + TR_U[Math.abs(dx)] + TR_U[Math.abs(dy)]);
  console.assert(d2 === TR_D[2][2], 'séparabilité 5x5');
}

const HD = 'style="background:#efefec;color:#7a1f2b"';
const OUT = (a, b, f, n) => {
  const cur = n - 1, ci = Math.floor(cur / b.length), cj = cur % b.length;
  return `<table class="g"><tr><td ${HD}></td>${b.map((y, j) => `<td class="${n > 0 && j === cj ? 'w2' : ''}" ${HD}>${y}</td>`).join('')}</tr>${a.map((x, i) => `<tr><td class="${n > 0 && i === ci ? 'w2' : ''}" ${HD}>${x}</td>${b.map((y, j) => {
    const k = i * b.length + j;
    return `<td class="${k === cur ? 'w' : ''}" style="background:${k < n ? '#d9e3ef' : '#fff'}">${k < n ? f(x, y) : ''}</td>`;
  }).join('')}</tr>`).join('')}</table>`;
};

SL.push(
// Transition H2
{
  p: H2, t: 'Coût de calcul', tr: 1, k: 'Partie 3 sur 5 · Hypothèse H2', num: '3',
  q: 'Sans aucune multiplication, le gradient tropical est-il moins coûteux à calculer que Sobel ?',
  c: 'Critère : nombre d’opérations, puis <b>temps mesuré en C++</b>, rapport temps tropical / temps Sobel &lt; 1.',
  w: 'Présenté par Iavonirina A. Ramandiamanana',
  note: 'Annoncer H2 : on compte les opérations, puis on chronomètre.',
  h: () => ''
},

// 13. H2 : Pseudo-code mathématique générique (pourquoi k² et k²-1)
{
  p: H2, t: T`Méthodes génériques : pourquoi ${K('k^2')} et ${K('k^2 - 1')} ?`, g: 'Démontré', n: 3,
  note: '« Sans multiplication, donc moins cher ? » L’argument est incomplet. Dans le pseudo-code, le 1er voisin initialise sans addition ni comparaison (1M/0A ou 1A/0C), puis la boucle fait k²−1 tours.',
  h: () => `<p class="sm">« Sans multiplication, donc moins cher ? » · ${K('\\mathrm{A}')} add · ${K('\\mathrm{M}')} mult · ${K('\\mathrm{C}')} comp · ${K('\\mathrm{R}')} racine (pixel intérieur)</p>
  <div class="cols2">
    <div style="display:flex;flex-direction:column;gap:14px">
      ${CODE(CODE_SOBEL_GEN, ST === 0 ? [1, 2] : ST === 1 ? [5, 6] : [1, 2, 5, 6, 7], {
        1: OP('1 M, 0 A', 'm'), 5: ST >= 1 ? OP('+(k²−1) M, A', 'a') : '', 7: ST >= 2 ? OP('+2M + 1A + 1R', 'r') : ''
      }, { cls: i => i <= 2 ? 'hl-b' : i === 7 ? 'hl-g' : 'hl' })}
      <div class="box b"><p class="b">Sobel ${K('3\\times 3')} : ${K('20\\,\\mathrm{M} + 17\\,\\mathrm{A} + 1\\,\\mathrm{R}')}</p></div>
    </div>
    <div style="display:flex;flex-direction:column;gap:14px">
      ${CODE(CODE_TROP_GEN, ST === 0 ? [1, 2] : ST === 1 ? [5, 6] : [1, 2, 5, 6, 7], {
        1: OP('1 A, 0 C', 'a'), 5: ST >= 1 ? OP('+(k²−1) A, C', 'c') : '', 7: ST >= 2 ? OP('+1 A', 'a') : ''
      })}
      <div class="box o"><p class="o">${K('A_T=2k^2+1,\\ C_T=2(k^2-1)')} · ${K('3\\times 3')} : ${K('19\\,\\mathrm{A}+16\\,\\mathrm{C}')} (plat ${K('1\\,\\mathrm{A}+16\\,\\mathrm{C}')}) · ${K('7\\times 7')} : ${K('195')}</p></div>
    </div>
  </div>`
},

// 14. Séparabilité Sobel : matrice (Filtre 1 -> Filtre 2) & bit-shift << 1
{
  p: H2, t: T`Séparabilité Sobel et décalage binaire (${K('\\times 2')})`, g: 'Démontré', n: 7,
  note: 'Sobel se factorise en colonne (1,2,1) fois ligne (-1,0,1) : passe 1 horizontale sur I puis passe 2 verticale sur Dx. Enfin, ×2 devient un décalage binaire << 1.',
  h: () => {
    if (ST <= 1) {
      return `<div class="cols2">
        <div style="display:flex;justify-content:center">${OUT([1, 2, 1], [-1, 0, 1], (a, b) => a * b, ST === 0 ? 4 : 9)}</div>
        <div style="display:flex;flex-direction:column;gap:22px">
          <div class="eq">${K(T`K(i,j)=\varphi(i)\psi(j)\ \Rightarrow\ k^2\to 2k`)}</div>
          <p class="b" style="font-size:40px">${K('4\\,\\mathrm{M} + 7\\,\\mathrm{A} + 1\\,\\mathrm{R}')}</p>
        </div>
      </div>`;
    }
    if (ST <= 5) {
      const p1 = ST <= 3, p2 = ST >= 4;
      const cur1 = ST === 2 ? [1, 1] : ST === 3 ? [2, 2] : null;
      const cur2 = ST === 4 ? [2, 2] : null;
      const dxVis = SOB_DX.map((r, y) => r.map((v, x) => ST >= 4 || (ST === 2 && y === 1 && x === 1) || (ST === 3 && y <= 2) ? v : null));
      const gxVis = SOB_GX.map((r, y) => r.map((v, x) => (ST === 4 && y === 2 && x === 2) || ST >= 5 ? v : null));
      return `<div style="display:flex;align-items:center;justify-content:space-between;gap:14px;width:100%">
        <div style="text-align:center"><p class="sm" style="margin-bottom:8px">Image ${K('I')}</p>${MAT(MAT_I, (y, x) => cur1 && y === cur1[0] && Math.abs(x - cur1[1]) <= 1 ? 'wb' : '')}</div>
        <div class="bx ${p1 ? 'b' : ''}" style="font-size:21px">Filtre 1 : ${K('d')}<br>${K('(-1,0,1)')} →</div>
        <div style="text-align:center"><p class="sm" style="margin-bottom:8px">Tampon ${K('D_x')}</p>${MAT(dxVis, (y, x) => cur1 && y === cur1[0] && x === cur1[1] ? 'cur' : cur2 && x === cur2[1] && Math.abs(y - cur2[0]) <= 1 ? 'wb' : dxVis[y][x] !== null ? 'done' : '')}</div>
        <div class="bx ${p2 ? 'b' : ''}" style="font-size:21px">Filtre 2 : ${K('\\ell')}<br>${K('(1,2,1)^\\top')} →</div>
        <div style="text-align:center"><p class="sm" style="margin-bottom:8px">${K('g_x\\ (\\div 8)')}</p>${MAT(gxVis, (y, x) => (cur2 && y === 2 && x === 2) || (ST >= 5 && y === 2 && x === 2) ? 'cur' : gxVis[y][x] !== null ? 'done' : '')}</div>
      </div>
      <div class="box b" style="text-align:center">${cur1 ? `Passe 1 ${K(`(${cur1[0]},${cur1[1]})`)} : ${K(`${MAT_I[cur1[0]][cur1[1] + 1]} - ${MAT_I[cur1[0]][cur1[1] - 1]} = ${SOB_DX[cur1[0]][cur1[1]]}`)}` : cur2 ? `Passe 2 ${K('(2,2)')} : ${K(`(${SOB_DX[1][2]} + 2\\cdot ${SOB_DX[2][2]} + ${SOB_DX[3][2]}) / 8 = 35`)}` : `Résultat 2D exact (${K('35')}) en 2 passes 1D`}</div>`;
    }
    return `<div class="box b" style="padding:32px 38px">
      <p style="margin-bottom:16px">Optimisation ${K('\\times 2')} : décalage binaire ${K('x \\ll 1')} (ou ${K('x + x')})</p>
      ${BITSHIFT(80, ST >= 7)}
      ${S(7, `<p class="b" style="margin-top:20px;font-size:34px">${K('4\\,\\mathrm{M} + 7\\,\\mathrm{A} + 1\\,\\mathrm{R} \\;\\to\\; 2\\,\\mathrm{M} + 9\\,\\mathrm{A} + 1\\,\\mathrm{R}')} <span class="sm">(seuls restent les 2 carrés)</span></p>`)}
    </div>`;
  }
},

// 15. Séparabilité tropicale (animation 2 passes + 195 -> 53)
{
  p: H2, t: T`Séparabilité tropicale : 4 passes ${K('1\\mathrm{D}')}`, g: 'Démontré', n: 5,
  note: 'Dans max-plus, b = p+q sort q du max intérieur : 49 candidats deviennent 7+7 par passe. Quatre passes réduisent le 7×7 de 195 à 53 opérations.',
  h: () => {
    const p1 = ST >= 1 && ST <= 2, p2 = ST >= 3 && ST <= 4;
    const cur1 = ST === 1 ? [1, 2] : ST === 2 ? [2, 2] : null;
    const cur2 = ST === 3 ? [2, 2] : null;
    const jVis = TR_J.map((r, y) => r.map((v, x) => ST >= 3 || (ST === 1 && y === 1 && x === 2) || (ST === 2 && y <= 2) ? v : null));
    const dVis = TR_D.map((r, y) => r.map((v, x) => (ST === 3 && y === 2 && x === 2) || ST >= 4 ? v : null));
    return `<div style="display:flex;align-items:center;justify-content:space-between;gap:14px;width:100%">
      <div style="text-align:center"><p class="sm" style="margin-bottom:8px">Image ${K('I')}</p>${MAT(MAT_I, (y, x) => cur1 && y === cur1[0] && Math.abs(x - cur1[1]) <= 1 ? 'w' : '')}</div>
      <div class="bx ${p1 ? 'o' : ''}" style="font-size:21px">Passe 1 : ${K('\\delta_p^{(x)}')}<br>(${K('k')} cand.) →</div>
      <div style="text-align:center"><p class="sm" style="margin-bottom:8px">Tampon ${K('J')}</p>${MAT(jVis, (y, x) => cur1 && y === cur1[0] && x === cur1[1] ? 'cur' : cur2 && x === cur2[1] && Math.abs(y - cur2[0]) <= 1 ? 'w' : jVis[y][x] !== null ? 'done-o' : '')}</div>
      <div class="bx ${p2 ? 'o' : ''}" style="font-size:21px">Passe 2 : ${K('\\delta_q^{(y)}')}<br>(${K('k')} cand.) →</div>
      <div style="text-align:center"><p class="sm" style="margin-bottom:8px">Dilatation ${K('D')}</p>${MAT(dVis, (y, x) => (cur2 && y === 2 && x === 2) || (ST >= 4 && y === 2 && x === 2) ? 'cur' : dVis[y][x] !== null ? 'done-o' : '')}</div>
    </div>
    <div class="box o">
      <p>${K(T`b=p(y_1)+q(y_2)\ \Rightarrow\ \delta_b=\delta_q^{(y)}\circ\delta_p^{(x)}`)} · 4 passes : ${K('7\\times 7 : 195 \\to 53\\text{ op.}')} (${K('49 \\to 7+7')} cand.)</p>
      ${S(5, `<p class="sm" style="margin-top:8px">Conditions : support produit ${K('\\mathcal{W}_x\\times\\mathcal{W}_y')}, ${K('b')} et ${K('c')} séparables, bords cohérents.</p>`)}
    </div>`;
  }
},

// 16. Décomptes et erreurs d'arrondi
{
  p: H2, t: 'Comparaison théorique et arrondis', g: 'Démontré', n: 3,
  note: 'Les deux familles ont la même complexité Θ(Nk). En IEEE-754, max et min n’arrondissent pas : le tropical plat n’a qu’un arrondi, Sobel en a 5 ou 3 plus 4 pour la norme (bornes non mesurées).',
  h: () => `<div class="cols2">
    <div style="display:flex;flex-direction:column;gap:14px">
      <p>${K(T`\Theta(Nk^2) \;\longrightarrow\; \Theta(Nk)`)} pour les deux</p>
      ${BARS([9, 12, 21, 53], { W: 720, H: 250, max: 60, c: ['#e8a27c', '#1d4e89', '#c2410c', '#7c2d12'], l: ['Plat 3×3', 'Sobel sép.', 'Pond. 3×3', 'Pond. 7×7'], an: ST === 0 })}
      <p class="sm">Le décompte ne désigne pas de vainqueur.</p>
    </div>
    <div class="box" style="display:flex;flex-direction:column;gap:22px;padding:30px">
      <p>${K(T`|\delta|\le 2^{-53}`)} · ${K('\\max')} et ${K('\\min')} n’arrondissent pas</p>
      ${S(1, `<p class="o">Tropical : ${OP('+1 arrondi', 'a')} (plat) · ${K('2')} ou ${K('3')} (pondéré)</p>`)}
      ${S(2, `<p class="b">Sobel : ${OP('5 ou 3', 'm')} / comp. + ${OP('+4 norme', 'r')}</p>`)}
      ${S(3, '<p class="sm">Bornes théoriques, non mesurées.</p>')}
    </div>
  </div>`
},

// 17. Mesures temps réel
{
  p: H2, t: 'Mesures C++ : temps tropical / Sobel', g: 'Mesuré', n: 2,
  note: 'Mesures sur i5-6300HQ avec g++ 15.3 (5 chauffes, 60 mesures, cœur fixé). Un rapport sous 1 favorise le tropical : dès qu’on change de compilation, le classement s’inverse.',
  h: () => {
    const k = ['-O2', '-O3', '-O3 -march=native'][ST], v = RES.h2[k], n = ['Générique pondéré', 'Direct plat', 'Séparable plat'];
    return `<p class="sm">i5-6300HQ · L3 6 Mo · g++ 15.3 · 3 images · 60 mesures (médiane ± MAD)</p>
    <p style="font-size:38px">Compilation : <b class="o">${k}</b> <span class="sm">(clic : flag suivant)</span></p>
    ${INT(v.map((r, i) => ({ l: n[i], lo: r[0], hi: r[1], m: (r[0] + r[1]) / 2, c: r[1] < 1 ? '#2e6b4f' : '#c2410c' })), { W: 1550, L: 360, min: .5, max: 2.8, ref: 1, d: 2, ticks: [.5, 1, 1.5, 2, 2.5], an: true })}
    <p class="sm">Sous 1 : tropical plus rapide · le classement change avec la compilation.</p>`;
  }
},

// 18. Théorie vs temps et verdict H2
{
  p: H2, t: 'Théorie vs temps et verdict', g: 'Mesuré', n: 2,
  note: 'À 3×3, la séparabilité ralentit au lieu d’accélérer ; à 7×7, elle donne la moitié du gain prévu. Le pondéré 7×7 demande 8 à 23 fois Sobel direct 3×3. H2 n’est pas confirmée.',
  h: () => `<div class="cols2">
    <div style="display:flex;flex-direction:column;gap:24px">
      <table class="t">
        <tr><th>Fenêtre</th><th>Prévu</th><th>Mesuré</th></tr>
        <tr><td>${K('3\\times 3')}</td><td>${K('1{,}5\\text{ \\`a }1{,}9')}</td><td class="r"><b>${K('0{,}09\\text{ \\`a }1{,}02')}</b></td></tr>
        <tr><td>${K('7\\times 7')} pondéré</td><td>${K('3{,}7')}</td><td class="o"><b>${K('1{,}4\\text{ \\`a }2{,}1')}</b></td></tr>
      </table>
      ${S(1, `<div class="box"><p class="sm">${TAG('Hypothèse')} vectorisation, mémoire (8,6 Mo &gt; 6 Mo L3, non mesuré)</p></div>`)}
    </div>
    <div>
      ${S(2, VERDICT('H2 non confirmée', 'no', `Pondéré ${K('7\\times 7')} : <b>8 à 23 fois</b> le temps de Sobel direct ${K('3\\times 3')}`))}
    </div>
  </div>`
}
);
