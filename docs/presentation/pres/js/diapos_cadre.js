const C = 'Cadre commun';
const A7 = [0, 1, 2, 3, 4, 5, 6];

SL.push(
// 1. Titre
{
  p: C, t: 'Titre', ti: 1, n: 0,
  note: 'Présenter le sujet et l’équipe. À droite : une ligne balaie l’image et la remplace par ses contours, calculés en direct avec max − min sur 3×3.',
  h: () => `<div class="tt">
    <div>
      <div class="lbl">Licence 3 MI · Projet d’analyse numérique · 14 décembre 2026</div>
      <div class="big"><span class="ln2"><span>Détection de contours</span></span><span class="ln2"><span>par l’algèbre <span class="tro">tropicale</span></span></span></div>
      <p class="lead" style="color:#5a5a55;max-width:900px;animation:rise .8s .4s var(--ease) both">Peut-on remplacer le filtre de Sobel par un gradient <i>max-plus</i> ?</p>
      <p class="au" style="margin-top:46px;animation:fadein .8s .7s both"><b>Ronhy F. Rakotondrafara</b> · ${K('H_1')} précision<br><b>Iavonirina A. Ramandiamanana</b> · ${K('H_2')} coût de calcul<br><b>Mbolamamy S. Randriamihoatra</b> · ${K('H_3')} apprentissage</p>
    </div>
    <div class="tp">
      <canvas class="scan" style="width:100%;aspect-ratio:1"></canvas>
      <p class="xs" style="margin-top:12px;font-family:var(--sans)">Image synthétique → contours par ${K('\\max - \\min')} sur ${K('3\\times 3')}, calculés en direct</p>
    </div>
  </div>`
},

// 2. Contexte : pourquoi, la référence, l'idée
{
  p: C, t: 'Contexte : Sobel, la référence, et notre idée', n: 3,
  note: 'Les contours résument une image. La méthode de référence depuis 1968 est Sobel : une somme de produits. Notre idée : remplacer la somme par max et le produit par +, c’est l’algèbre tropicale. Toute l’étude compare ce gradient tropical à Sobel.',
  h: () => `<div class="cols2n">
    <div style="display:flex;flex-direction:column;gap:30px">
      <p class="lead">Un contour sépare deux régions : c’est l’information la plus <i>compacte</i> d’une image.</p>
      <p class="sm">Première étape de la segmentation, de la reconnaissance d’objets, de l’imagerie médicale, de la vision des robots.</p>
      ${S(1, `<div class="box b"><p><b class="b">La référence : le filtre de Sobel</b> (Sobel et Feldman, 1968). Simple, rapide, présent dans toutes les bibliothèques. ${MK('<b>C’est contre lui que nous comparons tout.</b>', 'b')}</p></div>`)}
    </div>
    <div style="display:flex;flex-direction:column;gap:26px">
      ${S(1, `<div><div class="lbl b">Sobel · somme de produits</div><div class="eq b" style="text-align:left">${K(T`g(x)=\sum_{y} K(y)\times I(x-y)`)}</div></div>`)}
      ${S(2, `<div><div class="lbl o">Tropical · max de sommes</div><div class="eq o" style="text-align:left">${K(T`\delta(x)=\max_{y}\,\big[\,b(y) + I(x-y)\,\big]`)}</div></div>`)}
      ${S(2, `<p style="font-size:40px;text-align:center">${K(T`\textstyle\sum \;\longrightarrow\; \max \qquad \times \;\longrightarrow\; +`)}</p>`)}
      ${S(3, '<p class="sm">« Tropical » : en hommage au mathématicien brésilien Imre Simon. Rien à voir avec la météo.</p>')}
    </div>
  </div>`
},

// 3. La question et les trois hypothèses
{
  p: C, t: 'Une question, trois hypothèses', n: 3,
  note: 'Une seule question : remplacer Sobel par le gradient tropical, est-ce mieux ? Trois angles, chacun comparé à Sobel : précision (H1), coût (H2), apprentissage (H3). Tout est codé par nous en C++.',
  h: () => `<p class="lead">Remplacer ${K(T`(\Sigma, \times)`)} par ${K(T`(\max, +)`)} donne-t-il un meilleur détecteur ${MK('<b>que Sobel</b>', 'b')} ?</p>
  ${CARDS(false)}
  <p class="sm">Chaque hypothèse est testée <b style="color:#161616">face à Sobel</b>, avec des algorithmes écrits par nous en C++.</p>`
},

// 4. Plan
{
  p: C, t: 'Plan de la soutenance', n: 0,
  note: 'Annoncer le plan : d’abord le cadre commun (les briques partagées), puis chaque hypothèse par son auteur, enfin le bilan.',
  h: () => AGENDA()
},

// 5. Transition : cadre commun
{
  p: C, t: 'Cadre commun', tr: 1, k: 'Partie 1 sur 5', num: '1',
  q: 'Quelles briques les trois hypothèses partagent-elles ?',
  c: 'Contour et fenêtre · <b>Sobel</b> · algèbre <b>max-plus</b> · chaîne de traitement · mesure de qualité',
  w: 'Présenté par l’équipe',
  note: 'On pose les outils communs avant d’attaquer les hypothèses.',
  h: () => ''
},

// 3. Contour, fenêtre et Sobel
{
  p: C, t: 'Contour, fenêtre et Sobel', n: 5,
  note: 'On zoome sur le bord : un contour est un saut (10→90). Un opérateur lit une fenêtre k×k (3×3 pour Sobel, jusqu’à 7×7 en tropical). Sobel lisse avec (1,2,1) et dérive avec (-1,0,1) : G_S = 40.',
  h: () => {
    const s = sob(P.A);
    if (ST <= 2) {
      return `<div class="cols2">
        <div>
          <p style="font-size:40px">${K(T`I:\Omega\subset\mathbb{Z}^2\to\mathbb{R}`)}</p>
          <p style="margin-top:18px">Variation brusque d’intensité.</p>
          ${S(1, `<p class="sm" style="margin-top:14px">Zoom sur le bord : matrice ${K('10 \\to 90')}</p>`)}
          ${S(2, '<p class="sm r" style="margin-top:10px">Contour tracé</p>')}
        </div>
        <div style="display:flex;justify-content:center">${ST === 0 ? '<canvas class="cs" data-s="4" style="width:500px;height:500px;border:1px solid #d4d4d0"></canvas>' : GRID(P.A, (i, j) => (j >= 1 ? 'c' : '') + (ST >= 2 && j === 1 ? ' k' : ''))}</div>
      </div>`;
    }
    if (ST === 3) {
      const p = A7.map(() => [10, 10, 10, 10, 90, 90, 90]);
      return `<div class="cols2">
        <div style="display:flex;justify-content:center" class="sg">${GRID(p, (i, j) => i >= 2 && i < 5 && j >= 2 && j < 5 ? 'wb' : 'w2')}</div>
        <div>
          <p style="font-size:40px">${K(T`k = 2r+1,\quad m = k^2`)}</p>
          <p style="margin-top:18px"><b class="b">${K('3\\times 3')}</b> (Sobel) dans <b class="r">${K('7\\times 7')}</b> (tropical pondéré)</p>
        </div>
      </div>`;
    }
    return `<div class="cols2">
      <div>
        <div class="eq" style="margin-bottom:20px">${K(T`K_x=\tfrac18\begin{pmatrix}-1&0&1\\-2&0&2\\-1&0&1\end{pmatrix},\quad K_y=K_x^{\top}`)}</div>
        <p class="b">${K(T`g_x = ${s.gx},\ g_y = ${s.gy}\ \Rightarrow\ G_S = \sqrt{g_x^2+g_y^2} = ${s.g}`)}</p>
        ${S(5, `<p class="sm" style="margin-top:14px">Direction ${K(T`\theta=\operatorname{atan2}(g_y,g_x)`)} (pour l’amincissement)</p>`)}
      </div>
      <div style="display:flex;justify-content:center">${GRID(P.A, () => 'sb')}</div>
    </div>`;
  }
},

// 4. Max-plus : dilatation et érosion
{
  p: C, t: 'Max-plus : dilatation et érosion', g: 'Démontré', n: 10,
  note: 'Dans (max,+), la somme devient max et le produit devient +. Le pseudo-code parcourt le patch A : la dilatation atteint 90 dès la 3e case, l’érosion reste à 10, donc TG₀ = 80 contre 40 pour Sobel.',
  h: () => {
    const q = Math.min(ST - 1, 8);
    let d = -Infinity, e = Infinity;
    if (ST >= 1) for (let k = 0; k <= q; k++) { const v = P.A[Math.floor(k / 3)][k % 3]; d = Math.max(d, v); e = Math.min(e, v); }
    const f = x => x === -Infinity ? '-\\infty' : x === Infinity ? '+\\infty' : `${x}`;
    return `<div class="eq" style="font-size:30px">${K(T`(+,\times)\to(\max,+)\quad\Rightarrow\quad \delta_b=\max_y[\,I(x-y)+b(y)\,]\quad;\quad \varepsilon_c=\min_y[\,I(x+y)-c(y)\,]\quad;\quad \mathrm{TG}=\delta_b-\varepsilon_c`)}</div>
    <div class="cols2w">
      ${CODE(DIL, ST === 0 ? [0] : ST <= 9 ? [5, 6, 7] : [8], {}, { cap: 'Algorithme 1 · gradient tropical en un pixel' })}
      <div style="display:flex;flex-direction:column;align-items:center;gap:18px">
        ${GRID(P.A, (i, j) => ST >= 1 && ST <= 9 && i === Math.floor(q / 3) && j === q % 3 ? 'c' : '')}
        <p class="o" style="font-size:36px">${K(T`\delta = ${f(d)},\qquad \varepsilon = ${f(e)}`)}</p>
        ${S(10, `<p style="font-size:36px"><span class="o">${K(T`\mathrm{TG}_0 = ${d - e}`)}</span> <span class="sm">(Beucher)</span> vs <span class="b">${K('G_S = 40')}</span></p>`)}
      </div>
    </div>`;
  }
},

// 5. La pondération 7×7
{
  p: C, t: T`La pondération ${K('7\\times 7')}`, g: 'Démontré', n: 3,
  note: 'Dans max-plus, un poids séparable est une somme u(|y₁|)+u(|y₂|) avec u≤0. Sur le signal 1D, les bords lointains sont pénalisés : δ = 88, ε = 10, TG = 78 au lieu de 80.',
  h: () => {
    const dc = [], ec = [], l = [];
    for (let y = -3; y <= 3; y++) { dc.push(SIG[3 - y] + UW[Math.abs(y)]); ec.push(SIG[3 + y] - UW[Math.abs(y)]); l.push(y); }
    const mx = Math.max(...dc), mn = Math.min(...ec), col = (a, v) => a.map(x => x === v ? '#c2410c' : '#cfcfcc');
    const wt = `<table class="wt"><tr><th>distance ${K('t = |y|')}</th>${UW.map((_, t) => `<td>${t}</td>`).join('')}</tr><tr><th>poids ${K('u(t)')}</th>${UW.map(u => `<td class="o">${fr(u, 1)}</td>`).join('')}</tr></table>`;
    return `<div style="display:flex;justify-content:space-between;align-items:center;gap:40px">
      <div style="display:flex;flex-direction:column;gap:8px">
        <span>${K(T`b(y_1,y_2)=u(|y_1|)+u(|y_2|),\ u(0)=0,\ u\le 0`)}</span>
        <span class="sm">${K('3\\times 3')} plat : ${K('u(1)=0')}, ${K('u(t)=-\\infty')} dès ${K('t=2')}</span>
      </div>
      ${wt}
    </div>
    <div style="display:flex;flex-direction:column;align-items:center;gap:6px">
      ${GRID([SIG], (i, j) => j === 3 ? 'c' : '', 'mg')}
      <table class="wt wrow"><tr>${[-3, -2, -1, 0, 1, 2, 3].map(y => `<td class="o">${fr(UW[Math.abs(y)], 1)}</td>`).join('')}</tr></table>
      <p class="xs" style="margin-top:-2px">poids ${K('u(|y|)')} appliqué à chaque position ${K('y = -3 \\ldots 3')}</p>
      <p class="xs">Réglés sur les 40 images (H1) : ${K('\\tau = 4{,}3')} → ${K('u = (0\\,;\\,-4\\,;\\,-1{,}5\\,;\\,-13{,}5)')} · ${K('\\tau = 2')} → ${K('u = (0\\,;\\,-5{,}5\\,;\\,-4\\,;\\,-15)')}</p>
    </div>
    <div class="cols2">
      ${S(1, BARS(dc, { W: 760, H: 185, max: 100, c: col(dc, mx), l, an: ST === 1 }))}
      ${S(2, BARS(ec, { W: 760, H: 185, max: 100, c: col(ec, mn), l, an: ST === 2 }))}
    </div>
    ${S(3, `<div class="eq o">${K(T`\mathrm{TG} = ${mx} - ${mn} = ${mx - mn}`)} <span class="sm">(plat : ${K('80')})</span></div>`)}`;
  }
},

// 6. Chaîne commune et amincissement
{
  p: C, t: 'Chaîne commune et amincissement', n: 5,
  note: 'Pour une comparaison honnête avec Sobel, seul l’opérateur de gradient change. Le NMS utilise la direction de Sobel pour les deux méthodes : on compare donc uniquement la force du contour.',
  h: () => {
    const CH = (c, k) => `<div class="chain">${['Gris', `Flou ${K('G_\\sigma')}`, k, 'Amincissement (dir. Sobel)', 'Seuil'].map((t, i) => `<div class="bx ${i === 2 ? c : ''}" style="font-size:23px;padding:12px 18px">${t}</div>`).join('<span class="ar">→</span>')}</div>`;
    const k = thin(PROF), i = ST - 1;
    return `<div>${CH('b', 'Sobel')}<div style="height:12px"></div>${CH('o', 'Tropical')}</div>
    <div class="cols2w">
      ${CODE(THIN, ST === 0 ? [0, 1, 2, 3, 4] : k[i] ? [6, 7] : [6], {}, { cap: 'Algorithme 2 · amincissement (NMS)' })}
      <div>
        ${BARS(PROF, { W: 680, H: 155, max: 45, c: PROF.map(() => '#1d4e89'), hl: ST >= 1 ? i : -1, an: ST === 0 })}
        ${BARS(k.map((v, j) => j < ST ? v : null), { W: 680, H: 155, max: 45, c: k.map(() => '#2e6b4f') })}
      </div>
    </div>`;
  }
},

// 7. Mesurer la qualité
{
  p: C, t: 'Mesurer la qualité', n: 5,
  note: 'Un pixel détecté est bon s’il est à distance ≤ τ d’un vrai contour. Précision, rappel et score F résument la détection.',
  h: () => {
    const V = [[1, 3], [2, 3], [3, 3], [4, 3], [5, 3], [6, 3]], D = [[3, 3], [4, 4], [5, 3], [6, 3], [1, 6], [7, 0]];
    const nr = (a, b) => Math.max(Math.abs(a[0] - b[0]), Math.abs(a[1] - b[1])) <= 1, has = (L, p) => L.some(q => q[0] === p[0] && q[1] === p[1]);
    const tp = D.filter(d => V.some(v => nr(d, v))), fn = V.filter(v => !D.some(d => nr(d, v)));
    const Pr = tp.length / D.length, Rc = (V.length - fn.length) / V.length;
    const cell = (r, c) => {
      const p = [r, c], iv = has(V, p), id = has(D, p);
      let bg = ST >= 1 && iv ? '#e6e6e3' : '#fff', t = '';
      if (ST >= 4 && has(fn, p)) bg = '#f1e2b8';
      if (ST >= 2 && id) t = '●';
      const col = ST >= 3 && id ? (has(tp, p) ? '#2e6b4f' : '#9b1c1c') : '#161616';
      return `<td style="width:74px;height:74px;border:2px solid #e6e6e3;background:${bg};color:${col};text-align:center;font-size:38px;font-weight:700">${t}</td>`;
    };
    return `<div class="cols2n">
      <div style="display:flex;justify-content:center"><table style="border-collapse:collapse">${A7.concat(7).map(r => `<tr>${A7.concat(7).map(c => cell(r, c)).join('')}</tr>`).join('')}</table></div>
      <div style="display:flex;flex-direction:column;gap:22px">
        ${S(1, `<p>Gris : vrai contour (${K('V')})</p>`)}
        ${S(2, `<p>● : détecté (${K('D')})</p>`)}
        ${S(3, `<p><b class="g">${K(`\\mathrm{TP} = ${tp.length}`)}</b> · <b class="r">${K(`\\mathrm{FP} = ${D.length - tp.length}`)}</b> (tolérance ${K('\\tau')})</p>`)}
        ${S(4, `<p><b style="color:#8a5a00">${K(`\\mathrm{FN} = ${fn.length}`)}</b> manqués</p>`)}
        ${S(5, `<div class="eq">${K(T`P=\tfrac{\mathrm{TP}}{\mathrm{TP}+\mathrm{FP}},\ R=\tfrac{\mathrm{TP}}{\mathrm{TP}+\mathrm{FN}},\ F=\tfrac{2PR}{P+R} = ${fr(2 * Pr * Rc / (Pr + Rc), 2)}`)}</div>`)}
      </div>
    </div>`;
  }
}
);
