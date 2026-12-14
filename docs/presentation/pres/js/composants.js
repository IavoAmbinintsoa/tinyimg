const SL = [];
// Une couleur par partie (structure) ; bleu = Sobel et orange = tropical restent réservés aux données
const PC = { 'Cadre commun': '#1f4e5f', 'H1 · Précision': '#c2410c', 'H2 · Coût de calcul': '#a16207', 'H3 · Apprentissage': '#2f6f4f', 'Bilan': '#7a1f2b', 'Annexe': '#55554f' };
const PT = { 'Cadre commun': '#e6eef0', 'H1 · Précision': '#fbeae1', 'H2 · Coût de calcul': '#f6eedb', 'H3 · Apprentissage': '#e5f0e9', 'Bilan': '#f4e4e6', 'Annexe': '#efefec' };
// Surligneur : un aplat qui se trace derrière les mots importants
const MK = (t, c = '') => `<span class="mk ${c}">${t}</span>`;
let ST = 0;

const fr = (x, d = 4) => (+x.toFixed(d)).toString().replace('.', ',').replace('-', '−');
const esc = s => s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
const K = t => `<span data-k="${t.replace(/"/g, '&quot;')}"></span>`;
const TAG = k => `<span class="pill ${{Démontré:'dm',Mesuré:'ms',Hypothèse:'hy',Complément:'cp'}[k]}">${k}</span>`;
const S = (n, h, c = '') => ST >= n ? `<div class="${c} ${ST === n ? 'in' : ''}">${h}</div>` : '';
const OP = (txt, t) => `<span class="op-tag op-${t}">${txt}</span>`;

const sob = p => {
  const k = [[-1, 0, 1], [-2, 0, 2], [-1, 0, 1]];
  let x = 0, y = 0;
  for (let i = 0; i < 3; i++)
    for (let j = 0; j < 3; j++) { x += k[i][j] * p[i][j]; y += k[j][i] * p[i][j]; }
  x /= 8; y /= 8;
  return { gx: x, gy: y, g: Math.hypot(x, y) };
};

const roberts = p => {
  const gx = p[0][0] - p[1][1], gy = p[0][1] - p[1][0];
  return { gx, gy, g: Math.hypot(gx, gy) };
};

const tg = (p, u) => {
  const r = (p.length - 1) / 2;
  let d = -1e18, e = 1e18;
  for (let dy = -r; dy <= r; dy++)
    for (let dx = -r; dx <= r; dx++) {
      const b = u[Math.abs(dx)] + u[Math.abs(dy)];
      if (b <= OFF) continue;
      const v = p[r + dy][r + dx];
      d = Math.max(d, v + b); e = Math.min(e, v - b);
    }
  return { d, e, tg: d - e };
};

const tg1 = (s, x, u) => {
  let d = -1e18, e = 1e18;
  for (let y = -(u.length - 1); y < u.length; y++) {
    d = Math.max(d, s[x - y] + u[Math.abs(y)]);
    e = Math.min(e, s[x + y] - u[Math.abs(y)]);
  }
  return { d, e, tg: d - e };
};

const thin = a => a.map((m, i) => m >= (a[i + 1] ?? 0) && m >= (a[i - 1] ?? 0) ? m : 0);

console.assert(sob(P.A).gx === 40 && tg(P.A, [0, 0]).tg === 80, 'patch A');
console.assert(Math.abs(sob(P.B).g - Math.hypot(20, 20)) < 1e-9 && tg(P.B, [0, 0]).tg === 80, 'patch B');
console.assert(sob(P.C).g === 0 && tg(P.C, [0, 0]).tg === 80, 'patch C');
{ const t = tg1(SIG, 3, UW); console.assert(t.d === 88 && t.e === 10, 'signal 1D'); }
console.assert(thin(PROF).join() === '0,0,40,0,0', 'amincissement');

