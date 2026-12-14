const H1 = 'H1 · Précision';

SL.push(
// 8. Protocole et données synthétiques
{
  p: H1, t: 'Protocole et données synthétiques', n: 5,
  note: 'On compare Sobel 3×3, tropical plat 3×3 et pondéré 7×7 sur des images 128×128 fabriquées couche par couche. Paramètres réglés sur 40 images, figés par un cadenas avant le test sur 100 images.',
  h: () => `<div class="cols2n">
    <div style="display:flex;justify-content:center"><canvas class="cs" data-s="${Math.min(ST, 4)}" style="width:520px;height:520px;border:2px solid #d7dfec;border-radius:12px"></canvas></div>
    <div style="display:flex;flex-direction:column;gap:18px">
      <div class="eq o">${K(T`\Delta F = F_{\text{trop}} - F_{\text{Sobel}}`)} <span class="sm">(${K('\\mathrm{IC}_{95\\%} > 0')})</span></div>
      ${[`Fond ${K('128\\times 128')}`, '+ 4 formes (vérité exacte)', '+ Rampe d’éclairage', `+ Flou ${K('0{,}8\\text{ px}')}`, `+ Bruit ${K('\\sigma \\in [4\\,;\\, 24]')}`].map((x, i) => S(i, `<p>${x}</p>`)).join('')}
      ${S(5, `<div class="box"><p><b>40</b> réglage (grille + motifs) → 🔒 figés → <b>100</b> test (${K('\\tau = 4{,}3')} puis ${K('2\\text{ px}')})</p></div>`)}
    </div>
  </div>`
},

// 9. Théorie : pente, bruit et stabilité
{
  p: H1, t: 'Théorie : pente, bruit et stabilité', g: 'Démontré', n: 3,
  note: 'Sur une pente, TG₀ mesure la norme 1 multipliée par 2r. Sans lissage, il est plus sensible au bruit que Sobel. Les deux sont stables face aux perturbations bornées.',
  h: () => `<div class="cols3">
    <div class="box o" style="min-height:380px;display:flex;flex-direction:column;justify-content:space-between">
      <p><b>(a) Pente</b></p>
      <div class="eq" style="font-size:28px">${K(T`\mathrm{TG}_0=2r\|g\|_1`)}<br>${K(T`G_S=\|g\|_2`)}</div>
      <p class="sm">${K('10\\ /\\ 30')} vs ${K('3{,}61')}</p>
    </div>
    ${S(1, `<div class="box b" style="min-height:380px;display:flex;flex-direction:column;justify-content:space-between">
      <p><b>(b) Bruit pur</b></p>
      ${BARS([2.97, 0.543], { W: 440, H: 185, max: 3.3, c: ['#d9730d', '#1f5fa8'], l: ['TG₀/σ', 'Gₛ/σ'], fmt: x => fr(x, 2) })}
      <p class="sm">Contour/bruit : ${K('0{,}34')} vs ${K('0{,}92\\,h/\\sigma')}</p>
    </div>`)}
    ${S(2, `<div class="box" style="min-height:380px;display:flex;flex-direction:column;justify-content:space-between">
      <p><b>(c) Stabilité</b></p>
      <div class="eq" style="font-size:28px">${K(T`|\Delta \mathrm{TG}|\le 2\|I-J\|_\infty`)}</div>
      ${S(3, `<p class="sm">Sobel ${TAG('Complément')} : ${K(T`\le \tfrac{\sqrt5}{2}\|I-J\|_\infty`)}</p>`)}
    </div>`)}
  </div>`
},

// 10. Résultats et bootstrap
{
  p: H1, t: 'Résultats et bootstrap (2000 tirages)', g: 'Mesuré', n: 3,
  note: 'Le pondéré gagne aux deux tolérances avec des IC excluant 0 (2000 tirages bootstrap). Attention au plat à τ = 2 sous fort bruit : −0,002.',
  h: () => {
    const c = ['#1f5fa8', '#f0a860', '#d9730d'], l = ['Sobel', 'plat', 'pondéré'], o = () => ({ W: 760, H: 195, min: .9, max: 1, c, l, fmt: x => fr(x, 3) });
    return `<div class="cols2">
      ${S(1, `<div><p class="sm">${K('\\tau = 4{,}3\\text{ px}')}</p>` + BARS(RES.h1.f43, o()) + '</div>')}
      ${S(2, `<div><p class="sm">${K('\\tau = 2\\text{ px}')}</p>` + BARS(RES.h1.f2, o()) + '</div>')}
    </div>
    ${S(3, '<div>' + INT(RES.h1.df, { W: 1450, L: 360, min: 0, max: .05, ref: 0, d: 3, ticks: [0, .02, .04] }) + `<p class="sm r" style="text-align:center">Plat, ${K('\\tau = 2')}, bruit ${K('\\ge 14')} : ${K('\\Delta F = -0{,}002\\ [-0{,}016\\,;\\,+0{,}012]')}</p></div>`)}`;
  }
},

// 11. D'où vient le gain ?
{
  p: H1, t: 'D’où vient le gain ?', g: 'Mesuré', n: 3,
  note: 'Après lissage, un saut devient une rampe : Sobel lit la pente locale, tandis que le tropical cumule la variation sur 7 px, ce qui augmente le rappel de 0,887 à 0,931.',
  h: () => {
    const I = [10, 10, 10, 10, 30, 50, 70, 90, 90, 90, 90], x = 5, sl = (I[x + 1] - I[x - 1]) / 2, rg = Math.max(...I.slice(x - 3, x + 4)) - Math.min(...I.slice(x - 3, x + 4));
    const c = I.map((_, i) => ST === 1 && Math.abs(i - x) <= 1 ? '#1f5fa8' : ST >= 2 && Math.abs(i - x) <= 3 ? '#d9730d' : '#cbd5e1');
    return `<div style="display:flex;justify-content:center">${BARS(I, { W: 1200, H: 250, max: 100, c, fmt: v => v })}</div>
    <div class="cols2">
      ${S(1, `<div class="box b"><p class="b">Sobel (${K('3\\text{ px}')}) : pente = ${K(`${sl}`)}</p></div>`)}
      ${S(2, `<div class="box o"><p class="o">Tropical (${K('7\\text{ px}')}) : variation cumulée = ${K(`${rg}`)}</p></div>`)}
    </div>
    ${S(3, `<p style="text-align:center">Rappel : ${K('0{,}887 \\to 0{,}931')} (${K('\\tau = 2')}, pondéré) · rôle des poids plausible, non isolé</p>`)}`;
  }
},

// 12. Limites et verdict
{
  p: H1, t: 'Limites et verdict', g: 'Mesuré', n: 2,
  note: 'H1 est soutenue sur synthétique, avec des limites franches : 5 paramètres contre 2, seuil au bord de la grille et direction de Sobel.',
  h: () => `<div class="cols2">
    ${S(1, `<div class="box r"><p>Images favorables · 5 paramètres contre 2 · seuil au bord · direction de Sobel · appariement simplifié · un seul tirage</p></div>`)}
    ${S(2, '<div style="text-align:center"><div class="stamp">Soutenue</div><p class="sm" style="margin-top:18px">sur images synthétiques</p></div>')}
  </div>`
}
);
