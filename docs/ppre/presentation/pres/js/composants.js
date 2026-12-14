const SL = [];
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

const GRID = (p, f = () => '', cls = '') =>
  `<table class="g ${cls}">${p.map((r, i) => `<tr>${r.map((v, j) => {
    const bg = typeof v === 'number' ? `hsl(215 32% ${Math.max(40, Math.min(94, 54 + v * 0.38))}%)` : '#f8fafc';
    return `<td class="${f(i, j)}" style="background:${bg}">${v}</td>`;
  }).join('')}</tr>`).join('')}</table>`;

const MAT = (M, f = () => '', cls = 'mg') =>
  `<div class="${cls}"><table class="g">${M.map((r, i) => `<tr>${r.map((v, j) => {
    const st = f(i, j, v), empty = v === null || v === undefined;
    const bg = st.includes('cur') || st.includes('done') ? '' : (empty ? '' : `background:hsl(215 28% ${Math.max(46, Math.min(93, 62 + (typeof v === 'number' ? v * 0.28 : 28)))}%)`);
    return `<td class="${st} ${empty ? 'empty' : ''}" style="${bg}">${empty ? '·' : v}</td>`;
  }).join('')}</tr>`).join('')}</table></div>`;

// Rend les formules $...$ en KaTeX et garde l'indentation + commentaires + badges d'opérations
const renderPseudo = raw => {
  const m = raw.match(/^(\s*)(.*)$/);
  const indent = m[1].length;
  let body = m[2];
  let comment = '';
  const cmIdx = body.indexOf('//');
  if (cmIdx !== -1) {
    comment = `<span style="color:#64748b;font-size:20px;margin-left:14px">${esc(body.slice(cmIdx))}</span>`;
    body = body.slice(0, cmIdx).trimEnd();
  }
  const parts = body.split(/(\$[^$]+\$)/g).map(seg =>
    seg.startsWith('$') && seg.endsWith('$') ? K(seg.slice(1, -1)) : `<span>${esc(seg)}</span>`
  ).join('');
  return `<span style="padding-left:${indent * 16}px">${parts}${comment}</span>`;
};

const CODE = (lines, hl = [], badges = {}, opts = {}) =>
  `<div class="code ${opts.sm ? 'sm-c' : ''}">${lines.map((l, i) => {
    const isH = hl.includes(i);
    const c = isH ? (typeof opts.cls === 'function' ? opts.cls(i) : (opts.cls || 'hl')) : '';
    const b = badges[i] ? `<span>${badges[i]}</span>` : '';
    return `<div class="ln ${c}">${renderPseudo(l)}${b}</div>`;
  }).join('')}</div>`;

const BARS = (v, o = {}) => {
  const W = o.W || 820, H = o.H || 210, mx = o.max ?? Math.max(...v), mn = o.min || 0, bw = W / v.length;
  return `<svg width="${W}" height="${H + 85}" viewBox="0 0 ${W} ${H + 85}"><g transform="translate(0,34)">` +
    v.map((x, i) => {
      const lb = `<text x="${i * bw + bw / 2}" y="${H + 34}" text-anchor="middle" font-size="22" fill="#475569">${(o.l || [])[i] ?? ''}</text>`;
      if (x == null) return lb;
      const h = Math.max(0, (x - mn) / (mx - mn) * H);
      return `<rect x="${i * bw + 12}" y="${H - h}" width="${bw - 24}" height="${h}" rx="4" fill="${(o.c || [])[i] || '#9aa5b8'}" ${o.hl === i ? 'stroke="#1b2a49" stroke-width="5"' : ''}/><text x="${i * bw + bw / 2}" y="${H - h - 8}" text-anchor="middle" font-size="23" font-weight="600" fill="#1b2a49">${o.fmt ? o.fmt(x) : x}</text>` + lb;
    }).join('') +
    `<line x1="0" x2="${W}" y1="${H}" y2="${H}" stroke="#1b2a49" stroke-width="2"/></g></svg>`;
};

const INT = (it, o) => {
  const W = o.W || 1320, L = o.L || 390, X = v => L + (v - o.min) / (o.max - o.min) * (W - L - 55), H = it.length * 64 + 54;
  return `<svg width="${W}" height="${H}" viewBox="0 0 ${W} ${H}"><line x1="${X(o.ref)}" x2="${X(o.ref)}" y1="6" y2="${H - 42}" stroke="#7a1f2b" stroke-width="3" stroke-dasharray="9 7"/>` +
    it.map((d, i) => `<text x="${L - 20}" y="${i * 64 + 42}" text-anchor="end" font-size="24" fill="#1b2a49" font-weight="600">${d.l}</text><line x1="${X(d.lo)}" x2="${X(d.hi)}" y1="${i * 64 + 32}" y2="${i * 64 + 32}" stroke="${d.c}" stroke-width="9" stroke-linecap="round"/>` +
      (d.m != null ? `<circle cx="${X(d.m)}" cy="${i * 64 + 32}" r="10" fill="${d.c}"/>` : '')).join('') +
    (o.ticks || [o.min, o.ref, o.max]).map(v => `<text x="${X(v)}" y="${H - 10}" text-anchor="middle" font-size="21" fill="#475569">${fr(v, o.d ?? 2)}</text>`).join('') +
    `</svg>`;
};

