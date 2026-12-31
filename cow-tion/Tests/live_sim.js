// Nachbau von Live: Spuren, Pegel, Fader, Gruppe, CALF, Popup, Lernen der Pegelskala
const fs=require('fs'),vm=require('vm'),assert=require('assert');let id=1,clock=1e6;const O={},P={},Z=0.9,K=60;
const reg=(p,o)=>{o.id=id++;o.path=p;O[o.id]=o;P[p]=o;return o};
const fdb=v=>v<=0?-1/0:v<0.4?-18-(0.4-v)*120:(v-0.85)*40;
const song=reg('live_set',{is_playing:1}),view=reg('live_set view',{});reg('live_app view',{});
const mk=(p,name,x={})=>{const t=reg(p,{name,has_audio_output:1,is_foldable:0,group:0,devices:[],pre:-30,...x});t.vol=reg(p+' mixer_device volume',{value:0.85});return t};
const T=['DRUMS','BASS','GRP','VOX','5'].map((n,i)=>mk('live_set tracks '+i,n));T[2].is_foldable=1;T[3].group=T[2].id;const M=mk('live_set master_track','Master',{has_audio_output:undefined});
const dev=(t,n,type=2)=>{const d=reg(t.path+' devices '+t.devices.length,{name:n,type});t.devices.push(d);return d};
dev(T[1],'CC FAT-COW');dev(T[3],'Reverb');dev(T[3],'EQ');const me=dev(M,'CC COW-TION');P.this_device=me;
const hist=[];const post=t=>t.pre+fdb(t.vol.value),met=t=>Math.max(0,Math.min(1,post(t)/K+Z));
class LiveAPI{constructor(p){this.o=p.startsWith('id ')?O[+p.slice(3)]:P[p]}get id(){return this.o?String(this.o.id):'0'}get path(){return'"'+(this.o?this.o.path:'')+'"'}
 get(k){const o=this.o;if(!o)return[0];const l=a=>a.flatMap(x=>['id',x.id]);if(k=='tracks')return l(T);if(k=='return_tracks')return l([]);if(k=='devices')return l(o.devices);if(k=='output_meter_level')return[o===M&&hist.length?Math.max(...hist.slice(-10)):met(o)];if(k=='group_track')return['id',o.group];return[o[k]===undefined?0:o[k]]}
 set(k,...a){assert(k=='value'||k=='selected_track');this.o[k]=a[a.length-1]}
 call(f,...a){if(f=='str_for_value'){const d=fdb(a[0]);return d<-70?'-inf dB':d.toFixed(1)+' dB'}this.o[f]=a}}
