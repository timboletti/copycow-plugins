/* COPYCOW: Seite. Look umschalten, Gerät wählen, Download-Knöpfe füllen. */
(function () {
  'use strict';
  var C = window.COPYCOW, R = document.documentElement, stand = document.getElementById('geraet'), g = null;
  var look = C.LOOKS.indexOf(R.dataset.look) < 0 ? 'metall' : R.dataset.look;

  C.look = function (l, still) { look = l; R.dataset.look = l; if (!still) try { localStorage.setItem('copycow-look', l); } catch (e) {} if (g) g.look(l); if (C.jam) C.jam.look(l); document.querySelectorAll('[data-look][type=button]').forEach(function (b) { b.setAttribute('aria-pressed', b.dataset.look === l); }); };

  function knopf(a, id) {
    var d = (window.COPYCOW_DOWNLOADS || {})[id] || {}, b = a.querySelector('b'), s = a.querySelector('small'); a.dataset.laden = id;
    if (d.datei) { a.href = d.datei; a.target = '_blank'; a.rel = 'noopener'; a.removeAttribute('aria-disabled'); b.textContent = 'Get ' + C.geraete[id].name; s.innerHTML = 'Version ' + d.version + '<br>Free, ' + (id === 'ochs' || id === 'milk-bar' || id === 'cow-boy' || id === 'cow-tion' ? 'Max for Live' : 'for Mac'); fenster(a, id, d); }
    else { a.removeAttribute('href'); a.setAttribute('aria-disabled', 'true'); b.textContent = 'Coming soon'; s.textContent = 'Still out on the meadow'; }
  }
  /* Zweiter Link unter dem Download, wenn es eine Windows-Fassung gibt (win in downloads.js, trägt der Abgleich ein) */
  function fenster(a, id, d) {
    if (!d.win || a.nextElementSibling && a.nextElementSibling.className === 'fenster') return;
    var p = document.createElement('p'), l = document.createElement('a'); p.className = 'fenster'; l.href = d.windatei; l.rel = 'noopener'; l.textContent = 'Get it for Windows';
    p.appendChild(l); p.appendChild(document.createElement('br')); p.appendChild(document.createTextNode('Version ' + d.win + ', VST3' + (d.winbeta ? ', beta' : ''))); a.insertAdjacentElement('afterend', p);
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
  var KN = { 'moo-wer': [[51.7, 54.3, 57.0], 96.4], 'rump-shot': [[50.2, 52.7, 55.2], 96.6], 'moochla': [[50.2, 52.8, 55.4], 97.1], 'cowa-bongo': [[50.3, 53.6, 56.9], 96.9], 'hay-hat': [[50.3, 52.8, 55.2], 96.9], 'dub-bull': [[50.3, 53.6, 56.9], 96.8], 'pan-cow': [[50.3, 53.3, 56.4], 96.4], 'moo-bius': [[50.3, 53.6, 56.9], 96.9], 'lactic-acid': [[50.2, 52.4, 54.5], 97.4], 'buck-it': [[50.3, 53, 55.8], 96.9], 'cow-lapse': [[50.3, 53.3, 56.3], 96.9], 'cow-rus': [[50.3, 53.7, 56.9], 96.1], 'deja-moo': [[50.3, 53.1, 55.9], 97.1], 'herd-again': [[50.2, 53.1, 55.9], 96.5], 'milky-way': [[50.2, 52.7, 55.2], 96.7], 'rumi-nate': [[50.2, 53.1, 55.9], 96.4], 'milk-bar': [[13.2, 14.9, 16.5], 93.6], 'tri-moo': [[50.2, 52.7, 55.2], 96.7], 'hay-wire': [[50.2, 53.1, 55.9], 96.3] };
  function Bild(id) {
    var e = document.createElement('div'), i = document.createElement('img'), o = this; e.className = 'echtbild ' + id; e.appendChild(i); stand.textContent = ''; stand.appendChild(e);
    this.m = { direkt: true }; this.on = false; this.schalte = function () {}; this.weg = function () { e.remove(); };
    this.look = function (l) { i.src = 'img/echt/' + id + (l === 'metall' || !KN[id] ? '' : '-' + l) + '.webp'; i.alt = C.geraete[id].name + ', the real plugin'; };
    if (KN[id]) C.LOOKS.forEach(function (l, n) { var b = document.createElement('button'); b.type = 'button'; b.setAttribute('aria-label', 'Look: ' + ['metal', 'wood', 'cowhide'][n]); b.style.left = KN[id][0][n] + '%'; b.style.top = KN[id][1] + '%'; b.addEventListener('click', function () { C.look(l); }); e.appendChild(b); });
    o.look(look);
  }
  function waehle(id) {
    if (g) g.weg(); R.style.setProperty('--lack', C.geraete[id].lack); g = C.aktiv = C.geraete[id].ohne ? new Bild(id) : new C.Geraet(stand, id, look);
    document.getElementById('i-titel').textContent = C.geraete[id].ohne ? 'PICTURE OF THE REAL PLUGIN' : 'ONLINE DEMO VERSION - PLUGIN DIFFERS';
    satz(id); document.querySelectorAll('[data-manual]').forEach(function (m) { m.hidden = m.dataset.manual !== id; }); document.getElementById('i-man').textContent = C.geraete[id].name; document.querySelectorAll('[data-name]').forEach(function (m) { m.textContent = C.geraete[id].name; });
  }
  document.querySelectorAll('[data-spende]').forEach(function (a) { if (window.COPYCOW_SPENDE) { a.href = window.COPYCOW_SPENDE; a.hidden = false; } });
  document.querySelectorAll('[data-heu]').forEach(function (a) { a.hidden = !window.COPYCOW_SPENDE; });
  document.querySelectorAll('[data-laden]').forEach(function (a) { knopf(a, a.dataset.laden); });
  document.querySelectorAll('[data-look][type=button]').forEach(function (b) { b.addEventListener('click', function () { C.look(b.dataset.look); stand.scrollIntoView({ block: 'center', behavior: matchMedia('(prefers-reduced-motion: reduce)').matches ? 'auto' : 'smooth' }); }); });
  /* Links zur Anleitung klappen sie auf, der zur Change History auch das Fach darin */
  document.querySelectorAll('a[href="#manual"]').forEach(function (a) { a.addEventListener('click', function (o) {
    document.querySelector('#manual details').open = true; if (!('geschichte' in a.dataset)) return;
    var h = document.querySelector('[data-manual]:not([hidden]) .geschichte'); o.preventDefault(); h.open = true; h.scrollIntoView({ block: h.offsetHeight > innerHeight - 100 ? 'start' : 'center' });
  }); });
  if (stand) waehle(stand.dataset.geraet);
  /* Startseite: der rote Knopf führt zu irgendeinem Gerät mit Demo */
  var probe = document.getElementById('probe'); if (probe) { var alle = Object.keys(C.geraete).filter(function (id) { return !C.geraete[id].ohne; }); var neuesZiel = function () { probe.href = alle[Math.floor(Math.random() * alle.length)] + '.html'; }; neuesZiel(); addEventListener('pageshow', neuesZiel); }
  /* Startseite am Handy: oben steht gleich ein spielbares Gerät, NEXT BOX holt das nächste. Karten mit Demo sagen es dazu */
  var spiel = document.getElementById('spiel'), klein = matchMedia('(max-width:720px)');
  if (spiel) {
    var demos = Object.keys(C.geraete).filter(function (i) { return !C.geraete[i].ohne && document.querySelector('.tier[href="' + i + '.html"]'); }), nr = 0;
    var stelle = function () {
      var i = demos[nr % demos.length], d = C.geraete[i]; if (g) g.weg(); spiel.textContent = ''; R.style.setProperty('--lack', d.lack); g = C.aktiv = new C.Geraet(spiel, i, look);
      document.getElementById('s-name').textContent = d.name; document.getElementById('s-art').textContent = d.art + '. Online demo, plugin differs'; document.getElementById('s-mehr').href = i + '.html';
    };
    var auf = function () { if (klein.matches) { if (!g) stelle(); } else if (g) { g.weg(); g = null; } };
    document.getElementById('s-neu').addEventListener('click', function () { nr++; stelle(); });
    demos.forEach(function (i) { document.querySelectorAll('.tier[href="' + i + '.html"] .leder').forEach(function (l) { var s = document.createElement('span'); s.className = 'online'; s.textContent = 'Play it online'; l.appendChild(s); }); });
    klein.addEventListener('change', auf); auf();
  }
  /* Startseite: Download-Liste. Gruppen, Reihenfolge und Art kommen aus den Karten, Versionen und Dateien aus downloads.js */
  var dl = document.getElementById('d-liste');
  if (dl) {
    var da = {}, neu = function (t, k, x) { var n = document.createElement(t); if (k) n.className = k; if (x) n.textContent = x; return n; };
    var taste = function (z, k, ziel, wort, klein, name) { var t = neu('td', k), a; if (ziel) { a = neu('a', 'dl', wort); a.href = ziel; a.rel = 'noopener'; a.setAttribute('aria-label', name + ' for ' + wort + (klein ? ', ' + klein : '')); if (klein) a.appendChild(neu('small', '', klein)); } else a = neu('span', 'nein', wort); t.appendChild(a); z.appendChild(t); };
    /* Versionsnummer anklicken: Änderungen klappen unter der Zeile auf. Sie kommen erst beim Klick aus der Change History der Plugin-Seite, sind also immer aktuell */
    var neues = function (z, id, name, version) {
      var k = neu('button', 'neues'), r = null; k.type = 'button'; k.appendChild(neu('b', '', version)); k.appendChild(neu('small', '', 'What’s new'));
      k.setAttribute('aria-expanded', 'false'); k.setAttribute('aria-label', name + ' ' + version + ', what’s new');
      k.addEventListener('click', function () {
        var auf = k.getAttribute('aria-expanded') !== 'true'; k.setAttribute('aria-expanded', auf);
        if (r) { r.hidden = !auf; return; }
        r = neu('tr', 'log'); var t = neu('td'), kasten = neu('div', 'geschichte'), innen = neu('div', '', 'One moment …'); t.colSpan = 5; kasten.appendChild(innen); t.appendChild(kasten); r.appendChild(t); z.after(r);
        var mehr = function (text) { var p = neu('p', 'alles'), a = neu('a', '', text); a.href = id + '.html#manual'; p.appendChild(a); innen.appendChild(p); };
        fetch(id + '.html').then(function (x) { if (!x.ok) throw 0; return x.text(); }).then(function (h) {
          var ol = new DOMParser().parseFromString(h, 'text/html').querySelector('.verlauf'); if (!ol) throw 0;
          innen.textContent = ''; innen.appendChild(document.importNode(ol, true)); if (ol.children.length > 1) mehr('Full history on the ' + name + ' page');
        }).catch(function () { innen.textContent = ''; mehr('See the change history on the ' + name + ' page'); });
      });
      return k;
    };
    document.querySelectorAll('.weide .gruppe').forEach(function (gr) {
      var kopf = neu('tr', 'k'), kt = neu('th'), zeilen = []; kt.colSpan = 5; kt.scope = 'colgroup'; kt.appendChild(gr.querySelector('.kat').cloneNode(true)); kopf.appendChild(kt);
      gr.querySelectorAll('a.tier').forEach(function (x) {
        var id = x.getAttribute('href').replace('.html', ''), d = (window.COPYCOW_DOWNLOADS || {})[id], live = id === 'ochs' || id === 'milk-bar' || id === 'cow-boy' || id === 'cow-tion'; if (da[id] || !d || !d.datei) return; da[id] = 1;
        var z = neu('tr'), n = neu('th', 'name'), l = neu('a', '', x.querySelector('img').alt); n.scope = 'row'; l.href = x.getAttribute('href'); n.appendChild(l); z.appendChild(n);
        z.appendChild(neu('td', 'art', x.querySelector('.leder b').textContent)); var v = neu('td', 'v'); v.appendChild(neues(z, id, l.textContent, d.version)); z.appendChild(v);
        taste(z, 'm', d.datei, live ? 'Live device' : 'Mac', '', l.textContent);
        if (live) taste(z, 'w', '', id === 'cow-boy' ? 'soon' : 'same file'); else taste(z, 'w', d.win && d.windatei, d.win ? 'Windows' : 'soon', d.win ? ((d.win !== d.version ? d.win + ' ' : '') + (d.winbeta ? 'beta' : '')).trim() : '', l.textContent);
        zeilen.push(z);
      });
      if (zeilen.length) { dl.appendChild(kopf); zeilen.forEach(function (z) { dl.appendChild(z); }); }
    });
    document.getElementById('downloads').hidden = false;
    if (location.hash === '#downloads') document.getElementById('downloads').scrollIntoView();
  }
  C.look(look, true);   // beim Laden nichts speichern, erst wenn jemand einen Look wählt
  document.querySelectorAll('.aelter').forEach(function (a) { a.addEventListener('click', function () { a.previousElementSibling.classList.add('alle'); a.hidden = true; }); });
  addEventListener('pagehide', function () { if (g) g.schalte(false); });
})();