const GRAY = v => { const L = Math.round(30 + v * 0.62); return `background:hsl(40 4% ${L}%);color:${L < 58 ? '#fff' : '#161616'}`; };
const GRID = (p, f = () => '', cls = '') =>
  `<table class="g ${cls}">${p.map((r, i) => `<tr>${r.map((v, j) => {
    const st = typeof v === 'number' ? GRAY(v) : 'background:#f4f4f2';
    return `<td class="${f(i, j)}" style="${st};--d:${i + j}">${v}</td>`;
  }).join('')}</tr>`).join('')}</table>`;

const MAT = (M, f = () => '', cls = 'mg') =>
  `<div class="${cls}"><table class="g">${M.map((r, i) => `<tr>${r.map((v, j) => {
    const st = f(i, j, v), empty = v === null || v === undefined;
    const bg = st.includes('cur') || st.includes('done') ? '' : (empty ? '' : (typeof v === 'number' ? GRAY(Math.max(0, Math.min(100, v))) : ''));
    return `<td class="${st} ${empty ? 'empty' : ''}" style="${bg};--d:${i + j}">${empty ? '·' : v}</td>`;
  }).join('')}</tr>`).join('')}</table></div>`;

// Rend les formules $...$ en KaTeX et garde l'indentation + commentaires + badges d'opérations
const renderPseudo = raw => {
  const m = raw.match(/^(\s*)(.*)$/);
  const indent = m[1].length;
  let body = m[2];
  let comment = '';
  const cmIdx = body.indexOf('//');
  if (cmIdx !== -1) {
    comment = `<span style="color:#66665f;font-size:20px;margin-left:14px">${esc(body.slice(cmIdx))}</span>`;
    body = body.slice(0, cmIdx).trimEnd();
  }
  const parts = body.split(/(\$[^$]+\$)/g).map(seg =>
    seg.startsWith('$') && seg.endsWith('$') ? K(seg.slice(1, -1)) : `<span>${esc(seg)}</span>`
  ).join('');
  return `<span style="padding-left:${indent * 16}px">${parts}${comment}</span>`;
};

const CODE = (lines, hl = [], badges = {}, opts = {}) =>
  `<div>${opts.cap ? `<div class="code-cap">${opts.cap}</div>` : ''}<div class="code ${opts.sm ? 'sm-c' : ''}">${lines.map((l, i) => {
    const isH = hl.includes(i);
    const c = isH ? (typeof opts.cls === 'function' ? opts.cls(i) : (opts.cls || 'hl')) : '';
    const b = badges[i] ? `<span>${badges[i]}</span>` : '';
    return `<div class="ln ${c}">${renderPseudo(l)}${b}</div>`;
  }).join('')}</div></div>`;

const BARS = (v, o = {}) => {
  const W = o.W || 820, H = o.H || 210, mx = o.max ?? Math.max(...v), mn = o.min || 0, bw = W / v.length;
  return `<svg class="${o.an ? 'an' : ''}" width="${W}" height="${H + 85}" viewBox="0 0 ${W} ${H + 85}"><g transform="translate(0,34)">` +
    v.map((x, i) => {
      const lb = `<text x="${i * bw + bw / 2}" y="${H + 36}" text-anchor="middle" font-size="22" font-family="LMS,Helvetica Neue,Arial,sans-serif" fill="#55554f">${(o.l || [])[i] ?? ''}</text>`;
      if (x == null) return lb;
      const h = Math.max(0, (x - mn) / (mx - mn) * H), dl = `style="animation-delay:${(o.d0 || 0) + i * 0.09}s"`;
      return `<rect class="bv" ${dl} x="${i * bw + 12}" y="${H - h}" width="${bw - 24}" height="${h}" fill="${(o.c || [])[i] || '#9b9b96'}" ${o.hl === i ? 'stroke="#161616" stroke-width="5"' : ''}/><text class="bl" style="animation-delay:${(o.d0 || 0) + .5 + i * 0.09}s" x="${i * bw + bw / 2}" y="${H - h - 10}" text-anchor="middle" font-size="24" font-weight="600" font-family="LMS,Helvetica Neue,Arial,sans-serif" fill="#161616" ${o.an && !o.nocnt ? `data-to="${x}" data-dg="${o.dg ?? (Number.isInteger(x) ? 0 : 2)}"` : ''}>${o.fmt ? o.fmt(x) : x}</text>` + lb;
    }).join('') +
    `<line x1="0" x2="${W}" y1="${H}" y2="${H}" stroke="#161616" stroke-width="2"/></g></svg>`;
};

