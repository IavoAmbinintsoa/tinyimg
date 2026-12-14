let CUR = 0, LAST = -1, NW = null, num = '';
const $ = id => document.getElementById(id);
const MAIN = SL.filter(s => !s.a).length;
const PARTS = [...new Set(SL.filter(s => !s.a).map(s => s.p))];
const ORA = {
  'Cadre commun': 'Ensemble',
  'H1 · Précision': 'Ronhy',
  'H2 · Coût de calcul': 'Iavonirina',
  'H3 · Apprentissage': 'Mbolamamy',
  'Bilan': 'Ensemble'
};
const txt = h => h
  .replace(/<span data-k="([^"]+)"><\/span>/g, (_, k) =>
    k.replace(/\\mathrm\{([^}]+)\}/g, '$1')
     .replace(/\\text\{([^}]+)\}/g, '$1')
     .replace(/\\Delta/g, 'Δ').replace(/\\sigma/g, 'σ').replace(/\\tau/g, 'τ')
     .replace(/\\theta/g, 'θ').replace(/\\sqrt\{([^}]+)\}/g, '√$1')
     .replace(/\\times/g, '×').replace(/\\ll/g, '≪').replace(/\\/g, ''))
  .replace(/<[^>]+>/g, '');

function view(i, st) {
  ST = st;
  const s = SL[i];
  const nw = i !== LAST ? ' new' : '';
  const pc = `--pc:${PC[s.p] || '#55554f'};--pt:${PT[s.p] || '#efefec'}`;
  // Rideau de couleur quand on change de partie ; sinon un trait qui balaie le haut
  const prev = LAST >= 0 ? SL[LAST] : null, big = nw && (!prev || prev.p !== s.p || s.tr);
  const fx = nw && !STATIC ? (big ? '<div class="curtain"></div>' : '<div class="sweep"></div>') : '';
  if (s.tr) return TRANS(s, nw, pc, fx);
  const hd = s.ti ? '' : `<div class="hd"><span>${s.p}</span><span class="who">${s.a ? 'Annexe' : ORA[s.p]}</span></div><h1><span>${s.t}</span>${s.g ? TAG(s.g) : ''}</h1><div class="rule"></div>`;
  return `<div class="sl${nw}${s.ti ? ' ti' : ''}" style="${pc}">${hd}<div class="body">${s.h()}</div>${fx}</div>`;
}

function foot() {
  const s = SL[CUR], n = s.n || 0, pos = CUR + (n ? ST / n : 0);
  let a = 0;
  const dots = n > 0 ? `<div class="sdots">${Array.from({ length: n + 1 }, (_, k) => `<i class="${k === ST ? 'on' : k < ST ? 'done' : ''}"></i>`).join('')}</div>` : '';
  $('foot').className = s.tr ? 'dk' : '';
  $('foot').innerHTML = `
    <button class="fbtn" id="b-toc" title="Plan (M)">Plan</button>
    <span>${s.a ? 'Annexe' : ORA[s.p]}</span>
    <div class="bar">${PARTS.map(p => {
      const len = SL.filter(x => !x.a && x.p === p).length;
      const f = Math.max(0, Math.min(1, (pos - a) / len));
      a += len;
      return `<i style="flex:${len}"><b style="width:${f * 100}%;background:${PC[p]}"></b></i>`;
    }).join('')}</div>
    ${dots}
    <button class="fbtn" id="b-pv" title="Précédent (←)">‹</button>
    <span>${s.a ? 'A' + (CUR + 1 - MAIN) : (CUR + 1) + ' / ' + MAIN}</span>
    <button class="fbtn" id="b-nx" title="Suivant (→)">›</button>`;
  $('b-pv').onclick = e => { e.stopPropagation(); pv(); };
  $('b-nx').onclick = e => { e.stopPropagation(); nx(); };
  $('b-toc').onclick = e => { e.stopPropagation(); toggleToc(); };
}