const tasks=new Set();class Task{constructor(f,o){this.f=f;this.o=o}schedule(d){this.t=clock+d;tasks.add(this)}cancel(){tasks.delete(this)}}
const out=[];const ctx={Task,LiveAPI,Math,JSON,Number,String,Array,parseFloat,Date:class{getTime(){return clock}},arrayfromargs:a=>Array.from(a),outlet:(...a)=>out.push(a)};vm.createContext(ctx);vm.runInContext(fs.readFileSync(__dirname+'/../build/cowtion_brain.js','utf8'),ctx);
const run=ms=>{for(let e=clock+ms;clock<e;){clock+=100;for(const t of[...tasks])if(t.t<=clock){tasks.delete(t);t.f.call(t.o)}const n=Math.round(clock/100),x=beat?-9+8*Math.abs(Math.sin(n*7.3))-(n%5?10:0):M.pre;if(beat)M.pre=x;hist.push(met(M));const a=Math.pow(10,x/20);ctx.peak(a,a*.9)}};
const rows=()=>{let r=[];for(const o of out){if(o[0]===0&&o[1]=='amount')r=[];if(o[0]===0&&o[1]=='row')r[o[2]]=[o[3],+o[5].toFixed(1),o.slice(7).join(' '),o[4]].slice(0,o[4]?4:3)}return r},reset=()=>{Object.values(P).forEach(o=>{if(o.vol){o.pre=-30;o.vol.value=.85}});run(1500);ctx.click('clear',0);clock+=40000;out.length=0};
const popped=()=>out.some(o=>o[0]===3&&o[1]=='open');
let beat=0;ctx.init();out.length=0;
beat=1;let sec=0;while(!ctx.scale.ok&&sec<300){run(1000);sec++}beat=0;M.pre=-30;run(2000);
assert(ctx.scale.ok,'Skala gelernt');assert(Math.abs((met({pre:1,vol:{value:.85}})-ctx.scale.z)*ctx.scale.k-1)<.3,'Skala genau');console.log('ok  Skala gelernt nach',sec,'s',ctx.scale);
reset();T[1].pre=2;run(1000);assert.deepEqual(rows(),[[0,2,'BASSCC FAT-COW']]);assert(!popped(),'RED: kein Popup bei Gelb');console.log('ok  Spur + einziges Geraet');
ctx.click('row',0);assert.equal(view.selected_track,T[1].id);
reset();T[0].pre=-1;T[0].vol.value=.9;run(1000);assert.deepEqual(rows(),[[0,1,'DRUMSFADER']]);reset();T[0].pre=3;run(500);assert.equal(rows()[0][2],'DRUMSCLIP GAIN');console.log('ok  Fader, Clip');
reset();T[3].pre=3;T[2].pre=4;run(1500);assert(rows().some(r=>r[2]=='VOX1 OF 2 DEVICES'));assert(!rows().some(r=>r[2].startsWith('GRP')),JSON.stringify(rows()));
ctx.calf(T[3].id,T[3].devices[0].id,2.2,'Reverb');run(500);assert(rows().some(r=>r[2]=='VOXREVERB'));ctx.click('row',rows().findIndex(r=>r[2]=='VOXREVERB'));assert.equal(view.select_device[1],T[3].devices[0].id);console.log('ok  Gruppe, CALF, Sprung zum Geraet');
reset();T[2].pre=2;run(1500);assert.equal(rows()[0][2],'GRPGROUP SUM');
reset();T[0].pre=-2;M.pre=1.4;run(600);assert.deepEqual(rows(),[[1,1.4,'MasterSUM TOO HOT']]);assert(popped());assert(out.some(o=>o[1]=='pop'&&o[6]=='MasterLOUDEST: DRUMS'));console.log('ok  Master, Popup');
const shut=()=>{const l=out.filter(o=>o[0]===3).pop();return!l||l[1]=='close'};
run(30000);assert(!shut(),'bleibt stehen, solange es clippt');
song.is_playing=0;M.pre=-90;run(60000);assert(!shut(),'Stop behebt nichts');song.is_playing=1;M.pre=1.4;run(1000);
ctx.click('trim',0);assert(Math.abs(fdb(M.vol.value)+1)<.06);run(3000);assert(!shut(),'nach -1 dB noch offen');ctx.click('trim',0);run(7000);assert(!shut());run(1500);assert(out.some(o=>o[1]=='fixed'));run(2000);assert(shut(),'behoben: zu');assert.equal(rows()[0][3],1);
M.vol.value=.85;run(500);assert(!shut(),'kommt wieder');ctx.click('allow',0);assert(shut());run(20000);assert(shut(),'erlaubt');assert.equal(rows()[0][3],2);M.pre=5;run(500);assert(!shut(),'viel lauter als erlaubt');console.log('ok  bleibt, -1 dB, FIXED, ALLOW');
reset();M.pre=0;run(1000);assert.equal(rows().length,0,'genau 0 dB ist noch sauber');
reset();ctx.click('mode',2);T[4].pre=2;run(500);assert.equal(rows()[0][2],'5CLIP GAIN');T[0].pre=3;run(500);M.pre=1;run(500);let q=out.filter(o=>o[1]=='pop').pop();assert.equal(q[2],1,'Master zuerst');ctx.click('allow',0);q=out.filter(o=>o[1]=='pop').pop();assert(q[6].startsWith('DRUMS'));ctx.click('allow',0);q=out.filter(o=>o[1]=='pop').pop();assert(q[6].startsWith('5'));ctx.click('clear',0);out.length=0;T[0].pre=T[4].pre=M.pre=-30;run(1500);console.log('ok  mehrere nacheinander, Zahl als Spurname');
reset();ctx.click('mode',0);M.pre=3;run(1000);assert(!popped()&&rows().length==1);reset();T[1].pre=3;run(500);T.splice(1,1);run(3000);assert.equal(rows().length,0);console.log('ok  OFF, geloeschte Spur');