const INT = (it, o) => {
  const W = o.W || 1320, L = o.L || 390, X = v => L + (v - o.min) / (o.max - o.min) * (W - L - 55), H = it.length * 64 + 54;
  return `<svg class="${o.an ? 'an' : ''}" width="${W}" height="${H}" viewBox="0 0 ${W} ${H}" font-family="LMS,Helvetica Neue,Arial,sans-serif"><line x1="${X(o.ref)}" x2="${X(o.ref)}" y1="6" y2="${H - 42}" stroke="#161616" stroke-width="2" stroke-dasharray="6 6"/>` +
    it.map((d, i) => `<text x="${L - 20}" y="${i * 64 + 41}" text-anchor="end" font-size="24" fill="#161616">${d.l}</text><line class="iv" style="animation-delay:${.15 + i * .15}s" x1="${X(d.lo)}" x2="${X(d.hi)}" y1="${i * 64 + 32}" y2="${i * 64 + 32}" stroke="${d.c}" stroke-width="10"/>` +
      `<line class="iv" style="animation-delay:${.15 + i * .15}s" x1="${X(d.lo)}" x2="${X(d.lo)}" y1="${i * 64 + 20}" y2="${i * 64 + 44}" stroke="${d.c}" stroke-width="3"/><line class="iv" style="animation-delay:${.15 + i * .15}s" x1="${X(d.hi)}" x2="${X(d.hi)}" y1="${i * 64 + 20}" y2="${i * 64 + 44}" stroke="${d.c}" stroke-width="3"/>` +
      (d.m != null ? `<rect class="ip" style="animation-delay:${.6 + i * .15}s;transform-box:fill-box;transform-origin:center" x="${X(d.m) - 9}" y="${i * 64 + 23}" width="18" height="18" fill="#fff" stroke="${d.c}" stroke-width="4"/>` : '')).join('') +
    (o.ticks || [o.min, o.ref, o.max]).map(v => `<text x="${X(v)}" y="${H - 10}" text-anchor="middle" font-size="21" fill="#55554f">${fr(v, o.d ?? 2)}</text>`).join('') +
    `</svg>`;
};

const PLOT_DERIV = h => {
  const W = 680, H = 370, X = x => 60 + x * 120, Y = y => 320 - y * 55;
  const f = x => 0.45 * x * x + 0.5;
  let pts = [];
  for (let x = 0; x <= 4.6; x += 0.1) pts.push(`${X(x).toFixed(1)},${Y(f(x)).toFixed(1)}`);
  const x0 = 1.8, x1 = x0 + h, y0 = f(x0), y1 = f(x1), slope = (y1 - y0) / h;
  return `<svg width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">
    <rect x="40" y="16" width="610" height="330" fill="#fafaf9" stroke="#cfcfcc" rx="8"/>
    <polyline fill="none" stroke="#161616" stroke-width="4" points="${pts.join(' ')}"/>
    <line x1="${X(0.6)}" y1="${Y(y0 + slope * (0.6 - x0))}" x2="${X(4.2)}" y2="${Y(y0 + slope * (4.2 - x0))}" stroke="#c2410c" stroke-width="3.5"/>
    <circle cx="${X(x0)}" cy="${Y(y0)}" r="7" fill="#1d4e89"/>
    <circle cx="${X(x1)}" cy="${Y(y1)}" r="7" fill="#7a1f2b"/>
    <text x="${(X(x0) + X(x1)) / 2}" y="${Y(y0) + 28}" text-anchor="middle" font-size="22" font-weight="700" fill="#7a1f2b">h = ${fr(h, 1)}${h === 1 ? ' px (bloqué)' : ''}</text>
  </svg>`;
};

