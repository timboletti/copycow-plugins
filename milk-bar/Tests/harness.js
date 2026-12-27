// Baut das Geraet ohne Ableton nach: alle Skripte, die Berechnung und ein kleines Live mit ein paar Reglern. Laeuft in Node und im Browser.
function Harness(src, gen, gfx) {           // src: {map,panel,screen,touch}, gen: aus genexpr.js oder null
	const live = {}, log = { remote: {}, memory: {}, show: {}, place: {}, width: 0 }; let H;
	class LiveAPI { constructor(p) { this.dev = p === 'this_device'; this.o = live[+String(p).replace('id ', '')]; this.path = this.dev ? '"live_set tracks 0 devices 0"' : this.o ? '"' + this.o.path + '"' : ''; } get(k) { return this.o ? [this.o[k]] : [0]; } }
	const mk = (name, outlet) => new Function('mgraphics', 'Task', 'arrayfromargs', 'LiveAPI', 'outlet', 'var messagename;' + src[name] +
		';return function(m){var a=Array.prototype.slice.call(arguments,1),f;try{f=eval(m)}catch(e){} if(typeof f=="function"&&m!="map")return f.apply(null,a);messagename=m;return anything.apply(null,a)}')(
		gfx, function (f) { this.cancel = this.repeat = this.schedule = () => {}; }, a => Array.from(a), LiveAPI, outlet);
	const own = { moo: 1, look: 1, size: 1 };
	const control = (n, v) => { H.values[n] = v; H.map(n, v); if (!own[n]) { H.panel(n, v); H.screen(n, v); if (gen) { if (!(n in gen.P)) throw Error('gen kennt ' + n + ' nicht'); gen.P[n] = v; } } };
	H = { live, log, values: {}, control,
		map: mk('map', (o, ...a) => {
			if (o === 0 && gen) { if (!(a[0] in gen.P)) throw Error(a[0]); gen.P[a[0]] = a[1]; }
			if (o === 1) { H.panel(...a); H.screen(...a); }
			if (o === 2) log.remote[a[0]] = a[2];
			if (o === 3) { log.memory[a[0]] = a[2]; H.map('memory', a[0], 'id', a[2]); }
			if (o === 4) control(a[0], a[1]);
			if (o === 5) { if (a[1] === 'sendbox') log.place[a[2]] = a.slice(4); else log.show[a[2]] = a[1] === 'show'; }
			if (o === 6) log.width = a[1];
		}),
		panel: mk('panel', () => {}), screen: mk('screen', () => {}), touch: mk('touch', (o, ...a) => H.map(...a)),
		click(id) { H.map('selected', 'id', id); }
	};
	return H;
}
if (typeof module !== 'undefined') module.exports = Harness;
