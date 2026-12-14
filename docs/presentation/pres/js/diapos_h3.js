const H3 = 'H3 · Apprentissage';

SL.push(
// Transition H3
{
  p: H3, t: 'Apprentissage', tr: 1, k: 'Partie 4 sur 5 · Hypothèse H3', num: '4',
  q: 'Dans un détecteur appris sur photos réelles, le gradient tropical fait-il mieux que Sobel ?',
  c: 'Critère : même chaîne apprise (régression logistique) sur <b>BSDS500</b>, seul l’opérateur change ; ΔF et son intervalle de confiance.',
  w: 'Présenté par Mbolamamy S. Randriamihoatra',
  note: 'Annoncer H3 : on passe aux images naturelles et à un détecteur appris.',
  h: () => ''
},

// 19. La question et trois patchs (TG0 = 80)
{
  p: H3, t: T`La question et trois patchs (${K('\\mathrm{TG}_0 = 80')})`, g: 'Démontré', n: 3,
  note: 'Sobel 3×3 contre tropical plat 3×3 dans une chaîne apprise identique. Trois patchs ont exactement TG₀ = 80 mais des réponses Sobel de 40 à 0.',
  h: () => `<div class="chain">
    <div class="bx" style="font-size:23px">Flou ${K('G_\\sigma')}</div><span class="ar">→</span>
    <div class="bx b" style="font-size:23px">Sobel ${K('3\\times 3')}</div><span class="sm">vs</span><div class="bx o" style="font-size:23px">Plat ${K('3\\times 3')}</div><span class="ar">→</span>
    <div class="bx" style="font-size:23px">21 variables</div><span class="ar">→</span>
    <div class="bx g" style="font-size:23px">Rég. log. + NMS</div>
  </div>
  <div class="cols3" style="justify-items:center">
    ${['A', 'B', 'C'].map((k, i) => S(i + 1, `<div style="text-align:center">${GRID(P[k])}<p style="margin-top:14px"><span class="b">${K(`G_S = ${fr(sob(P[k]).g, 1)}`)}</span> · <span class="o">${K(`\\mathrm{TG}_0 = ${tg(P[k], [0, 0]).tg}`)}</span></p></div>`)).join('')}
  </div>`
},

// 20. Semi-normes, anisotropie et standardisation
{
  p: H3, t: 'Théorie : borne, anisotropie et standardisation', g: 'Démontré', n: 3,
  note: 'Sobel est borné par (√5/4)TG₀ sans borne inverse ; le rapport affine varie de 2 à 2√2 selon l’angle. La standardisation efface le facteur 1/8 mais pas la forme.',
  h: () => `<div class="cols2">
    <div style="display:flex;flex-direction:column;gap:14px">
      <div class="eq" style="font-size:28px">${K(T`0 \le G_S \le \frac{\sqrt{5}}{4}\,\mathrm{TG}_0`)} · ${K(T`\dim\ker = 7\text{ vs }1`)}</div>
      <p class="sm">${K(T`\frac{\mathrm{TG}_0}{G_S}=2(|\cos\theta|+|\sin\theta|)\in[2,\,2\sqrt2]`)}</p>
      ${PLOT_RHO([0, 20, 45, 70][ST])}
    </div>
    <div style="display:flex;flex-direction:column;gap:18px">
      <p>Standardisation ${K('z = (x - \\mu)/s')} :</p>
      ${PLOT_STD(ST >= 2)}
      ${S(3, `<div class="box"><p>Facteur ${K('\\tfrac{1}{8}')} effacé ; <b>forme et dépendance angulaire conservées</b>.</p></div>`)}
    </div>
  </div>`
},

// 21. BSDS500, modèle et métrique
{
  p: H3, t: 'BSDS500 : modèle et métrique locale', n: 3,
  note: '500 images naturelles (200/100/200) à annotateurs multiples. 21 variables alimentent une régression logistique L2 (Adam, 400 époques), évaluée par appariement biparti local.',
  h: () => `<div class="cols2">
    <div style="display:flex;flex-direction:column;gap:16px">
      <p><b>500</b> images (${K('200\\ /\\ 100\\ /\\ 200')}) · ${K('\\ge 3')} annotations = positif</p>
      <p class="sm"><b>21</b> variables (${K('6 \\times 3')} échelles + ${K('3')}) · rég. log. ${K('L_2')} · Adam (400 ép.)</p>
      ${S(1, `<div><svg width="620" height="230" viewBox="0 0 620 230"><rect x="8" y="8" width="604" height="214" fill="#fafaf9" stroke="#cfcfcc" rx="8"/><line x1="20" x2="600" y1="195" y2="195" stroke="#9b9b96"/><polyline fill="none" stroke="#2e6b4f" stroke-width="6" points="${Array.from({ length: 35 }, (_, k) => { const x = -5 + k * 0.3; return `${310 + x * 52},${195 - 160 / (1 + Math.exp(-x))}`; }).join(' ')}"/></svg><p class="xs">schéma : ${K('p(y=1|z)=\\sigma(b+w^\\top z)')} · seuil sur 25 val.</p></div>`)}
    </div>
    <div style="display:flex;flex-direction:column;gap:16px;align-items:center">
      ${S(2, `<svg width="580" height="280" viewBox="0 0 580 280">
        <rect x="8" y="8" width="564" height="264" fill="#fafaf9" stroke="#cfcfcc" rx="8"/>
        ${[70, 145, 220].map((y, i) => `<circle cx="140" cy="${y}" r="18" fill="#1d4e89"/><circle cx="440" cy="${y}" r="18" fill="#2e6b4f"/><line x1="158" y1="${y}" x2="422" y2="${[145, 70, 220][i]}" stroke="#161616" stroke-width="5"/>`).join('')}
        <text x="140" y="38" text-anchor="middle" font-size="22" font-weight="700" fill="#1d4e89">Prédits</text>
        <text x="440" y="38" text-anchor="middle" font-size="22" font-weight="700" fill="#2e6b4f">Annotés</text>
      </svg>`)}
      ${S(3, `<p class="sm">${K(T`\tau = 0{,}0075\sqrt{W^2+H^2}`)} · 10 000 tirages</p><p class="sm r">Métrique locale, pas l’évaluateur officiel CSA++</p>`)}
    </div>
  </div>`
},

// 22. Résultats H3 (sans temps)
{
  p: H3, t: 'Résultats sur BSDS500', g: 'Mesuré', n: 2,
  note: 'F vaut 0,4508 pour Sobel et 0,4495 pour le tropical. L’IC 95 % de ΔF touche 0.',
  h: () => {
    const r = RES.h3;
    return `<div class="cols2n">
      <table class="t">
        <tr><th></th><th class="b">Sobel</th><th class="o">Tropical</th></tr>
        <tr><td>${K('F')}</td><td><b>${fr(r.F[0])}</b></td><td><b>${fr(r.F[1])}</b></td></tr>
        <tr><td>${K('P')}</td><td>${fr(r.P[0])}</td><td>${fr(r.P[1])}</td></tr>
        <tr><td>${K('R')}</td><td>${fr(r.R[0])}</td><td>${fr(r.R[1])}</td></tr>
      </table>
      <div>
        ${S(1, `<p style="margin-bottom:14px">${K(`\\Delta F = ${fr(r.d[0])}`)} · ${K(`\\mathrm{IC}_{95\\%}\\ [${fr(r.d[1])}\\,;\\,${fr(r.d[2])}]`)}</p>` +
          INT([{ l: 'ΔF', lo: r.d[1], hi: r.d[2], m: r.d[0], c: '#c2410c' }], { W: 880, L: 180, min: -.003, max: .0006, ref: 0, d: 4, ticks: [-.003, 0, .0005], an: ST === 1 }))}
        ${S(2, '<p class="sm" style="margin-top:12px">L’intervalle touche 0.</p>')}
      </div>
    </div>`;
  }
},

// 23. Conclusion H3
{
  p: H3, t: T`Conclusion ${K('H_3')}`, g: 'Mesuré', n: 2,
  note: 'Aucune différence détectée, ce qui ne démontre pas l’équivalence : marge non gelée et classifieur linéaire.',
  h: () => `<div class="cols2">
    <div style="display:flex;flex-direction:column;gap:20px">
      <div class="big2">Aucune différence détectée</div>
      <p>Ce n’est pas une preuve d’équivalence : <s>équivalents</s></p>
      ${S(1, '<p class="sm">Marge non gelée · classifieur linéaire</p>')}
    </div>
    <div>${S(2, VERDICT('Aucune différence', 'mid', 'détectée entre tropical et Sobel sur BSDS500'))}</div>
  </div>`
}
);