const PLOT_DIR = alphaDeg => {
  const W = 560, H = 380, cx = 250, cy = 210, R = 135, gDeg = -30, vDeg = gDeg + alphaDeg;
  const rad = d => d * Math.PI / 180;
  const gx = cx + R * Math.cos(rad(gDeg)), gy = cy + R * Math.sin(rad(gDeg));
  const vx = cx + R * Math.cos(rad(vDeg)), vy = cy + R * Math.sin(rad(vDeg));
  const c1x = cx + 140 * Math.cos(rad(gDeg + 90)), c1y = cy + 140 * Math.sin(rad(gDeg + 90));
  const c2x = cx - 140 * Math.cos(rad(gDeg + 90)), c2y = cy - 140 * Math.sin(rad(gDeg + 90));
  return `<svg width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">
    <rect x="10" y="10" width="540" height="360" fill="#fafaf9" stroke="#cfcfcc" rx="8"/>
    <line x1="${c1x}" y1="${c1y}" x2="${c2x}" y2="${c2y}" stroke="#7a1f2b" stroke-width="4" stroke-dasharray="10 6"/>
    <line x1="${cx}" y1="${cy}" x2="${gx}" y2="${gy}" stroke="#1d4e89" stroke-width="6" stroke-linecap="round"/>
    <text x="${gx + 10}" y="${gy - 8}" font-size="22" fill="#1d4e89" font-weight="700">∇I (θ)</text>
    <line x1="${cx}" y1="${cy}" x2="${vx}" y2="${vy}" stroke="#c2410c" stroke-width="5" stroke-linecap="round"/>
    <text x="${vx + 10}" y="${vy + 20}" font-size="22" fill="#c2410c" font-weight="700">v (cos α = ${fr(Math.cos(rad(alphaDeg)), 2)})</text>
  </svg>`;
};

const PLOT_RHO = (curTheta = null) => {
  const W = 680, H = 290, padL = 62, padR = 24, padT = 22, padB = 42;
  const pw = W - padL - padR, ph = H - padT - padB;
  const X = deg => padL + (deg / 90) * pw, Y = val => padT + (1 - (val - 0.8) / 2.2) * ph;
  let pts = [];
  for (let deg = 0; deg <= 90; deg += 2) {
    const r = deg * Math.PI / 180;
    pts.push(`${X(deg).toFixed(1)},${Y(2 * (Math.abs(Math.cos(r)) + Math.abs(Math.sin(r)))).toFixed(1)}`);
  }
  const y1 = Y(1), y2 = Y(2), y2s = Y(2 * Math.SQRT2);
  let mk = '';
  if (curTheta !== null) {
    const r = curTheta * Math.PI / 180, rho = 2 * (Math.abs(Math.cos(r)) + Math.abs(Math.sin(r)));
    mk = `<line x1="${X(curTheta)}" x2="${X(curTheta)}" y1="${y1}" y2="${Y(rho)}" stroke="#7a1f2b" stroke-width="2.5" stroke-dasharray="5 4"/>
      <circle cx="${X(curTheta)}" cy="${Y(rho)}" r="8" fill="#c2410c" stroke="#fff" stroke-width="2"/>
      <text x="${X(curTheta) + (curTheta > 65 ? -10 : 12)}" y="${Y(rho) - 10}" text-anchor="${curTheta > 65 ? 'end' : 'start'}" font-size="20" font-weight="700" fill="#7a1f2b">${curTheta}° : ${fr(rho, 2)}</text>`;
  }
  return `<svg width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">
    <rect x="${padL}" y="${padT}" width="${pw}" height="${ph}" fill="#fafaf9" stroke="#cfcfcc"/>
    <line x1="${padL}" x2="${padL + pw}" y1="${y2s}" y2="${y2s}" stroke="#e6e6e3" stroke-dasharray="6 4"/>
    <line x1="${padL}" x2="${padL + pw}" y1="${y2}" y2="${y2}" stroke="#e6e6e3" stroke-dasharray="6 4"/>
    <line x1="${padL}" x2="${padL + pw}" y1="${y1}" y2="${y1}" stroke="#1d4e89" stroke-width="4"/>
    <polyline fill="none" stroke="#c2410c" stroke-width="4.5" stroke-dasharray="10 6" points="${pts.join(' ')}"/>
    ${[0, 30, 45, 60, 90].map(d => `<text x="${X(d)}" y="${H - 12}" text-anchor="middle" font-size="18" fill="#55554f">${d}°</text>`).join('')}
    <text x="${padL - 10}" y="${y1 + 6}" text-anchor="end" font-size="19" fill="#1d4e89" font-weight="700">1</text>
    <text x="${padL - 10}" y="${y2 + 6}" text-anchor="end" font-size="19" fill="#c2410c" font-weight="700">2</text>
    <text x="${padL - 10}" y="${y2s + 6}" text-anchor="end" font-size="19" fill="#c2410c" font-weight="700">2√2</text>
    ${mk}
  </svg>`;
};

