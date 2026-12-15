const H2 = 'H2 · Coût de calcul';

// Matrices 5x5 pour les animations de séparabilité (passes 1 et 2 sur colonne x=2, lignes y=1..3)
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

// Bande SVG propre sous les matrices : montre le produit vecteur × fenêtre avec flèches sans jamais gêner les tableaux
const VEC_ARROW_BAND = (vals, weights, opSym, combineLabel, result, color) => {
  const W = 940, H = 148, xs = [130, 310, 490];
  return `<svg class="an" width="${W}" height="${H}" viewBox="0 0 ${W} ${H}" font-family="LMS,Helvetica Neue,Arial,sans-serif" style="display:block;margin:0 auto">
    <defs><marker id="arr-${color.slice(1)}" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="7" markerHeight="7" orient="auto"><path d="M0,1 L9,5 L0,9 z" fill="${color}"/></marker></defs>
    ${vals.map((v, i) => `
      <rect x="${xs[i] - 78}" y="8" width="156" height="44" fill="#f4f4f2" stroke="${color}" stroke-width="2"/>
      <text x="${xs[i]}" y="37" text-anchor="middle" font-size="22" font-weight="700" fill="#161616">${v} ${opSym} (${weights[i]})</text>
      <line x1="${xs[i]}" y1="54" x2="590" y2="104" stroke="${color}" stroke-width="2.5" marker-end="url(#arr-${color.slice(1)})" class="ln-d" style="--len:600;animation-delay:${i * .12}s"/>
    `).join('')}
    <rect x="570" y="76" width="350" height="58" fill="${color === '#1d4e89' ? '#eaf0f7' : '#fbece3'}" stroke="${color}" stroke-width="2.5"/>
    <text x="745" y="113" text-anchor="middle" font-size="23" font-weight="700" fill="${color}">${combineLabel} = ${result}</text>
  </svg>`;
};

