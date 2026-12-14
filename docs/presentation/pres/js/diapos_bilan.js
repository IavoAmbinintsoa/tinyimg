const B = 'Bilan';

SL.push(
// Transition bilan
{
  p: B, t: 'Bilan', tr: 1, k: 'Partie 5 sur 5', num: '5',
  q: 'Alors, faut-il remplacer Sobel par le gradient tropical ?',
  c: 'Trois réponses · pourquoi elles diffèrent · ce qu’il reste à faire',
  w: 'Présenté par l’équipe',
  note: 'On rassemble les trois réponses.',
  h: () => ''
},

// Trois réponses & croisement H1/H2/H3
{
  p: B, t: 'Trois réponses face à Sobel', n: 4,
  note: 'H1 soutenue sur synthétique, H2 non confirmée, H3 aucune différence détectée. L’écart H1/H3 a quatre causes non séparées, et le gain 7×7 de H1 se paie 8 à 23 fois en temps.',
  h: () => `${CARDS(true)}
  ${S(4, `<div class="box">
    <p>${TAG('Hypothèse')} <b>Pourquoi H1 et H3 divergent ?</b> Images synthétiques contre naturelles · réglage séparé contre appris · pondéré ${K('7\\times 7')} absent de ${K('H_3')} · métriques différentes.</p>
  </div>`)}`
},

// Code, perspectives et merci
{
  p: B, t: 'Perspectives', n: 3,
  note: 'Tout est en C++17. Quatre suites : évaluateur officiel CSA++, une direction tropicale pour l’amincissement, comparer à nombre de paramètres égal, vectoriser pour H2. Merci.',
  h: () => `<div class="cols2w">
    <div style="display:flex;flex-direction:column;gap:26px">
      <table class="t">
        <tr><th>Suite</th><th>Pour répondre à</th></tr>
        <tr><td>Évaluateur officiel CSA++</td><td class="sm">appariement simplifié (H1, H3)</td></tr>
        <tr><td>Direction tropicale</td><td class="sm">chaîne 100 % tropicale</td></tr>
        <tr><td>Même nombre de paramètres</td><td class="sm">5 contre 2 (H1)</td></tr>
        <tr><td>Vectorisation</td><td class="sm">temps mesurés (H2)</td></tr>
      </table>
      ${S(1, `<div><div class="lbl" style="margin-bottom:10px">Briques écrites en C++17</div>${['Image&lt;T&gt;', 'Sobel / Tropical', 'Amincissement', 'Bootstrap', 'Régression logistique'].map(x => `<span class="bk">${x}</span>`).join('')}</div>`)}
      ${S(2, `<p class="sm" style="font-family:var(--sans)">github.com/IavoAmbinintsoa/tinyimg</p>`)}
    </div>
    <div>
      ${S(3, `<div class="verdict mid" style="color:#161616"><span class="vl">Fin</span><span class="vw"><span>Merci.</span></span><span class="vu"></span><span class="vs">Questions ?</span></div>`)}
      ${S(3, '<canvas class="scan" style="width:100%;max-width:520px;aspect-ratio:1;border:1px solid #d4d4d0;margin-top:34px"></canvas>')}
    </div>
  </div>`
}
);