const PLOT_DERIV = h => {
  const W = 680, H = 370, X = x => 60 + x * 120, Y = y => 320 - y * 55;
  const f = x => 0.45 * x * x + 0.5;
  let pts = [];
  for (let x = 0; x <= 4.6; x += 0.1) pts.push(`${X(x).toFixed(1)},${Y(f(x)).toFixed(1)}`);
  const x0 = 1.8, x1 = x0 + h, y0 = f(x0), y1 = f(x1), slope = (y1 - y0) / h;
  return `<svg width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">
    <rect x="40" y="16" width="610" height="330" fill="#fafbfe" stroke="#cbd5e1" rx="8"/>
    <polyline fill="none" stroke="#1b2a49" stroke-width="4" points="${pts.join(' ')}"/>
    <line x1="${X(0.6)}" y1="${Y(y0 + slope * (0.6 - x0))}" x2="${X(4.2)}" y2="${Y(y0 + slope * (4.2 - x0))}" stroke="#d9730d" stroke-width="3.5"/>
    <circle cx="${X(x0)}" cy="${Y(y0)}" r="7" fill="#1f5fa8"/>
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
    <rect x="10" y="10" width="540" height="360" fill="#fafbfe" stroke="#cbd5e1" rx="8"/>
    <line x1="${c1x}" y1="${c1y}" x2="${c2x}" y2="${c2y}" stroke="#7a1f2b" stroke-width="4" stroke-dasharray="10 6"/>
    <line x1="${cx}" y1="${cy}" x2="${gx}" y2="${gy}" stroke="#1f5fa8" stroke-width="6" stroke-linecap="round"/>
    <text x="${gx + 10}" y="${gy - 8}" font-size="22" fill="#1f5fa8" font-weight="700">∇I (θ)</text>
    <line x1="${cx}" y1="${cy}" x2="${vx}" y2="${vy}" stroke="#d9730d" stroke-width="5" stroke-linecap="round"/>
    <text x="${vx + 10}" y="${vy + 20}" font-size="22" fill="#d9730d" font-weight="700">v (cos α = ${fr(Math.cos(rad(alphaDeg)), 2)})</text>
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
      <circle cx="${X(curTheta)}" cy="${Y(rho)}" r="8" fill="#d9730d" stroke="#fff" stroke-width="2"/>
      <text x="${X(curTheta) + (curTheta > 65 ? -10 : 12)}" y="${Y(rho) - 10}" text-anchor="${curTheta > 65 ? 'end' : 'start'}" font-size="20" font-weight="700" fill="#7a1f2b">${curTheta}° : ${fr(rho, 2)}</text>`;
  }
  return `<svg width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">
    <rect x="${padL}" y="${padT}" width="${pw}" height="${ph}" fill="#fafbfe" stroke="#cbd5e1"/>
    <line x1="${padL}" x2="${padL + pw}" y1="${y2s}" y2="${y2s}" stroke="#e2e8f0" stroke-dasharray="6 4"/>
    <line x1="${padL}" x2="${padL + pw}" y1="${y2}" y2="${y2}" stroke="#e2e8f0" stroke-dasharray="6 4"/>
    <line x1="${padL}" x2="${padL + pw}" y1="${y1}" y2="${y1}" stroke="#1f5fa8" stroke-width="4"/>
    <polyline fill="none" stroke="#d9730d" stroke-width="4.5" stroke-dasharray="10 6" points="${pts.join(' ')}"/>
    ${[0, 30, 45, 60, 90].map(d => `<text x="${X(d)}" y="${H - 12}" text-anchor="middle" font-size="18" fill="#475569">${d}°</text>`).join('')}
    <text x="${padL - 10}" y="${y1 + 6}" text-anchor="end" font-size="19" fill="#1f5fa8" font-weight="700">1</text>
    <text x="${padL - 10}" y="${y2 + 6}" text-anchor="end" font-size="19" fill="#d9730d" font-weight="700">2</text>
    <text x="${padL - 10}" y="${y2s + 6}" text-anchor="end" font-size="19" fill="#d9730d" font-weight="700">2√2</text>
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
    <rect x="10" y="10" width="${W - 20}" height="${H - 20}" fill="#fafbfe" stroke="#cbd5e1" rx="8"/>
    <line x1="20" x2="${W - 20}" y1="${H - 34}" y2="${H - 34}" stroke="#94a3b8"/>
    ${aligned ? bell(340, 75, 145, '#1f5fa8') + bell(340, 75, 145, '#d9730d').replace('stroke-width="5"', 'stroke-width="5" stroke-dasharray="10 6"')
      : bell(180, 45, 145, '#1f5fa8') + bell(470, 95, 95, '#d9730d')}
    <text x="340" y="${H - 10}" text-anchor="middle" font-size="18" fill="#475569">${aligned ? 'Après (x − μ) / s : échelles alignées (1/8 effacé)' : 'Avant standardisation : échelles différentes'}</text>
  </svg>`;
};

