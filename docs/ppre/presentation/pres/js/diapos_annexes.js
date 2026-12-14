const A = 'Annexe';

SL.push(
{ p: A, a: 1, t: 'A1 · De la dérivée à la différence finie', g: 'Complément', n: 2,
  note: 'La sécante s’approche de la tangente puis le pas h se bloque à 1 pixel. Taylor suppose une zone lisse.',
  h: () => `<div class="cols2"><div><p>Avant : ${K('I(x+1)-I(x)')} · ${K('O(h)')}</p><p style="margin-top:10px">Centrée : ${K(T`\frac{I(x+1)-I(x-1)}{2}`)} · ${K('O(h^2)')}</p><p class="sm" style="margin-top:12px">${K('h = 1\\text{ pixel}')}</p></div>${PLOT_DERIV([2.0, 1.4, 1.0][ST])}</div>` },

{ p: A, a: 1, t: 'A2 · Roberts (1963) & deux familles', g: 'Complément', n: 1,
  note: 'Roberts utilise deux différences diagonales 2×2 sans lissage. Deux familles : linéaire et morphologie mathématique.',
  h: () => { const r = roberts(P.R); return `<div class="cols2"><div><p>${K(T`G_x=\begin{pmatrix}1&0\\0&-1\end{pmatrix},\ G_y=\begin{pmatrix}0&1\\-1&0\end{pmatrix}`)}</p><p class="b" style="margin-top:10px">${K(`G_x = ${r.gx},\\ G_y = ${r.gy},\\ G \\approx ${fr(r.g, 0)}`)}</p><p class="sm" style="margin-top:12px">Linéaire : Sobel, Prewitt, Canny · Ordre : Matheron, Beucher, Serra</p></div><div style="display:flex;justify-content:center">${GRID(P.R)}</div></div>`; } },

{ p: A, a: 1, t: 'A3 · Norme et direction', g: 'Démontré', n: 2,
  note: 'La dérivée directionnelle culmine dans la direction θ du gradient, perpendiculaire au contour.',
  h: () => `<div class="cols2"><div><p>${K(T`D_v I = \|\nabla I\|\cos\alpha`)}</p><p class="sm" style="margin-top:10px">Maximale selon ${K('\\theta = \\operatorname{atan2}(g_y, g_x)')}</p></div>${PLOT_DIR([50, 20, 0][ST])}</div>` },

{ p: A, a: 1, t: T`A4 · Image par image (${K('H_1')})`, g: 'Mesuré', n: 0,
  note: 'Victoires, égalités et défaites contre Sobel sur les 100 images de test de H1. Figure 4 : exemple où Sobel gagne (0,928 vs 0,921).',
  h: () => `${RES.pk.map(r => `<p class="sm">${r[0]}</p><div class="stk">${[['#d9730d', r[1]], ['#94a3b8', r[2]], ['#1f5fa8', r[3]]].map(x => `<div style="width:${x[1] * 9}px;background:${x[0]}">${x[1]}</div>`).join('')}</div>`).join('')}
  <p class="sm">Figure 4 : Sobel ${K('0{,}928')} contre ${K('0{,}921')}</p>` },

{ p: A, a: 1, t: T`A5 · Lignes fines (${K('H_3')})`, g: 'Démontré', n: 1,
  note: 'Sur une ligne d’un pixel, Sobel s’annule au centre alors que le tropical plat répond h.',
  h: () => `${PLOT_PROFILES(ST >= 1)}<p class="sm" style="margin-top:10px">Marche : ${K('h/2')} vs ${K('h')} · Ligne ${K('1\\text{ px}')} : Sobel nul au centre, tropical ${K('= h')}.</p>` },

{ p: A, a: 1, t: 'A6 · Consistance de Sobel', g: 'Complément', n: 0,
  note: 'Développement de Taylor de Sobel à pas h = 1 : exact sur les polynômes de degré 2.',
  h: () => `<div class="eq">${K(T`g_x = \partial_x I + \frac{1}{6}\partial_{xxx} I + \frac{1}{4}\partial_{xyy} I + O(h^4)\quad (h=1)`)}</div><p style="margin-top:20px">Exact sur les polynômes de degré 2.</p>` },

{ p: A, a: 1, t: 'A7 · Preuve séparabilité tropicale', g: 'Démontré', n: 0,
  note: 'q(y2) sort du max intérieur par distributivité de + sur max.',
  h: () => `<div class="eq">${K(T`\delta_b(I)(x_1,x_2) = \max_{y_2\in\mathcal{W}_y}\Big[\,q(y_2) + \max_{y_1\in\mathcal{W}_x}\big(I(x_1-y_1,x_2-y_2)+p(y_1)\big)\,\Big]`)}</div>` },

{ p: A, a: 1, t: T`A8 · Borne ${K('\\tfrac{\\sqrt{5}}{4}')} (512 sommets)`, g: 'Démontré', n: 0,
  note: 'Énumération des 512 sommets du cube [0,1]^9 (Annexe B du PDF).',
  h: () => `${CODE(PY_512, [3, 6, 7])}<p class="sm" style="margin-top:10px">Atteint sur ${K(T`P_*=\begin{pmatrix}0&0&0\\0&0&1\\1&1&1\end{pmatrix}`)}, ${K('(D_x,D_y)=(2,4)')}.</p>` },

{ p: A, a: 1, t: T`A9 · Calcul de ${K('\\mathbb{E}[G_S]')} et ${K('\\mathbb{E}[\\mathrm{TG}_0]')}`, g: 'Démontré', n: 0,
  note: 'Norme de Sobel : loi de Rayleigh. Gradient plat : étendue moyenne de 9 normales indépendantes.',
  h: () => `<div class="box b" style="margin-bottom:16px">${K(T`G_S \sim \operatorname{Rayleigh}\!\left(\frac{\sqrt{3}}{4}s\right)\ \Rightarrow\ \mathbb{E}[G_S]\approx 0{,}543\,s`)}</div>
  <div class="box o">${K(T`\mathbb{E}[\mathrm{TG}_0] = d_9 s,\quad d_9 = \int_{\mathbb{R}}\!\left[1 - \Phi(t)^9 - (1-\Phi(t))^9\right]\mathrm{d}t \approx 2{,}970`)}</div>` },

{ p: A, a: 1, t: T`A10 · Paramètres ${K('H_1')} (Tableau 2)`, g: 'Mesuré', n: 0,
  note: 'Paramètres retenus sur les 40 images d’entraînement.',
  h: () => `<table class="t"><tr><th>${K('\\tau')}</th><th>Opérateur</th><th>${K('\\sigma')}</th><th>${K('s')}</th><th>${K('u')}</th></tr>
  <tr><td rowspan="3">${K('4{,}3')}</td><td class="b">Sobel</td><td>2,0</td><td>0,06</td><td>—</td></tr>
  <tr><td class="o">Plat</td><td>2,8</td><td>0,04</td><td>${K('(0,-\\infty,-\\infty)')}</td></tr>
  <tr><td class="o">Pondéré</td><td>2,8</td><td>0,02</td><td>${K('(-4\\,;\\,-1{,}5\\,;\\,-13{,}5)')}</td></tr>
  <tr><td rowspan="3">${K('2')}</td><td class="b">Sobel</td><td>2,0</td><td>0,06</td><td>—</td></tr>
  <tr><td class="o">Plat</td><td>2,0</td><td>0,06</td><td>${K('(0,-\\infty,-\\infty)')}</td></tr>
  <tr><td class="o">Pondéré</td><td>2,0</td><td>0,02</td><td>${K('(-5{,}5\\,;\\,-4\\,;\\,-15)')}</td></tr></table>` },

{ p: A, a: 1, t: T`A11 · Temps ${K('H_2')} (Tableaux 7–9)`, g: 'Mesuré', n: 0,
  note: 'Médiane ± MAD en ms sur 900×1200.',
  h: () => `<table class="t" style="font-size:20px"><tr><th>Variante</th><th>-O2</th><th>-O3</th><th>-O3 -march=native</th></tr>
  ${H2_TIMES_900.map(r => `<tr><td>${r[0]}</td><td>${r[1]}</td><td>${r[2]}</td><td><b>${r[3]}</b></td></tr>`).join('')}</table>` },

{ p: A, a: 1, t: 'A12 · van Herk / Gil–Werman & Références', g: 'Complément', n: 0,
  note: 'van Herk / Gil-Werman calcule un max/min plat en Θ(N) indépendant de k (non testé). Références principales de l’article.',
  h: () => `<div class="box" style="margin-bottom:14px"><p><b>van Herk / Gil–Werman</b> ${TAG('Complément')} : max/min plat glissant en ${K('\\Theta(N)')} indépendant de ${K('k')} (non testé).</p></div>
  <div class="cols2 xs" style="line-height:1.5">
    <div>Roberts 1963 · Sobel 1968 · Prewitt 1970 · Matheron 1975 · Beucher 1979 · Serra 1982 · Canny 1986 · Pin 1998</div>
    <div>Maragos 2013, 2021 · Martin et al. 2001, 2004 · Arbeláez 2011 · Higham 2002 · Hopcroft–Karp 1973 · Kingma–Ba 2014 · Lakens 2017</div>
  </div>` }
);
