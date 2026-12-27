/* COPYCOW: Seite. Look umschalten, Gerät wählen, Download-Knöpfe füllen. */
(function () {
  'use strict';
  var C = window.COPYCOW, R = document.documentElement, stand = document.getElementById('geraet'), g = null;
  var look = C.LOOKS.indexOf(R.dataset.look) < 0 ? 'metall' : R.dataset.look;

  C.look = function (l, still) { look = l; R.dataset.look = l; if (!still) try { localStorage.setItem('copycow-look', l); } catch (e) {} if (g) g.look(l); document.querySelectorAll('[data-look][type=button]').forEach(function (b) { b.setAttribute('aria-pressed', b.dataset.look === l); }); };

  function knopf(a, id) {
    var d = (window.COPYCOW_DOWNLOADS || {})[id] || {}, b = a.querySelector('b'), s = a.querySelector('small'); a.dataset.laden = id;
    if (d.datei) { a.href = d.datei; a.target = '_blank'; a.rel = 'noopener'; a.removeAttribute('aria-disabled'); b.textContent = 'Get ' + C.geraete[id].name; s.innerHTML = (d.version ? 'Version ' + d.version : 'Latest version') + '<br>Free<br>' + (id === 'ochs' || id === 'milk-bar' ? 'For Max for Live' : 'For Mac'); }
    else { a.removeAttribute('href'); a.setAttribute('aria-disabled', 'true'); b.textContent = 'Coming soon'; s.textContent = 'Still out on the meadow'; }
  }
  /* Kleine Bilder werden beim Drüberfahren groß. Klick oder Tippen hält sie fest, der nächste Klick schließt. */
  var gross = document.createElement('div'), gb = document.createElement('img'), fest = false, uhr; gross.className = 'gross'; gross.appendChild(gb); document.body.appendChild(gross);
  function zeige(a) { var i = a.querySelector('img'); if (gb.getAttribute('src') !== a.getAttribute('href')) gb.src = a.getAttribute('href'); gb.alt = i.alt; gross.classList.add('da'); }
  function weg() { clearTimeout(uhr); fest = false; gross.classList.remove('da', 'fest'); }
  document.querySelectorAll('.lupe').forEach(function (a) {
    a.addEventListener('pointerenter', function (o) { if (o.pointerType !== 'touch') uhr = setTimeout(function () { zeige(a); }, 120); });
    a.addEventListener('pointerleave', function () { if (!fest) weg(); });
    a.addEventListener('click', function (o) { o.preventDefault(); o.stopPropagation(); clearTimeout(uhr); if (fest) { weg(); return; } zeige(a); fest = true; gross.classList.add('fest'); });
  });
  document.addEventListener('click', function () { if (fest) weg(); });
  document.addEventListener('keydown', function (o) { if (o.key === 'Escape') weg(); });
  addEventListener('scroll', weg, { passive: true });
  var tipp = matchMedia('(hover: none)').matches;
  function satz(id) { var d = C.geraete[id], t = document.getElementById('i-toy'), l = document.getElementById('i-lupe'); if (!t) return; t.textContent = tipp ? d.satz.replace('Hover over', 'Tap') : d.satz; l.hidden = !d.echt; document.getElementById('i-bald').hidden = !!d.echt; if (d.echt) { l.href = d.echt; l.querySelector('img').src = d.echt; l.querySelector('img').alt = 'Show the real ' + d.name + ' in large'; } }
  /* Geräte ohne Demo: das echte Bild, auf dem nur LOOKS geht. Zahlen: Mitte der drei Taster in Prozent */
  var KN = { 'milk-bar': [[13.2, 14.9, 16.5], 93.6], 'tri-moo': [[50.2, 52.7, 55.2], 96.7], 'hay-wire': [[50.2, 53.1, 55.9], 96.3] };
  function Bild(id) {
    var e = document.createElement('div'), i = document.createElement('img'), o = this; e.className = 'echtbild ' + id; e.appendChild(i); stand.textContent = ''; stand.appendChild(e);
    this.m = { direkt: true }; this.on = false; this.schalte = function () {}; this.weg = function () { e.remove(); };
    this.look = function (l) { i.src = 'img/echt/' + id + (l === 'metall' ? '' : '-' + l) + '.webp'; i.alt = C.geraete[id].name + ', the real plugin'; };
    C.LOOKS.forEach(function (l, n) { var b = document.createElement('button'); b.type = 'button'; b.setAttribute('aria-label', 'Look: ' + ['metal', 'wood', 'cowhide'][n]); b.style.left = KN[id][0][n] + '%'; b.style.top = KN[id][1] + '%'; b.addEventListener('click', function () { C.look(l); }); e.appendChild(b); });
    o.look(look);
  }
  function waehle(id) {
    if (g) g.weg(); R.style.setProperty('--lack', C.geraete[id].lack); g = C.aktiv = C.geraete[id].ohne ? new Bild(id) : new C.Geraet(stand, id, look);
    document.getElementById('i-titel').textContent = C.geraete[id].ohne ? 'PICTURE OF THE REAL PLUGIN' : 'ONLINE DEMO VERSION - PLUGIN DIFFERS'; document.querySelectorAll('[data-zettel]').forEach(function (z) { z.hidden = true; });
    satz(id); document.querySelectorAll('[data-manual]').forEach(function (m) { m.hidden = m.dataset.manual !== id; }); document.getElementById('i-man').textContent = C.geraete[id].name; document.querySelectorAll('[data-name]').forEach(function (m) { m.textContent = C.geraete[id].name; }); var k = document.getElementById('i-kurz'); if (k) { k.querySelector('b').textContent = C.geraete[id].art; k.querySelector('span').textContent = C.geraete[id].kurz; document.getElementById('i-mehr').href = id + '.html'; document.getElementById('i-verlauf').href = id + '.html#changes'; knopf(document.querySelector('.info .laden'), id); }
    document.querySelectorAll('[data-waehle]').forEach(function (b) { b.setAttribute('aria-pressed', b.dataset.waehle === id); });
  }
  document.querySelectorAll('[data-spende]').forEach(function (a) { if (window.COPYCOW_SPENDE) { a.href = window.COPYCOW_SPENDE; a.hidden = false; } });
  document.querySelectorAll('[data-heu]').forEach(function (a) { a.hidden = !window.COPYCOW_SPENDE; });
  document.querySelectorAll('[data-laden]').forEach(function (a) { knopf(a, a.dataset.laden); a.addEventListener('click', function () { var z = a.nextElementSibling; if (a.hasAttribute('href') && window.COPYCOW_SPENDE && z) z.hidden = false; }); });
  document.querySelectorAll('[data-waehle]').forEach(function (b) { b.addEventListener('click', function () { var an = g && g.on; waehle(b.dataset.waehle); if (an && !g.m.direkt) g.schalte(true); }); });
  document.querySelectorAll('[data-look][type=button]').forEach(function (b) { b.addEventListener('click', function () { C.look(b.dataset.look); stand.scrollIntoView({ block: 'center', behavior: matchMedia('(prefers-reduced-motion: reduce)').matches ? 'auto' : 'smooth' }); }); });
  document.querySelectorAll('a[href="#manual"],a[href="#changes"]').forEach(function (a) { a.addEventListener('click', function () { document.querySelector(a.getAttribute('href') + ' details').open = true; }); });
  if (stand) waehle(stand.dataset.geraet);
  C.look(look, true);   // beim Laden nichts speichern, erst wenn jemand einen Look wählt
  if (location.hash === '#changes') { var cv = document.querySelector('#changes details'); if (cv) { cv.open = true; addEventListener('load', function () { cv.scrollIntoView({ block: 'center' }); }); } }
  var alt = document.querySelector('.aelter'); if (alt) { var li = alt.previousElementSibling; alt.hidden = li.children.length < 4; alt.addEventListener('click', function () { li.classList.add('alle'); alt.hidden = true; }); }
  addEventListener('pagehide', function () { if (g) g.schalte(false); });
})();