// Produit extérieur l * d avec flèches propres à gauche/haut (sans gêner la matrice)
const OUTER_WITH_ARROWS = (l, d, n) => {
  const HD = 'style="background:#efefec;color:#a16207"';
  const cur = n - 1, ci = Math.floor(cur / 3), cj = cur % 3;
  const matHtml = `<table class="g"><tr><td ${HD}>${K('\\ell \\backslash d')}</td>${d.map((y, j) => `<td class="${n > 0 && j === cj ? 'w2' : ''}" ${HD}>${y}</td>`).join('')}</tr>${l.map((x, i) => `<tr><td class="${n > 0 && i === ci ? 'w2' : ''}" ${HD}>${x}</td>${d.map((y, j) => {
    const k = i * 3 + j;
    return `<td class="${k === cur ? 'w' : ''}" style="background:${k < n ? '#d9e3ef' : '#fff'}">${k < n ? x * y : ''}</td>`;
  }).join('')}</tr>`).join('')}</table>`;
  const arrowBox = n > 0 ? `<div class="box b" style="margin-top:14px;text-align:center">
    <svg width="420" height="62" viewBox="0 0 420 62" font-family="LMS,Helvetica Neue,Arial,sans-serif" style="display:block;margin:0 auto">
      <defs><marker id="arr-o" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="6" markerHeight="6" orient="auto"><path d="M0,1 L9,5 L0,9 z" fill="#1d4e89"/></marker></defs>
      <rect x="8" y="10" width="90" height="40" fill="#fff" stroke="#a16207" stroke-width="2"/>
      <text x="53" y="37" text-anchor="middle" font-size="22" font-weight="700" fill="#a16207">ℓ = ${l[ci]}</text>
      <rect x="130" y="10" width="90" height="40" fill="#fff" stroke="#a16207" stroke-width="2"/>
      <text x="175" y="37" text-anchor="middle" font-size="22" font-weight="700" fill="#a16207">d = ${d[cj]}</text>
      <line x1="226" y1="30" x2="292" y2="30" stroke="#1d4e89" stroke-width="3" marker-end="url(#arr-o)"/>
      <rect x="300" y="10" width="110" height="40" fill="#d9e3ef" stroke="#1d4e89" stroke-width="2"/>
      <text x="355" y="37" text-anchor="middle" font-size="23" font-weight="700" fill="#1d4e89">${l[ci] * d[cj]}</text>
    </svg>
  </div>` : '';
  return `<div style="display:flex;flex-direction:column;align-items:center">${matHtml}${arrowBox}</div>`;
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

// 13. Convolution 2D : une seule page avec animation complète (produit terme à terme -> somme -> H)
{
  p: H2, t: 'Convolution 2D : principe', g: 'Démontré', n: 3,
  note: 'En une seule vue : on multiplie d’abord la fenêtre I membre à membre par le noyau K (k² produits), puis on somme les k² produits (k²−1 additions) pour écrire le pixel résultat dans H.',
  h: () => {
    const win = [[10, 10, 90], [10, 10, 90], [10, 10, 90]];
    const ker = [[-1, 0, 1], [-2, 0, 2], [-1, 0, 1]];
    const prod = win.map((r, i) => r.map((v, j) => v * ker[i][j]));
    const hMat = [[null, null, null], [null, ST >= 3 ? 40 : null, null], [null, null, null]];
    return `<div style="display:flex;align-items:center;justify-content:space-between;gap:10px;width:100%">
      <div style="text-align:center"><p class="sm" style="margin-bottom:8px">Fenêtre ${K('I')}</p>${MAT(win, (i, j) => ST === 1 ? 'wb' : '', 'mg')}</div>
      <div style="font-size:42px;color:#1d4e89;font-weight:700">${K('\\odot')}</div>
      <div style="text-align:center"><p class="sm" style="margin-bottom:8px">Noyau ${K('\\widetilde{K}_x')}</p>${MAT(ker, () => ST === 1 ? 'w2' : '', 'mg')}</div>
      <div style="font-size:34px;color:#1d4e89;font-weight:700">${ST >= 1 ? '→' : ''}</div>
      <div style="text-align:center;opacity:${ST >= 1 ? 1 : .2}"><p class="sm" style="margin-bottom:8px">${K('k^2 = 9')} produits</p>${MAT(prod, () => ST === 2 ? 'w' : ST >= 1 ? 'done' : '', 'mg')}</div>
      <div style="font-size:34px;color:#2f6f4f;font-weight:700">${ST >= 2 ? '→' : ''}</div>
      <div style="text-align:center;opacity:${ST >= 2 ? 1 : .2}">
        <p class="sm" style="margin-bottom:8px">${ST >= 3 ? `Sortie ${K('H\\ (\\div 8)')}` : `Somme (${K('k^2-1')})`}</p>
        ${ST < 3 ? `<div class="box g" style="width:180px;height:180px;display:flex;flex-direction:column;justify-content:center"><p style="font-size:44px"><b>${ST >= 2 ? K('320') : '?'}</b></p><p class="xs">${K('8')} add.</p></div>` : MAT(hMat, (i, j) => i === 1 && j === 1 ? 'cur' : '', 'mg')}
      </div>
    </div>
    <div class="box b" style="padding:14px 24px">
      <svg width="100%" height="58" viewBox="0 0 1200 58" font-family="LMS,Helvetica Neue,Arial,sans-serif" style="display:block">
        <defs><marker id="c-arr" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="6" markerHeight="6" orient="auto"><path d="M0,1 L9,5 L0,9 z" fill="#1d4e89"/></marker></defs>
        <rect x="10" y="8" width="330" height="42" fill="${ST >= 1 ? '#d9e3ef' : '#f4f4f2'}" stroke="#1d4e89" stroke-width="2"/>
        <text x="175" y="36" text-anchor="middle" font-size="21" font-weight="700" fill="#161616">1. Membre à membre : k² prod.</text>
        <line x1="346" y1="29" x2="416" y2="29" stroke="#1d4e89" stroke-width="3" marker-end="url(#c-arr)"/>
        <rect x="424" y="8" width="330" height="42" fill="${ST >= 2 ? '#dcebe1' : '#f4f4f2'}" stroke="#2f6f4f" stroke-width="2"/>
        <text x="589" y="36" text-anchor="middle" font-size="21" font-weight="700" fill="#161616">2. Somme : k² − 1 additions</text>
        <line x1="760" y1="29" x2="830" y2="29" stroke="#1d4e89" stroke-width="3" marker-end="url(#c-arr)"/>
        <rect x="838" y="8" width="340" height="42" fill="${ST >= 3 ? '#f6eedb' : '#f4f4f2'}" stroke="#a16207" stroke-width="2"/>
        <text x="1008" y="36" text-anchor="middle" font-size="21" font-weight="700" fill="#161616">3. Résultat dans H(x, y) = 40</text>
      </svg>
    </div>`;
  }
},

// 14. Conventions de comptage : une seule page avec animation des 4 opérations et règle m -> m-1
{
  p: H2, t: 'Conventions de comptage', n: 4,
  note: 'En une seule page : chaque opération élémentaire (A, M, C, R) est comptée sur un pixel intérieur, calculs seuls. Une somme ou un extremum de m termes demande m−1 opérations.',
  h: () => `<p class="sm">« Sans multiplication, donc moins cher ? » — dénombrement par pixel intérieur (calculs seuls) :</p>
  <table class="t" style="margin:6px 0">
    <tr><th>Code</th><th>Opération</th><th>Exemple</th><th>Coût pour ${K('m')} termes</th></tr>
    <tr class="${ST === 0 ? 'hl-row' : ''}"><td><b class="o">${K('\\mathrm{A}')}</b></td><td>Addition / soustraction</td><td>${K('a + b + c')}</td><td>${K('m - 1')} additions (${K('2\\,\\mathrm{A}')})</td></tr>
    <tr class="${ST === 1 ? 'hl-row-b' : ''}" style="opacity:${ST >= 1 ? 1 : .25}"><td><b class="b">${K('\\mathrm{M}')}</b></td><td>Multiplication</td><td>${K('a \\times b')}</td><td>${K('1\\,\\mathrm{M}')} par produit</td></tr>
    <tr class="${ST === 2 ? 'hl-row' : ''}" style="opacity:${ST >= 2 ? 1 : .25}"><td><b class="g">${K('\\mathrm{C}')}</b></td><td>Comparaison (${K('\\max')} / ${K('\\min')})</td><td>${K('\\max(a, b, c)')}</td><td>${K('m - 1')} comparaisons (${K('2\\,\\mathrm{C}')})</td></tr>
    <tr class="${ST === 3 ? 'hl-row-b' : ''}" style="opacity:${ST >= 3 ? 1 : .25}"><td><b class="r">${K('\\mathrm{R}')}</b></td><td>Racine carrée</td><td>${K('\\sqrt{g_x^2 + g_y^2}')}</td><td>${K('1\\,\\mathrm{R}')} par norme</td></tr>
  </table>
  ${S(4, `<div class="eq">${K('m')} termes ${K('\\longrightarrow\\ m - 1')} opérations · cas plat : on teste aussi sans ${K('I \\pm 0')}</div>`)}`
},

// 15. Coût de Sobel générique + convergence Theta(Nk^2) + animation I -> H (Page 2/3 du split)
{
  p: H2, t: T`Coût de Sobel générique : ${K('k^2')} et ${K('k^2-1')}`, g: 'Démontré', n: 3,
  note: 'À gauche, la fenêtre glisse sur I pour remplir H, soit N fois (4k²+2) opérations donc Θ(Nk²). À droite, le pseudo-code montre pourquoi : 1M/0A au 1er terme puis k²−1 tours.',
  h: () => {
    const pos = Math.min(ST, 2), hMat = MAT_I.map((r, y) => r.map((_, x) => (y === 2 && x >= 1 && x <= pos + 1) ? SOB_GX[2][x] : null));
    return `<div class="cols2">
      <div style="display:flex;flex-direction:column;gap:14px">
        <div style="display:flex;align-items:center;justify-content:center;gap:14px">
          <div style="text-align:center"><p class="xs">${K('I')}</p>${MAT(MAT_I, (y, x) => Math.abs(y - 2) <= 1 && Math.abs(x - (pos + 1)) <= 1 ? 'wb' : '', 'sg')}</div>
          <div style="font-size:28px;color:#1d4e89">${K('\\xrightarrow{K_x, K_y}')}</div>
          <div style="text-align:center"><p class="xs">${K('H')}</p>${MAT(hMat, (y, x) => y === 2 && x === pos + 1 ? 'cur' : hMat[y][x] !== null ? 'done' : '', 'sg')}</div>
        </div>
        <div class="box b">
          <p class="sm">${K('N')} pixels ${K('\\times\\ (4k^2 + 2)\\text{ op.} \\sim 4Nk^2\\ \\Rightarrow\\ \\Theta(Nk^2)')}</p>
          <p class="b" style="margin-top:6px">Pour ${K('k=3')} : ${K('20\\,\\mathrm{M} + 17\\,\\mathrm{A} + 1\\,\\mathrm{R} = 38\\text{ op./px}')}</p>
        </div>
      </div>
      <div style="display:flex;flex-direction:column;gap:12px">
        ${CODE(CODE_SOBEL_GEN, ST === 0 ? [1, 2] : ST === 1 ? [5, 6] : [1, 2, 5, 6, 7], {
          1: OP('1 M, 0 A', 'm'), 5: ST >= 1 ? OP('+(k²−1) M, A', 'a') : '', 7: ST >= 2 ? OP('+2M + 1A + 1R', 'r') : ''
        }, { sm: true, cls: i => i <= 2 ? 'hl-b' : i === 7 ? 'hl-g' : 'hl' })}
      </div>
    </div>`;
  }
},

// 16. Coût du tropical générique + convergence Theta(Nk^2) + animation max[fenêtre] I -> H + accumulateur en bas (Page 3/3 du split)
{
  p: H2, t: T`Coût tropical générique : ${K('2k^2+1\\,\\mathrm{A}')} et ${K('2(k^2-1)\\,\\mathrm{C}')}`, g: 'Démontré', n: 3,
  note: 'À gauche, max sur la fenêtre glissante de I remplit H, en Θ(Nk²). À droite, le pseudo-code initialise sur le 1er terme (1A, 0C). En bas, le compteur s’accumule jusqu’à 35 op. (3×3) ou 195 (7×7).',
  h: () => {
    const pos = Math.min(ST, 2), hMat = MAT_I.map((r, y) => r.map((_, x) => (y === 2 && x >= 1 && x <= pos + 1) ? TR_D[2][x] : null));
    const acc = [
      `Dilatation : ${K('k^2\\,\\mathrm{A} + (k^2-1)\\,\\mathrm{C}')}`,
      `+ Érosion : ${K('2k^2\\,\\mathrm{A} + 2(k^2-1)\\,\\mathrm{C}')}`,
      `+ Soustraction (${K('\\delta-\\varepsilon')}): ${K('2k^2+1\\,\\mathrm{A} + 2(k^2-1)\\,\\mathrm{C}')} → ${K('3\\times 3 : 35')} · ${K('7\\times 7 : 195')}`
    ][Math.min(ST, 2)];
    return `<div class="cols2">
      <div style="display:flex;flex-direction:column;gap:12px">
        <div style="display:flex;align-items:center;justify-content:center;gap:14px">
          <div style="text-align:center"><p class="xs">${K('I')}</p>${MAT(MAT_I, (y, x) => Math.abs(y - 2) <= 1 && Math.abs(x - (pos + 1)) <= 1 ? 'w' : '', 'sg')}</div>
          <div style="font-size:26px;color:#c2410c">${K('\\xrightarrow{\\max-\\min}')}</div>
          <div style="text-align:center"><p class="xs">${K('H')}</p>${MAT(hMat, (y, x) => y === 2 && x === pos + 1 ? 'cur' : hMat[y][x] !== null ? 'done-o' : '', 'sg')}</div>
        </div>
        <div class="box o">
          <p class="sm">${K('N')} pixels ${K('\\times\\ (4k^2-1)\\text{ op.} \\sim 4Nk^2\\ \\Rightarrow\\ \\Theta(Nk^2)')}</p>
          <p class="xs" style="margin-top:4px">Plat ${K('3\\times 3')} (${K('I\\pm 0=I')}): ${K('1\\,\\mathrm{A} + 16\\,\\mathrm{C}')}</p>
        </div>
      </div>
      <div>
        ${CODE(CODE_TROP_GEN, ST === 0 ? [1, 2] : ST === 1 ? [5, 6] : [1, 2, 5, 6, 7], {
          1: OP('1 A, 0 C', 'a'), 5: ST >= 1 ? OP('+(k²−1) A, C', 'c') : '', 7: ST >= 2 ? OP('+1 A', 'a') : ''
        }, { sm: true })}
      </div>
    </div>
    <div class="box o" style="text-align:center;font-size:27px"><b>Total cumulé :</b> ${acc}</div>`;
  }
},

// 17. Séparabilité Sobel : produit vecteurs + animation 2 passes avec flèches + bit-shift << 1
{
  p: H2, t: T`Séparabilité Sobel et décalage binaire (${K('\\times 2')})`, g: 'Démontré', n: 8,
  note: 'D’abord le produit extérieur ℓ×d avec flèches, puis les deux passes 1D : le vecteur d multiplie une ligne de I pour remplir Dx, puis le vecteur ℓ multiplie une colonne de Dx pour donner gx. Enfin << 1 remplace ×2.',
  h: () => {
    if (ST <= 2) {
      return `<div class="cols2">
        ${OUTER_WITH_ARROWS([1, 2, 1], [-1, 0, 1], ST === 0 ? 1 : ST === 1 ? 5 : 9)}
        <div style="display:flex;flex-direction:column;gap:22px">
          <div class="eq">${K(T`K(i,j)=\varphi(i)\psi(j)\ \Rightarrow\ k^2\to 2k`)}</div>
          <div class="box b"><p class="b">${K('\\widetilde{K}_x = \\ell \\cdot d')}</p><p class="sm" style="margin-top:8px">Total séparable : ${K('4\\,\\mathrm{M} + 7\\,\\mathrm{A} + 1\\,\\mathrm{R}')}</p></div>
        </div>
      </div>`;
    }
    if (ST <= 6) {
      // Passe 1 anime y=1,2,3 sur x=2 (ST=3,4,5) ; Passe 2 anime (2,2) sur colonne x=2 (ST=6)
      const p1 = ST <= 5, p2 = ST === 6;
      const curY = ST <= 5 ? ST - 2 : null; // 1, 2, 3
      const dxVis = SOB_DX.map((r, y) => r.map((v, x) => (x === 2 && y >= 1 && y <= 3 && (p2 || y <= curY)) ? v : null));
      const gxVis = SOB_GX.map((r, y) => r.map((v, x) => (p2 && y === 2 && x === 2) ? v : null));
      const band = p1
        ? VEC_ARROW_BAND([MAT_I[curY][1], MAT_I[curY][2], MAT_I[curY][3]], [-1, 0, 1], '×', `D_x(${curY},2)`, SOB_DX[curY][2], '#1d4e89')
        : VEC_ARROW_BAND([SOB_DX[1][2], SOB_DX[2][2], SOB_DX[3][2]], [1, 2, 1], '×', 'g_x(2,2) = Σ÷8', SOB_GX[2][2], '#2f6f4f');
      return `<div style="display:flex;align-items:center;justify-content:space-between;gap:12px;width:100%">
        <div style="text-align:center"><p class="sm">Image ${K('I')}</p>${MAT(MAT_I, (y, x) => p1 && y === curY && Math.abs(x - 2) <= 1 ? 'wb' : '')}</div>
        <div class="bx ${p1 ? 'b' : ''}" style="font-size:20px">Vecteur ${K('d')}<br>${K('(-1,0,1)')} →</div>
        <div style="text-align:center"><p class="sm">Tampon ${K('D_x')}</p>${MAT(dxVis, (y, x) => p1 && y === curY && x === 2 ? 'cur' : p2 && x === 2 && Math.abs(y - 2) <= 1 ? 'wb' : dxVis[y][x] !== null ? 'done' : '')}</div>
        <div class="bx ${p2 ? 'b' : ''}" style="font-size:20px">Vecteur ${K('\\ell')}<br>${K('(1,2,1)^\\top')} →</div>
        <div style="text-align:center"><p class="sm">${K('g_x\\ (\\div 8)')}</p>${MAT(gxVis, (y, x) => p2 && y === 2 && x === 2 ? 'cur' : '')}</div>
      </div>
      ${band}`;
    }
    return `<div class="box b" style="padding:30px 38px">
      <p style="margin-bottom:14px">Optimisation ${K('\\times 2')} : décalage binaire ${K('x \\ll 1')} (ou ${K('x + x')})</p>
      ${BITSHIFT(80, ST >= 8)}
      ${S(8, `<p class="b" style="margin-top:18px;font-size:34px">${K('4\\,\\mathrm{M} + 7\\,\\mathrm{A} + 1\\,\\mathrm{R} \\;\\to\\; 2\\,\\mathrm{M} + 9\\,\\mathrm{A} + 1\\,\\mathrm{R}')} <span class="sm">(seuls restent les 2 carrés)</span></p>`)}
    </div>`;
  }
},

// 18. Séparabilité tropicale (animation 2 passes avec vecteurs p, q et flèches)
{
  p: H2, t: T`Séparabilité tropicale : 4 passes ${K('1\\mathrm{D}')}`, g: 'Démontré', n: 4,
  note: 'Comme pour Sobel, le vecteur p s’ajoute ligne par ligne sur I pour remplir J, puis q s’ajoute colonne par colonne sur J pour donner D. En 7×7, 49 candidats deviennent 7+7 par passe (195 à 53 opérations).',
  h: () => {
    const p1 = ST >= 1 && ST <= 3, p2 = ST === 4;
    const curY = p1 ? ST : null; // 1, 2, 3 sur x=2
    const jVis = TR_J.map((r, y) => r.map((v, x) => (x === 2 && y >= 1 && y <= 3 && (p2 || (p1 && y <= curY))) ? v : null));
    const dVis = TR_D.map((r, y) => r.map((v, x) => (p2 && y === 2 && x === 2) ? v : null));
    const band = p1
      ? VEC_ARROW_BAND([MAT_I[curY][1], MAT_I[curY][2], MAT_I[curY][3]], [-5, 0, -5], '+', `J(${curY},2) = max`, TR_J[curY][2], '#c2410c')
      : p2
      ? VEC_ARROW_BAND([TR_J[1][2], TR_J[2][2], TR_J[3][2]], [-5, 0, -5], '+', 'D(2,2) = max', TR_D[2][2], '#2f6f4f')
      : `<div class="eq o">${K(T`b(y_1,y_2) = p(y_1)+q(y_2)\ \Rightarrow\ \delta_b = \delta_q^{(y)} \circ \delta_p^{(x)}`)} · ${K('7\\times 7 : 195 \\to 53\\text{ op.}')}</div>`;
    return `<div style="display:flex;align-items:center;justify-content:space-between;gap:12px;width:100%">
      <div style="text-align:center"><p class="sm">Image ${K('I')}</p>${MAT(MAT_I, (y, x) => p1 && y === curY && Math.abs(x - 2) <= 1 ? 'w' : '')}</div>
      <div class="bx ${p1 ? 'o' : ''}" style="font-size:20px">Vecteur ${K('p')}<br>${K('(-5,0,-5)')} →</div>
      <div style="text-align:center"><p class="sm">Tampon ${K('J')}</p>${MAT(jVis, (y, x) => p1 && y === curY && x === 2 ? 'cur' : p2 && x === 2 && Math.abs(y - 2) <= 1 ? 'w' : jVis[y][x] !== null ? 'done-o' : '')}</div>
      <div class="bx ${p2 ? 'o' : ''}" style="font-size:20px">Vecteur ${K('q')}<br>${K('(-5,0,-5)^\\top')} →</div>
      <div style="text-align:center"><p class="sm">Dilatation ${K('D')}</p>${MAT(dVis, (y, x) => p2 && y === 2 && x === 2 ? 'cur' : '')}</div>
    </div>
    ${band}
    <p class="sm" style="text-align:center">Conditions : support produit ${K('\\mathcal{W}_x\\times\\mathcal{W}_y')}, ${K('b,c')} séparables, bords cohérents · 4 passes (${K('\\delta')} et ${K('\\varepsilon')})</p>`;
  }
},

// 19. Comparaison théorique et arrondis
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

// 20. Mesures C++ : quotient Temps Tropical / Temps Sobel (lisible avec axe expliqué, rôle des flags et verdict dynamique)
{
  p: H2, t: T`Mesures C++ : quotient ${K('\\mathrm{Temps}_{\\text{trop}} / \\mathrm{Temps}_{\\text{Sobel}}')}`, g: 'Mesuré', n: 2,
  note: 'L’abscisse est le quotient Temps Tropical divisé par Temps Sobel. Sous 1, le tropical est plus rapide ; au-dessus de 1, Sobel gagne. Selon le niveau d’optimisation du compilateur, le classement s’inverse.',
  h: () => {
    const flags = [
      { k: '-O2', desc: 'optimisations standard (peu de vectorisation)', msg: 'En -O2 : le tropical générique gagne (0,79), mais Sobel gagne en direct (2,5) et séparable (1,5–1,7).' },
      { k: '-O3', desc: 'déroulement de boucles + auto-vectorisation', msg: 'En -O3 : le classement s’inverse — Sobel est 1,5 à 2,5× plus rapide dans toutes les variantes.' },
      { k: '-O3 -march=native', desc: 'instructions SIMD du CPU (AVX2 / FMA)', msg: 'Avec AVX2 : égalité en générique/direct (≈ 1), mais Sobel séparable reste 1,6–1,7× plus rapide.' }
    ];
    const f = flags[ST], v = RES.h2[f.k];
    const n = ['Générique : Pond. / Sobel', 'Direct : Plat / Sobel', 'Séparable : Plat / Sobel'];
    const W = 1580, L = 400, min = 0.5, max = 2.8, X = val => L + (val - min) / (max - min) * (W - L - 210);
    return `<p class="sm">i5-6300HQ · L3 6 Mo · g++ 15.3 · 3 images · 60 mesures</p>
    <div class="box" style="padding:14px 22px"><b>Compilation :</b> <span class="o">${f.k}</span> — <span class="sm">${f.desc}</span></div>
    <svg class="an" width="${W}" height="285" viewBox="0 0 ${W} 285" font-family="LMS,Helvetica Neue,Arial,sans-serif">
      <rect x="${L}" y="12" width="${X(1) - L}" height="218" fill="#e8f2ec" opacity="0.65"/>
      <rect x="${X(1)}" y="12" width="${X(max) - X(1)}" height="218" fill="#eaf0f7" opacity="0.65"/>
      <text x="${(L + X(1)) / 2}" y="34" text-anchor="middle" font-size="20" font-weight="700" fill="#2f6f4f">← Tropical gagne (&lt; 1)</text>
      <text x="${(X(1) + X(max)) / 2}" y="34" text-anchor="middle" font-size="20" font-weight="700" fill="#1d4e89">Sobel gagne (&gt; 1) →</text>
      <line x1="${X(1)}" x2="${X(1)}" y1="12" y2="230" stroke="#161616" stroke-width="2" stroke-dasharray="6 6"/>
      ${v.map((r, i) => {
        const y = 74 + i * 56, col = r[1] < 0.98 ? '#2f6f4f' : r[0] > 1.03 ? '#1d4e89' : '#66665f';
        const win = r[1] < 0.98 ? 'Tropical gagne' : r[0] > 1.03 ? 'Sobel gagne' : 'Égalité (≈ 1)';
        return `<text x="${L - 16}" y="${y + 7}" text-anchor="end" font-size="24" font-weight="600" fill="#161616">${n[i]}</text>
          <line x1="${X(r[0])}" x2="${X(r[1])}" y1="${y}" y2="${y}" stroke="${col}" stroke-width="10" class="iv" style="animation-delay:${.15 + i * .15}s"/>
          <rect class="ip" x="${X((r[0] + r[1]) / 2) - 9}" y="${y - 9}" width="18" height="18" fill="#fff" stroke="${col}" stroke-width="4" style="animation-delay:${.6 + i * .15}s;transform-box:fill-box;transform-origin:center"/>
          <text x="${X(max) + 18}" y="${y + 7}" font-size="22" font-weight="700" fill="${col}">${win}</text>`;
      }).join('')}
      ${[.5, 1, 1.5, 2, 2.5].map(t => `<text x="${X(t)}" y="256" text-anchor="middle" font-size="20" fill="#55554f">${fr(t, 1)}</text>`).join('')}
      <text x="${(L + X(max)) / 2}" y="280" text-anchor="middle" font-size="21" font-weight="700" fill="#161616">Quotient des temps (Temps Tropical / Temps Sobel)</text>
    </svg>
    <div class="box o" style="text-align:center;font-size:25px">${f.msg}</div>`;
  }
},

// 21. Gain de séparabilité (Direct / Séparable) & Verdict H2
{
  p: H2, t: 'Gain de séparabilité et verdict', g: 'Mesuré', n: 2,
  note: 'Ce tableau compare chaque méthode contre elle-même : Temps Direct divisé par Temps Séparable. À 3×3 la séparabilité ralentit (< 1) à cause des 3 à 5 passes sur des tampons de 8,6 Mo dépassant les 6 Mo de cache L3.',
  h: () => `<p class="sm">Chaque ligne compare une méthode <b>à elle-même</b> : quotient ${K('Q = \\mathrm{Temps}_{\\text{direct}} / \\mathrm{Temps}_{\\text{séparable}}')} (${K('> 1')} = séparable plus rapide)</p>
  <div class="cols2w">
    <table class="t" style="font-size:22px">
      <tr><th>Méthode</th><th>Prévu (${K('\\text{op. dir.}/\\text{sép.}')})</th><th>Mesuré (${K('t_{\\text{dir.}}/t_{\\text{sép.}}')})</th></tr>
      <tr><td class="b">Sobel ${K('3\\times 3')}</td><td>${K('1{,}5')}</td><td class="r"><b>${K('0{,}24\\text{–}0{,}67')}</b> (ralentit)</td></tr>
      <tr><td class="o">Trop. plat ${K('3\\times 3')}</td><td>${K('1{,}9')}</td><td class="r"><b>${K('0{,}14\\text{–}1{,}02')}</b> (ralentit)</td></tr>
      <tr><td class="o">Trop. pondéré ${K('3\\times 3')}</td><td>${K('1{,}7')}</td><td class="r"><b>${K('0{,}09\\text{–}0{,}78')}</b> (ralentit)</td></tr>
      <tr class="hl-row"><td class="o">Trop. pondéré ${K('7\\times 7')}</td><td>${K('3{,}7')}</td><td class="g"><b>${K('1{,}44\\text{–}2{,}08')}</b> (accélère)</td></tr>
      <tr class="hl-row"><td class="o">Trop. plat ${K('7\\times 7')}</td><td>${K('3{,}9')}</td><td class="g"><b>${K('2{,}72\\text{–}3{,}74')}</b> (accélère)</td></tr>
    </table>
    <div style="display:flex;flex-direction:column;gap:28px">
      ${S(1, `<div class="box" style="width:100%"><p class="sm">${TAG('Hypothèse')} <b>Tampons 8,6 Mo &gt; Cache L3 6 Mo</b> (3–5 passes en RAM) + vectorisation SIMD</p></div>`)}
      ${S(2, VERDICT('H2 non confirmée', 'no', `Pondéré ${K('7\\times 7')} : <b>8 à 23 fois</b> le temps de Sobel direct ${K('3\\times 3')}`))}
    </div>
  </div>`
}
);
