const H1 = 'H1 · Précision';

// Petite fenêtre de poids (Sobel, plat, pondéré) pour la diapo des concurrents
const UH1 = [0, -5.5, -4, -15];
const WIN = kind => {
  if (kind === 's') {
    const k = [[-1, 0, 1], [-2, 0, 2], [-1, 0, 1]];
    return `<table class="wn">${k.map(r => `<tr>${r.map(v => `<td style="background:${v ? (v < 0 ? '#d9e3ef' : '#1d4e89') : '#f4f4f2'};color:${v > 0 ? '#fff' : '#161616'}">${v}</td>`).join('')}</tr>`).join('')}</table>`;
  }
  const cells = [];
  for (let i = -3; i <= 3; i++) {
    const row = [];
    for (let j = -3; j <= 3; j++) {
      const inside = Math.abs(i) <= 1 && Math.abs(j) <= 1;
      if (kind === 'p') row.push(inside ? '<td style="background:#e8a27c">0</td>' : '<td style="background:#f4f4f2;color:#b5b5af">·</td>');
      else {
        const b = UH1[Math.abs(i)] + UH1[Math.abs(j)], a = Math.exp(b / 9);
        row.push(`<td style="background:rgba(194,65,12,${a.toFixed(2)});color:${a > .5 ? '#fff' : '#161616'}">${fr(b, 1)}</td>`);
      }
    }
    cells.push(`<tr>${row.join('')}</tr>`);
  }
  return `<table class="wn">${cells.join('')}</table>`;
};