const PLOT_STD = aligned => {
  const W = 680, H = 220;
  const bell = (cx, sx, h, col) => {
    let pts = [];
    for (let x = 20; x <= W - 20; x += 6) {
      const z = (x - cx) / sx;
      pts.push(`${x},${H - 34 - h * Math.exp(-0.5 * z * z)}`);
    }
    return `<polyline fill="none" stroke="${col}" stroke-width="5" points="${pts.join(' ')}"/>`;
  };
  return `<svg width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">
    <rect x="10" y="10" width="${W - 20}" height="${H - 20}" fill="#fafaf9" stroke="#cfcfcc" rx="8"/>
    <line x1="20" x2="${W - 20}" y1="${H - 34}" y2="${H - 34}" stroke="#9b9b96"/>
    ${aligned ? bell(340, 75, 145, '#1d4e89') + bell(340, 75, 145, '#c2410c').replace('stroke-width="5"', 'stroke-width="5" stroke-dasharray="10 6"')
      : bell(180, 45, 145, '#1d4e89') + bell(470, 95, 95, '#c2410c')}
    <text x="340" y="${H - 10}" text-anchor="middle" font-size="18" fill="#55554f">${aligned ? 'Après (x − μ) / s : échelles alignées (1/8 effacé)' : 'Avant standardisation : échelles différentes'}</text>
  </svg>`;
};

const PLOT_PROFILES = showLine => {
  const stepS = [0, 0, .5, .5, 0, 0], stepT = [0, 0, 1, 1, 0, 0];
  const lineS = [0, .5, 0, .5, 0], lineT = [0, 1, 1, 1, 0];
  const draw = (arrS, arrT, title) => {
    const W = 540, H = 260;
    const pt = a => a.map((v, i) => `${20 + i * (W - 40) / (a.length - 1)},${H - 35 - v * 170}`).join(' ');
    return `<svg width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">
      <rect x="10" y="10" width="${W - 20}" height="${H - 20}" fill="#fafaf9" stroke="#cfcfcc" rx="6"/>
      <text x="26" y="36" font-size="22" font-weight="700" fill="#161616">${title}</text>
      <polyline fill="none" stroke="#1d4e89" stroke-width="5" points="${pt(arrS)}"/>
      <polyline fill="none" stroke="#c2410c" stroke-width="5" stroke-dasharray="10 6" points="${pt(arrT)}"/>
    </svg>`;
  };
  return `<div class="cols2">${draw(stepS, stepT, 'Marche de hauteur h')}${showLine ? draw(lineS, lineT, 'Ligne d’1 px (Sobel = 0 au centre)') : ''}</div>`;
};