function buildToc() {
  const groups = [...new Set(SL.map(s => s.p))];
  $('toc').innerHTML = `<div style="display:flex;justify-content:space-between;align-items:center">
    <h2 style="font:400 34px Georgia,serif;color:#161616">Plan (${SL.length} diapositives)</h2>
    <button class="fbtn" id="toc-close" style="font-size:18px;padding:8px 18px">✕ Fermer (M)</button>
  </div>
  <div class="toc-grid">${groups.map(g => `<div class="toc-sec"><h3>${g}</h3>${SL.map((s, idx) => s.p === g ? `<button class="toc-item ${idx === CUR ? 'cur' : ''}" data-i="${idx}">${s.a ? 'A' + (idx + 1 - MAIN) : idx + 1}. ${txt(s.t)}</button>` : '').join('')}</div>`).join('')}</div>`;
  $('toc-close').onclick = e => { e.stopPropagation(); toggleToc(false); };
  $('toc').querySelectorAll('.toc-item').forEach(b => {
    b.onclick = e => { e.stopPropagation(); toggleToc(false); go(+b.dataset.i, 0); };
  });
}

function toggleToc(force) {
  const el = $('toc');
  const show = force !== undefined ? force : el.classList.contains('hidden');
  if (show) { buildToc(); el.classList.remove('hidden'); }
  else el.classList.add('hidden');
}

function notes() {
  if (NW && !NW.closed) {
    const s = SL[CUR];
    NW.document.body.innerHTML = `<h2>${CUR + 1}. ${txt(s.t)} <small>(étape ${ST}/${s.n || 0})</small></h2><p>${s.note || ''}</p><hr><small>Suivant : ${SL[CUR + 1] ? txt(SL[CUR + 1].t) : '—'}</small>`;
  }
}

function render() {
  stopAnims();
  $('app').innerHTML = view(CUR, ST);
  LAST = CUR;
  post($('app'));
  foot();
  notes();
  try { history.replaceState(null, '', '#' + (CUR + 1) + '/' + ST); } catch (e) {}
}

const nx = () => { if (ST < (SL[CUR].n || 0)) ST++; else if (CUR < SL.length - 1) { CUR++; ST = 0; } render(); };
const pv = () => { if (ST > 0) ST--; else if (CUR > 0) { CUR--; ST = SL[CUR].n || 0; } render(); };
function go(i, st = 0) { CUR = Math.max(0, Math.min(SL.length - 1, i)); ST = Math.max(0, Math.min(SL[CUR].n || 0, st)); render(); }
function fromHash() { const m = location.hash.match(/#(\d+)(?:\/(\d+))?/); go(m ? +m[1] - 1 : 0, m && m[2] ? +m[2] : 0); }
function fit() { $('stage').style.transform = `translate(-50%,-50%) scale(${Math.min(innerWidth / 1920, innerHeight / 1080)})`; }

addEventListener('resize', fit);
addEventListener('hashchange', fromHash);
addEventListener('keydown', e => {
  const k = e.key;
  if (k === 'ArrowRight' || k === ' ' || k === 'PageDown') { nx(); e.preventDefault(); }
  else if (k === 'ArrowLeft' || k === 'PageUp') { pv(); e.preventDefault(); }
  else if (/^\d$/.test(k)) num += k;
  else if (k === 'Enter' && num) { go(+num - 1); num = ''; }
  else if (k === 'm' || k === 'M') toggleToc();
  else if (k === 'Escape') toggleToc(false);
  else if (k === 'f' || k === 'F') document.fullscreenElement ? document.exitFullscreen() : document.documentElement.requestFullscreen();
  else if (k === 'b' || k === 'B') document.body.classList.toggle('blk');
  else if (k === 'n' || k === 'N') {
    NW = open('', 'notes', 'width=720,height=480');
    NW.document.title = 'Notes orateur';
    NW.document.body.style.cssText = 'font:24px/1.5 Segoe UI,Arial;padding:24px';
    notes();
  }
});
addEventListener('click', e => {
  if (e.target.closest('#foot, #toc, button, a')) return;
  nx();
});
addEventListener('beforeprint', () => {
  const s = ST;
  $('prt').innerHTML = SL.map((x, i) => `<div class="ps">${view(i, x.n || 0)}</div>`).join('');
  post($('prt'));
  ST = s;
});
addEventListener('afterprint', () => { $('prt').innerHTML = ''; });

if (/static/.test(location.search)) document.documentElement.classList.add('static');
fit();
fromHash();
