/* COPYCOW: macht aus der Aufnahme eine MP3. Läuft als Worker im Browser, es wird nichts hochgeladen. */
importScripts('lame.min.js');
onmessage = function (o) {
  var d = o.data, L = d.l, R = d.r, n = L.length, i, spitze = 0; for (i = 0; i < n; i++) spitze = Math.max(spitze, Math.abs(L[i]), Math.abs(R[i]));
  /* auf knapp unter voll bringen, höchstens um das Vierfache lauter */
  var g = Math.min(4, .89 / (spitze || 1)) * 32767, e = new lamejs.Mp3Encoder(2, d.rate, 192), aus = [], B = 1152, a = new Int16Array(B), b = new Int16Array(B), m, k;
  function utf(t) { var u = [255, 254]; for (var q = 0; q < t.length; q++) { var c = t.charCodeAt(q); u.push(c & 255, c >> 8); } return u; }
  function feld(id, t) { var u = [1].concat(utf(t)), z = u.length; return [id.charCodeAt(0), id.charCodeAt(1), id.charCodeAt(2), id.charCodeAt(3), z >>> 24 & 255, z >> 16 & 255, z >> 8 & 255, z & 255, 0, 0].concat(u); }
  var f = feld('TIT2', d.name).concat(feld('TPE1', 'COPYCOW Barn Jam')).concat(feld('TBPM', String(d.bpm))), z = f.length; aus.push(new Uint8Array([73, 68, 51, 3, 0, 0, z >> 21 & 127, z >> 14 & 127, z >> 7 & 127, z & 127].concat(f)));
  for (i = 0; i < n; i += B) {
    k = Math.min(B, n - i); if (k < B) { a = new Int16Array(k); b = new Int16Array(k); }
    for (var s = 0; s < k; s++) { var w = n - i - s, blende = w < d.rate ? w / d.rate : 1; a[s] = L[i + s] * g * blende; b[s] = R[i + s] * g * blende; }
    m = e.encodeBuffer(a, b); if (m.length) aus.push(new Uint8Array(m)); if (i / B % 200 === 0) postMessage({ p: i / n });
  }
  m = e.flush(); if (m.length) aus.push(new Uint8Array(m)); postMessage({ mp3: new Blob(aus, { type: 'audio/mpeg' }) });
};