const BITSHIFT = (val, shifted) => {
  const bits = Array.from({ length: 8 }, (_, k) => (val >> (7 - k)) & 1);
  const res = (val << 1) & 0xff, rbits = Array.from({ length: 8 }, (_, k) => (res >> (7 - k)) & 1);
  const row = (arr, isAfter) => `<div class="bit-row">` +
    arr.map((b, k) => `<div class="bit-box ${isAfter && k === 7 ? 'new0' : (b ? 'one' : 'zero') + (isAfter ? ' slide' : '')}"><span>${b}</span><span class="bit-idx">${K(`2^{${7 - k}}`)}</span></div>`).join('') +
    `<div style="margin-left:16px;font-size:32px;color:${isAfter ? '#2e6b4f' : '#161616'}">${K(`= ${isAfter ? res : val}`)}</div></div>`;
  return `<div>${row(bits, false)}${shifted ? `<div style="margin:8px 0 6px 16px;font-size:24px;color:#7a1f2b">⬇ ${K('x \\ll 1')} (${K('\\times 2')} exact)</div>${row(rbits, true)}` : ''}</div>`;
};

const HYP = [
  ['1', 'Précision', 'Le tropical trouve-t-il les contours <i>plus précisément</i> que Sobel ?', 'Ronhy F. Rakotondrafara', 'Soutenue (synthétique)', 'dm'],
  ['2', 'Coût de calcul', 'Le tropical, sans multiplication, est-il <i>moins coûteux</i> que Sobel ?', 'Iavonirina A. Ramandiamanana', 'Non confirmée', 'no'],
  ['3', 'Apprentissage', 'Dans une chaîne <i>apprise</i>, le tropical fait-il mieux que Sobel ?', 'Mbolamamy S. Randriamihoatra', 'Aucune différence détectée', 'mid']
];
const HC = ['#c2410c', '#a16207', '#2f6f4f'];
const CARDS = v => `<div class="cards">${HYP.map((c, i) => S(i + 1, `<div class="card" style="--ac:${HC[i]}"><div class="hn">H<sub style="font-size:.5em">${c[0]}</sub></div><div class="ht">${c[1]}</div><div class="hq">${c[2]}</div><div class="hw">${c[3]}</div>${v ? `<div class="v ${c[5]}">${c[4]}</div>` : ''}</div>`)).join('')}</div>`;

// Verdict typographique : un mot, un trait qui se trace
const VERDICT = (w, cls, sub = '') => `<div class="verdict ${cls}"><span class="vl">Verdict</span><span class="vw"><span>${w}</span></span><span class="vu"></span>${sub ? `<span class="vs">${sub}</span>` : ''}</div>`;

// Compteur animé (s'incrémente de 0 à la valeur)
const CNT = (v, d = 3, an = true) => `<span class="num" ${an ? `data-to="${v}" data-dg="${d}"` : ''}>${fr(v, d)}</span>`;

// Plan de la soutenance
const PLAN = [
  ['Cadre commun', 'Contour, Sobel, algèbre max-plus, chaîne de traitement, mesure de qualité', 'Ensemble'],
  ['H1 · Précision', 'Le tropical trouve-t-il mieux les contours que Sobel ?', 'Ronhy'],
  ['H2 · Coût de calcul', 'Le tropical est-il moins cher à calculer que Sobel ?', 'Iavonirina'],
  ['H3 · Apprentissage', 'Le tropical aide-t-il un détecteur appris ?', 'Mbolamamy'],
  ['Bilan', 'Trois réponses, croisement et perspectives', 'Ensemble']
];
const AGENDA = (on = -1, k = 5) => `<div class="agenda ${on >= 0 ? 'focus' : ''}">${PLAN.slice(0, k).map((a, i) => `<div class="ag ${i === on ? 'on' : ''}" style="--ac:${Object.values(PC)[i]}"><span class="an">${i + 1}</span><div><div class="at">${a[0]}</div><div class="as">${a[1]}</div></div><span class="aw">${a[2]}</span></div>`).join('')}</div>`;

// Diapo de transition : numéro, titre, question, critère, orateur + champ de pixels animé
const TRANS = (s, nw, pc = '', fx = '') => `<div class="sl tr${nw}" style="${pc}">${fx}
  <div>
    <div class="tk">${s.k}</div>
    <span class="tn"><span>${s.num}</span></span>
    <div class="tt2"><span>${s.t}</span></div>
    <div class="trl"></div>
    <p class="tq">${s.q}</p>
    ${s.c ? `<p class="tc">${s.c}</p>` : ''}
    <p class="tw">${s.w}</p>
  </div>
  <div><canvas class="field" data-m="${s.m || 0}" width="48" height="48"></canvas><p class="cap">${s.cap || 'Gradient tropical max − min, fenêtre 3 × 3, calculé en direct'}</p></div>
</div>`;