SL.push(
// Transition H1
{
  p: H1, t: 'Précision', tr: 1, k: 'Partie 2 sur 5 · Hypothèse H1', num: '2',
  q: 'Le gradient tropical détecte-t-il les contours plus précisément que Sobel ?',
  c: 'Critère : <b>ΔF = F<sub>tropical</sub> − F<sub>Sobel</sub> &gt; 0</b> sur 100 images jamais vues, avec un intervalle de confiance à 95 % entièrement au-dessus de 0.',
  w: 'Présenté par Ronhy F. Rakotondrafara',
  note: 'Annoncer H1 : on mesure si le tropical fait moins d’erreurs que Sobel, sur des images que les réglages n’ont jamais vues.',
  h: () => ''
},

// H1.1 Trois détecteurs en compétition
{
  p: H1, t: 'Trois détecteurs face à face', n: 3,
  note: 'Sobel est la référence. Le tropical plat 3×3 (gradient de Beucher) remplace juste la somme par max − min. Le pondéré 7×7 ajoute des poids qui pénalisent les pixels éloignés : 3 paramètres de plus.',
  h: () => `<div class="cols3" style="align-items:start">
    ${[
      ['b', 'Sobel 3 × 3', 'La référence : somme pondérée des voisins.', WIN('s'), 'σ du flou, seuil', '2 paramètres'],
      ['o', 'Tropical plat 3 × 3', 'Gradient de Beucher : max − min, sans poids.', WIN('p'), 'σ du flou, seuil', '2 paramètres'],
      ['o', 'Tropical pondéré 7 × 7', 'max − min avec pénalité u ≤ 0 selon la distance.', WIN('w'), `σ, seuil, ${K('u_1,u_2,u_3')}`, '5 paramètres']
    ].map((c, i) => S(i + 1, `<div class="box ${c[0]}" style="display:flex;flex-direction:column;gap:16px;min-height:600px">
        <div class="lbl ${c[0]}">${i === 0 ? 'Référence' : 'Candidat ' + i}</div>
        <div style="font:400 40px/1.1 var(--serif)">${c[1]}</div>
        <p class="sm" style="min-height:76px">${c[2]}</p>
        <div style="display:flex;justify-content:center;flex:1;align-items:center">${c[3]}</div>
        <p class="xs" style="font-family:var(--sans)">Réglés : ${c[4]} · <b style="color:#161616">${c[5]}</b></p>
      </div>`)).join('')}
  </div>`
},

// H1.2 Protocole et données synthétiques
{
  p: H1, t: 'Protocole : des images dont on connaît la vérité', n: 5,
  note: 'Images 128×128 fabriquées couche par couche, donc vérité exacte. Paramètres réglés sur 40 images, puis figés, puis testés une seule fois sur 100 images jamais vues, à τ = 4,3 px puis 2 px.',
  h: () => `<div class="cols2n">
    <div style="display:flex;justify-content:center"><canvas class="cs" data-s="${Math.min(ST, 4)}" style="width:540px;height:540px;border:1px solid #d4d4d0"></canvas></div>
    <div style="display:flex;flex-direction:column;gap:14px">
      <div class="lbl">Construction d’une image</div>
      ${[`Fond uniforme ${K('128\\times 128')}`, '+ 4 formes : disques et rectangles tournés → <b>vérité exacte</b>', '+ rampe d’éclairage (variation lente, <i>pas</i> un contour)', `+ flou de caméra ${K('0{,}8\\text{ px}')}`, `+ bruit gaussien, écart-type ${K('\\sigma \\in [4\\,;\\, 24]')}`].map((x, i) => `<p style="opacity:${ST >= i ? 1 : .18};transition:opacity .4s">${x}</p>`).join('')}
      ${S(5, `<div class="box o" style="margin-top:10px">
        <div class="chain" style="justify-content:flex-start;gap:18px">
          <div class="bx"><b>40</b> images<br><span class="xs">réglage</span></div><span class="ar">→</span>
          <div class="bx" style="border-style:dashed">paramètres<br><span class="xs">figés</span></div><span class="ar">→</span>
          <div class="bx o"><b>100</b> images<br><span style="font-size:20px">test, jamais vues</span></div>
        </div>
        <p class="sm" style="margin-top:14px">Tolérance ${K('\\tau = 4{,}3')} px (standard), puis ${K('2')} px (plus strict).</p>
      </div>`)}
    </div>
  </div>`
},

// H1.3 Théorie : pente, bruit et stabilité
{
  p: H1, t: 'Ce que prédit la théorie', g: 'Démontré', n: 3,
  note: 'Trois résultats, vérifiés numériquement. (a) Sur une pente, le tropical mesure 2r fois la norme 1 : il grandit avec la fenêtre. (b) Sur du bruit pur, sans lissage, le tropical plat est 2,7 fois plus sensible que Sobel : il devrait perdre. (c) Les deux sont stables.',
  h: () => `<div class="cols3">
    <div class="box o" style="min-height:420px;display:flex;flex-direction:column;justify-content:space-between">
      <div><div class="lbl">(a) Sur une pente</div><p class="sm" style="margin-top:8px">Image affine ${K('I = 50 + 3x - 2y')}</p></div>
      <div class="eq" style="font-size:30px">${K(T`\mathrm{TG}_0=2r\|g\|_1`)}<br>${K(T`G_S=\|g\|_2`)}</div>
      <p class="sm">${K('10')} (3×3), ${K('30')} (7×7) contre ${K('3{,}61')}<br><b class="o">Le tropical grandit avec la fenêtre.</b></p>
    </div>
    ${S(1, `<div class="box b" style="min-height:420px;display:flex;flex-direction:column;justify-content:space-between">
      <div class="lbl">(b) Sur du bruit pur</div>
      ${BARS([2.97, 0.543], { W: 440, H: 170, max: 3.3, c: ['#c2410c', '#1d4e89'], l: ['TG₀ / σ', 'Gₛ / σ'], fmt: x => fr(x, 2), an: ST === 1, dg: 2 })}
      <p class="sm">Contraste / bruit : ${K('0{,}34')} contre ${K('0{,}92\\,h/\\sigma')}<br><b class="r">Sans lissage, le tropical devrait perdre.</b></p>
    </div>`)}
    ${S(2, `<div class="box" style="min-height:420px;display:flex;flex-direction:column;justify-content:space-between">
      <div class="lbl">(c) Stabilité</div>
      <div class="eq" style="font-size:30px">${K(T`|\Delta \mathrm{TG}|\le 2\|I-J\|_\infty`)}</div>
      <p class="sm">Petite perturbation → petite variation.</p>
      ${S(3, `<div><div style="margin-bottom:8px">${TAG('Complément')}</div><p class="sm">Sobel : ${K(T`|\Delta G_S| \le \tfrac{\sqrt5}{2}\|I-J\|_\infty`)}</p></div>`)}
    </div>`)}
  </div>`
},

// H1.4 Résultats et bootstrap
{
  p: H1, t: 'Résultats sur les 100 images de test', g: 'Mesuré', n: 3,
  note: 'Score F moyen. Le pondéré gagne aux deux tolérances. Le bootstrap (2000 rééchantillonnages) donne des intervalles qui excluent 0. Seule exception : le plat à τ = 2 sous fort bruit, −0,002, ce que prévoyait (b).',
  h: () => {
    const c = ['#1d4e89', '#e8a27c', '#c2410c'], l = ['Sobel', 'Plat 3×3', 'Pondéré 7×7'], o = an => ({ W: 760, H: 200, min: .9, max: 1, c, l, fmt: x => fr(x, 3), an, dg: 3 });
    return `<div class="cols2">
      <div><div class="lbl">Score F · tolérance ${K('\\tau = 4{,}3')} px</div>${BARS(RES.h1.f43, o(ST === 0))}</div>
      ${S(1, `<div><div class="lbl">Score F · tolérance ${K('\\tau = 2')} px</div>` + BARS(RES.h1.f2, o(ST === 1)) + '</div>')}
    </div>
    ${S(2, '<div><div class="lbl" style="margin-bottom:6px">Gain sur Sobel, ΔF, intervalle de confiance 95 % (bootstrap, 2000 tirages)</div>' + INT(RES.h1.df, { W: 1500, L: 360, min: 0, max: .05, ref: 0, d: 3, ticks: [0, .01, .02, .03, .04, .05], an: ST === 2 }) + '</div>')}
    ${S(3, `<p class="sm" style="text-align:center">${MK('Tous les intervalles sont à droite de 0.', 'g')} Exception : plat, ${K('\\tau = 2')}, bruit ${K('\\ge 14')} → ${K('\\Delta F = -0{,}002\\ [-0{,}016\\,;\\,+0{,}012]')}</p>`)}`;
  }
},

// H1.5 Sur une vraie image de test
{
  p: H1, t: 'Sur une image de test', g: 'Mesuré', n: 3,
  note: 'Première image de test, τ = 2 px. Sobel coupe plus souvent les contours. Les trois ratent le rectangle central, trop peu contrasté. Épaisseurs comparables : le tropical ne gagne pas en épaississant.',
  h: () => {
    const cap = ['Image bruitée', 'Vérité terrain', 'Sobel', 'Tropical plat 3×3', 'Tropical pondéré 7×7'];
    const px = ['', '388 px annotés', '378 px détectés', '379 px détectés', '384 px détectés'];
    const vis = [0, 0, 1, 2, 3];
    return `<div class="ex">${cap.map((c, i) => `<figure style="opacity:${ST >= vis[i] ? 1 : .08};transition:opacity .5s"><figcaption class="${i === 2 ? 'b' : i > 2 ? 'o' : ''}">${c}<span>${px[i] || '&nbsp;'}</span></figcaption><canvas class="exp" data-p="${i}"></canvas></figure>`).join('')}</div>
    ${S(3, '<div class="cols2" style="align-items:start"><div class="box b"><p>Sobel <b>coupe</b> les contours faibles : rappel moyen <b class="b">0,887</b>.</p></div><div class="box o"><p>Le pondéré les <b>suit</b> davantage : rappel moyen <b class="o">0,931</b>.</p></div></div>')}`;
  }
},

// H1.6 D'où vient le gain ?
{
  p: H1, t: 'D’où vient le gain ?', g: 'Mesuré', n: 3,
  note: 'Après le flou, un saut devient une rampe. Sobel lit la pente locale sur 3 px ; le tropical cumule la variation sur 7 px. Les contours faibles passent le seuil : le rappel monte de 0,887 à 0,931.',
  h: () => {
    const I = [10, 10, 10, 10, 30, 50, 70, 90, 90, 90, 90], x = 5, sl = (I[x + 1] - I[x - 1]) / 2, rg = Math.max(...I.slice(x - 3, x + 4)) - Math.min(...I.slice(x - 3, x + 4));
    const c = I.map((_, i) => ST === 1 && Math.abs(i - x) <= 1 ? '#1d4e89' : ST >= 2 && Math.abs(i - x) <= 3 ? '#c2410c' : '#cfcfcc');
    return `<div><div class="lbl">Un contour après le flou : la marche devient une rampe</div><div style="display:flex;justify-content:center">${BARS(I, { W: 1300, H: 240, max: 100, c, fmt: v => v, an: ST === 0 })}</div></div>
    <div class="cols2">
      ${S(1, `<div class="box b"><p class="b">Sobel lit ${K('3')} px : pente ${K(`= (70-30)/2 = ${sl}`)}</p></div>`)}
      ${S(2, `<div class="box o"><p class="o">Le tropical lit ${K('7')} px : ${K(`\\max - \\min = 90 - 10 = ${rg}`)}</p></div>`)}
    </div>
    ${S(3, `<p style="text-align:center">Les contours faibles dépassent le seuil → ${MK(`rappel ${K('0{,}887 \\to 0{,}931')}`)} <span class="sm">(${K('\\tau = 2')}, pondéré). Le rôle des poids est plausible, mais non isolé.</span></p>`)}`;
  }
},

// H1.7 Limites et verdict
{
  p: H1, t: 'Limites et verdict', g: 'Mesuré', n: 2,
  note: 'Être honnête : images favorables, plus de paramètres, seuil au bord de la grille, direction de Sobel, appariement simplifié, un seul tirage. Verdict : H1 soutenue, mais seulement sur images synthétiques.',
  h: () => `<div class="cols2" style="align-items:start">
    <div>
      <div class="lbl r" style="margin-bottom:10px">Ce qui limite la conclusion</div>
      <table class="t" style="font-size:27px">
        ${[['Images favorables', 'formes nettes, idéales pour max − min'], ['5 paramètres contre 2', 'le pondéré a plus de liberté'], ['Seuil au bord', '0,02 = plus petite valeur testée'], ['Direction de Sobel', 'l’amincissement n’est pas 100 % tropical'], ['Appariement simplifié', 'plusieurs-pour-un, pas celui de BSDS'], ['Un seul tirage', 'graines fixes, pas de répétition']].map(r => `<tr><td><b>${r[0]}</b></td><td class="sm" style="font-size:24px">${r[1]}</td></tr>`).join('')}
      </table>
    </div>
    <div style="display:flex;flex-direction:column;gap:36px;padding-top:20px">
      ${S(1, `<div><div class="lbl">Ce qu’on retient</div><p style="margin-top:8px">Le tropical <b class="o">pondéré</b> bat Sobel de ${MK(K('\\Delta F \\approx +0{,}03'))}, aux deux tolérances. Le gain vient du <b>rappel</b> et des <b>poids</b>.</p></div>`)}
      ${S(2, VERDICT('H1 soutenue', 'ok', 'sur images synthétiques seulement : sur photos réelles (BSDS500), l’article de référence trouve un résultat mitigé'))}
    </div>
  </div>`
}
);
