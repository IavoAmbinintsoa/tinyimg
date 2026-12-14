const B = 'Bilan';

const QR_BOX = () => {
  const s = 21, cell = 9;
  const finder = (x, y) => (x < 7 && y < 7) || (x >= s - 7 && y < 7) || (x < 7 && y >= s - 7);
  const inF = (x, y, fx, fy) => {
    const dx = x - fx, dy = y - fy;
    return dx === 0 || dx === 6 || dy === 0 || dy === 6 || (dx >= 2 && dx <= 4 && dy >= 2 && dy <= 4);
  };
  let rects = '';
  for (let y = 0; y < s; y++)
    for (let x = 0; x < s; x++) {
      let on = false;
      if (x < 7 && y < 7) on = inF(x, y, 0, 0);
      else if (x >= s - 7 && y < 7) on = inF(x, y, s - 7, 0);
      else if (x < 7 && y >= s - 7) on = inF(x, y, 0, s - 7);
      else if (!finder(x, y)) on = ((x * 37 + y * 53 + x * y * 13) % 7) < 3;
      if (on) rects += `<rect x="${x * cell}" y="${y * cell}" width="${cell}" height="${cell}" fill="#1b2a49"/>`;
    }
  return `<svg width="${s * cell}" height="${s * cell}" viewBox="0 0 ${s * cell} ${s * cell}" style="border:6px solid #fff;box-shadow:0 2px 10px rgba(0,0,0,.1)">${rects}</svg>`;
};

SL.push(
// 24. Trois réponses & croisement H1/H2/H3
{
  p: B, t: 'Trois réponses et croisement', n: 4,
  note: 'H1 soutenue sur synthétique, H2 non confirmée, H3 non détectée. L’écart H1/H3 a quatre causes non séparées, et le gain 7×7 de H1 se paie 8 à 23× en temps.',
  h: () => `${CARDS(true)}
  ${S(4, `<div class="box">
    <p>${TAG('Hypothèse')} <b>Pourquoi ${K('H_1 \\ne H_3')} ?</b> synthétique vs naturel · réglage séparé vs appris · pondéré ${K('7\\times 7')} absent de ${K('H_3')} · métriques différentes.</p>
  </div>`)}`
},

// 25. Code, perspectives et merci
{
  p: B, t: 'Code, perspectives et merci', n: 3,
  note: 'Tout est en C++17 (libjpeg, matio, HDF5 pour H3). Quatre suites : évaluateur officiel CSA++, direction tropicale, même nombre de paramètres, vectorisation H2. Merci !',
  h: () => `<div class="cols2w">
    <div style="display:flex;flex-direction:column;gap:22px">
      <div class="box b">
        <p><b>Perspectives :</b> évaluateur officiel CSA++ · direction tropicale · même nombre de paramètres · vectorisation ${K('H_2')}</p>
      </div>
      ${S(1, `<div>${['Image&lt;T&gt;', 'Sobel / Tropical', 'NMS', 'Bootstrap', 'Rég. log.'].map(x => `<span class="bk">${x}</span>`).join('')}</div>`)}
      ${S(2, `<p class="sm">C++17 · <code>github.com/IavoAmbinintsoa/tinyimg</code> (${K('H_3')} : libjpeg, matio, HDF5)</p>`)}
      ${S(3, '<p class="big2 r">Merci — Questions ?</p>')}
    </div>
    <div style="display:flex;flex-direction:column;align-items:center;gap:18px">
      <canvas class="cv" data-e="1" style="width:290px;height:365px;border:2px solid #d7dfec;border-radius:12px"></canvas>
      ${QR_BOX()}
    </div>
  </div>`
}
);