// ---------- Animations « vivantes » sur canvas ----------
let ANIMS = [];
const stopAnims = () => { ANIMS.forEach(id => cancelAnimationFrame(id)); ANIMS = []; };
const STATIC = /static/.test(location.search);
const loop = f => { if (STATIC) { f(2.6); return; } const t0 = performance.now(); const k = { id: 0 }; const step = t => { f((t - t0) / 1000); k.id = requestAnimationFrame(step); ANIMS.push(k.id); }; k.id = requestAnimationFrame(step); ANIMS.push(k.id); };

// Image synthétique : fond, disque, carré tourné, petit disque, rampe et bruit fixe
const sceneImg = (N, t = 0) => {
  const I = new Float32Array(N * N);
  let seed = 11; const rnd = () => (seed = (seed * 1664525 + 1013904223) >>> 0) / 4294967296;
  const cx = N * (.62 + .08 * Math.cos(t * .7)), cy = N * (.6 + .08 * Math.sin(t * .9)), a = .5 + t * .25;
  for (let y = 0; y < N; y++) for (let x = 0; x < N; x++) {
    let v = 120 + 30 * (x / N);
    const u = (x - N * .32) * Math.cos(a) + (y - N * .34) * Math.sin(a), w = -(x - N * .32) * Math.sin(a) + (y - N * .34) * Math.cos(a);
    if (Math.abs(u) < N * .17 && Math.abs(w) < N * .17) v = 205;
    if ((x - cx) ** 2 + (y - cy) ** 2 < (N * .22) ** 2) v = 45;
    if ((x - N * .8) ** 2 + (y - N * .22) ** 2 < (N * .1) ** 2) v = 235;
    I[y * N + x] = v + (rnd() - .5) * 18;
  }
  return I;
};
const tropGrad = (I, N) => {
  const G = new Float32Array(N * N);
  for (let y = 1; y < N - 1; y++) for (let x = 1; x < N - 1; x++) {
    let mx = -1e9, mn = 1e9;
    for (let dy = -1; dy <= 1; dy++) for (let dx = -1; dx <= 1; dx++) { const v = I[(y + dy) * N + x + dx]; if (v > mx) mx = v; if (v < mn) mn = v; }
    G[y * N + x] = mx - mn;
  }
  return G;
};

// Titre / bilan : une ligne de balayage transforme l'image en carte de contours
function liveScan(c) {
  const N = 128, g = c.getContext('2d'); c.width = c.height = N;
  const I = sceneImg(N), G = tropGrad(I, N), im = g.createImageData(N, N);
  loop(t => {
    const T = 7, p = (t % T) / T, s = p < .45 ? p / .45 : p < .55 ? 1 : p < .95 ? 1 - (p - .55) / .4 : 0;
    const xs = Math.round(s * N);
    for (let y = 0; y < N; y++) for (let x = 0; x < N; x++) {
      const k = y * N + x, o = k * 4;
      if (x < xs) { const e = G[k] > 60; im.data.set(e ? [194, 65, 12, 255] : [255, 255, 255, 255], o); }
      else { const v = I[k]; im.data.set([v, v, v * .98, 255], o); }
    }
    g.putImageData(im, 0, 0);
    if (xs > 0 && xs < N) { g.fillStyle = '#161616'; g.fillRect(xs, 0, 1, N); }
  });
}