const PLOT_PROFILES = showLine => {
  const stepS = [0, 0, .5, .5, 0, 0], stepT = [0, 0, 1, 1, 0, 0];
  const lineS = [0, .5, 0, .5, 0], lineT = [0, 1, 1, 1, 0];
  const draw = (arrS, arrT, title) => {
    const W = 540, H = 260;
    const pt = a => a.map((v, i) => `${20 + i * (W - 40) / (a.length - 1)},${H - 35 - v * 170}`).join(' ');
    return `<svg width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">
      <rect x="10" y="10" width="${W - 20}" height="${H - 20}" fill="#fafbfe" stroke="#cbd5e1" rx="6"/>
      <text x="26" y="36" font-size="22" font-weight="700" fill="#1b2a49">${title}</text>
      <polyline fill="none" stroke="#1f5fa8" stroke-width="5" points="${pt(arrS)}"/>
      <polyline fill="none" stroke="#d9730d" stroke-width="5" stroke-dasharray="10 6" points="${pt(arrT)}"/>
    </svg>`;
  };
  return `<div class="cols2">${draw(stepS, stepT, 'Marche de hauteur h')}${showLine ? draw(lineS, lineT, 'Ligne d’1 px (Sobel = 0 au centre)') : ''}</div>`;
};

const BITSHIFT = (val, shifted) => {
  const bits = Array.from({ length: 8 }, (_, k) => (val >> (7 - k)) & 1);
  const res = (val << 1) & 0xff, rbits = Array.from({ length: 8 }, (_, k) => (res >> (7 - k)) & 1);
  const row = (arr, isAfter) => `<div class="bit-row">` +
    arr.map((b, k) => `<div class="bit-box ${isAfter && k === 7 ? 'new0' : (b ? 'one' : 'zero') + (isAfter ? ' slide' : '')}"><span>${b}</span><span class="bit-idx">${K(`2^{${7 - k}}`)}</span></div>`).join('') +
    `<div style="margin-left:16px;font-size:32px;color:${isAfter ? '#2e6b4f' : '#1b2a49'}">${K(`= ${isAfter ? res : val}`)}</div></div>`;
  return `<div>${row(bits, false)}${shifted ? `<div style="margin:8px 0 6px 16px;font-size:24px;color:#7a1f2b">⬇ ${K('x \\ll 1')} (${K('\\times 2')} exact)</div>${row(rbits, true)}` : ''}</div>`;
};

const CARDS = v => `<div class="cards">${[
  ['◎', K('H_1'), 'Précision', 'Ronhy F. Rakotondrafara', 'Soutenue (synthétique)', 'dm'],
  ['◷', K('H_2'), 'Coût de calcul', 'Iavonirina A. Ramandiamanana', 'Non confirmée', 'no'],
  ['◈', K('H_3'), 'Apprentissage', 'Mbolamamy S. Randriamihoatra', 'Aucune différence détectée', 'mid']
].map((c, i) => S(i + 1, `<div class="card"><div class="ic">${c[0]}</div><b>${c[1]}</b><span>${c[2]}</span><i>${c[3]}</i>${v ? `<em class="v ${c[5]}">${c[4]}</em>` : ''}</div>`)).join('')}</div>`;

function sapin(c, mode) {
  const W = 300, H = 380, g = c.getContext('2d');
  c.width = W; c.height = H;
  g.fillStyle = '#fff'; g.fillRect(0, 0, W, H);
  g.fillStyle = '#2d6a4f';
  for (let i = 0; i < 3; i++) {
    g.beginPath(); g.moveTo(150, 40 + i * 80); g.lineTo(100 - i * 30, 140 + i * 80); g.lineTo(200 + i * 30, 140 + i * 80); g.fill();
  }
  g.fillStyle = '#7b5a3a'; g.fillRect(130, 300, 40, 50);
  if (mode === 1) {
    const d = g.getImageData(0, 0, W, H), o = g.createImageData(W, H), a = d.data, gr = (x, y) => a[(y * W + x) * 4 + 1];
    for (let y = 1; y < H - 1; y++)
      for (let x = 1; x < W - 1; x++) {
        const gx = gr(x + 1, y) - gr(x - 1, y), gy = gr(x, y + 1) - gr(x, y - 1), m = Math.hypot(gx, gy), i = (y * W + x) * 4, e = m > 30;
        o.data.set(e ? [31, 95, 168, 255] : [255, 255, 255, 255], i);
      }
    g.putImageData(o, 0, 0);
  } else if (mode === 2) {
    g.strokeStyle = '#d9730d'; g.lineWidth = 5; g.strokeRect(160, 100, 55, 55);
  }
}

function synth(c, st) {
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
    const d = g.getImageData(0, 0, 128, 128);
    let s = 7; const r = () => (s = (s * 1664525 + 1013904223) >>> 0) / 4294967296;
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
  r.querySelectorAll('canvas.cv').forEach(c => sapin(c, +c.dataset.e));
}