// Transitions : la scène bouge, ses contours tropicaux sont recalculés à chaque image
function liveField(c) {
  const N = 48, g = c.getContext('2d'); c.width = c.height = N;
  const im = g.createImageData(N, N);
  loop(t => {
    const I = sceneImg(N, t), G = tropGrad(I, N), wx = 1 + Math.floor((t * 9) % (N - 2)), wy = 1 + Math.floor((t * 9 / (N - 2)) % (N - 2));
    for (let k = 0; k < N * N; k++) {
      const e = Math.min(1, G[k] / 120), v = 20 + I[k] * .14;
      im.data.set([v + e * (250 - v), v + e * (240 - v), v + e * (226 - v), 255], k * 4);
    }
    g.putImageData(im, 0, 0);
    g.strokeStyle = '#f6d7c3'; g.lineWidth = .4; g.strokeRect(wx - 1, wy - 1, 3, 3);
  });
}

// Exemple réel H1 : 5 vignettes découpées dans docs/h1/exemple.png
const EXI = new Image(); EXI.src = 'assets/exemple_h1.png';
const EXX = [0, 298, 596, 894, 1192];
function exPanel(c) {
  const k = +c.dataset.p, draw = () => { const g = c.getContext('2d'); c.width = c.height = 288; g.imageSmoothingEnabled = false; g.drawImage(EXI, EXX[k], 22, 288, 288, 0, 0, 288, 288); };
  EXI.complete ? draw() : EXI.addEventListener('load', draw, { once: true });
}

function synth(c, st) {
  if (st >= 4 && !c.dataset.live) { c.dataset.live = 1; let f = 0; loop(t => { const k = Math.floor(t * 12); if (k !== f) { f = k; synth(c, 3); grain(c, k); } }); return; }
  const g = c.getContext('2d');
  c.width = c.height = 128;
  g.fillStyle = '#8a8a8a'; g.fillRect(0, 0, 128, 128);
  if (st >= 1) {
    g.fillStyle = '#e0e0e0'; g.beginPath(); g.arc(40, 42, 22, 0, 7); g.fill();
    g.fillStyle = '#3c3c3c'; g.beginPath(); g.arc(86, 88, 24, 0, 7); g.fill();
    g.save(); g.translate(88, 38); g.rotate(.6); g.fillStyle = '#c4c4c4'; g.fillRect(-20, -14, 40, 28); g.restore();
    g.fillStyle = '#585858'; g.fillRect(24, 80, 30, 24);
  }
  if (st >= 2) {
    const gr = g.createLinearGradient(0, 0, 128, 0);
    gr.addColorStop(0, 'rgba(255,255,255,.18)'); gr.addColorStop(1, 'rgba(0,0,0,.18)');
    g.fillStyle = gr; g.fillRect(0, 0, 128, 128);
  }
  if (st >= 3) { g.filter = 'blur(0.8px)'; g.drawImage(c, 0, 0); g.filter = 'none'; }
  if (st >= 4) {
    grain(c, 7);
  }
}
function grain(c, seed) {
  const g = c.getContext('2d');
  {
    const d = g.getImageData(0, 0, 128, 128);
    let s = seed * 2654435761 >>> 0 || 7; const r = () => (s = (s * 1664525 + 1013904223) >>> 0) / 4294967296;
    for (let i = 0; i < d.data.length; i += 4) {
      const n = (r() + r() + r() - 1.5) * 28;
      for (let k = 0; k < 3; k++) d.data[i + k] += n;
    }
    g.putImageData(d, 0, 0);
  }
}

function post(r) {
  if (window.katex) r.querySelectorAll('[data-k]').forEach(e => katex.render(e.dataset.k, e, { throwOnError: false }));
  r.querySelectorAll('canvas.cs').forEach(c => synth(c, +c.dataset.s));
  r.querySelectorAll('canvas.scan').forEach(liveScan);
  r.querySelectorAll('canvas.field').forEach(liveField);
  r.querySelectorAll('canvas.exp').forEach(exPanel);
  r.querySelectorAll('[data-to]').forEach(e => {
    const to = +e.dataset.to, dg = +e.dataset.dg, t0 = performance.now() - (STATIC ? 5000 : 0);
    const f = t => { const p = Math.min(1, (t - t0) / 1100), q = 1 - Math.pow(1 - p, 3); e.textContent = fr(to * q, dg); if (p < 1) ANIMS.push(requestAnimationFrame(f)); };
    ANIMS.push(requestAnimationFrame(f));
  });
}
