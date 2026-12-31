// Nachbau der wichtigsten Teile von Live: prueft Folgen, Belegung, Drehen, Druecken, Rueckmeldung, MAP, LOCK
const fs=require('fs'),vm=require('vm'),assert=require('assert');
let nextId=1;const O={},P={};let log=[];
const reg=(path,o)=>{o.id=nextId++;o.path=path;o.obs=[];O[o.id]=o;P[path]=o;return o};
const root=reg('live_set',{type:'Song'});
const app=reg('live_app',{type:'Application',count:{control_surfaces:3}});
const sent=[],named={};
[0,1,2].forEach(i=>reg('control_surfaces '+i,{type:i==1?'MaxForLive':i==0?'Push2':'None',call(fn,...a){
 if(fn=='get_control')return['id',named[a[0]]?named[a[0]].id:0];
 if(fn=='register_midi_control'){assert(!named[a[0]],'doppelt registriert');named[a[0]]=reg('control_surfaces 1 controls '+a[0],{type:'InputControlElement',value:0,key:a[1]+'_'+a[2]});return['id',named[a[0]].id]}
 if(fn=='send_midi'){assert(a.length==3&&a.every(x=>Number.isInteger(x)&&x>=0));sent.push(a)}
 assert(fn!='grab_control'&&fn!='release_control','nicht greifen');}}));
const me=reg('live_set tracks 0 devices 0',{type:'MaxDevice',class_display_name:'Max MIDI Effect',name:'COW-BOY'});P['this_device']=me;
function dev(t,cls,params){const d=reg(`live_set tracks ${t} devices 1`,{type:'PluginDevice',class_display_name:cls,name:cls});d.parameters=['Device On',...params].map((n,i)=>reg(d.path+' parameters '+i,{type:'DeviceParameter',name:n,min:0,max:1,value:n=='Device On'?1:0.5,is_quantized:0,steps:{'Moo':2,'On':2,'Sync':2,'Clock':3}[n]||0}));return d}
let depth=0;
class LiveAPI{constructor(cb,p){if(typeof cb!='function'){p=cb;cb=null}this.cb=cb;this._p='';this.o=null;this.go(p)}
 go(p){this.o=typeof p=='string'&&p.startsWith('id ')?O[+p.slice(3)]||null:P[p]||null}
 get id(){return this.o?String(this.o.id):'0'} set id(n){this.un();this.o=O[+n]||null}
 get path(){return '"'+(this.o?this.o.path:'')+'"'} get type(){return this.o?this.o.type:''}
 un(){if(this.o)this.o.obs=this.o.obs.filter(x=>x!==this)}
 get property(){return this._p} set property(p){this.un();this._p=p;if(p&&this.o){this.o.obs.push(this);if(this.cb)this.cb([p,this.o[p]])}}
 get(k){if(!this.o)return[0];const v=this.o[k];return k=='parameters'?v.flatMap(x=>['id',x.id]):[v]}
 set(k,v){assert(depth==0,'Aenderung waehrend einer Meldung');change0(this.o,v)}
 getcount(k){return this.o.count[k]}
 call(fn,...a){if(fn=='str_for_value'){const s=this.o.steps||0;return s?'S'+Math.min(s-1,Math.floor(a[0]*s)):String(a[0].toFixed(3))}return this.o.call(fn,...a)}}
function change0(o,v){o.value=v;depth++;[...o.obs].forEach(x=>x.cb&&x.cb(['value',v]));depth--}
const out=[];let clock=1e6;
let burst=0;class Task{constructor(f,o){this.f=f;this.o=o}schedule(){tasks.push(this)}cancel(){}}const tasks=[];
const ctx={Task,LiveAPI,Math,JSON,Number,String,Array,encodeURIComponent,decodeURIComponent,Date:class{getTime(){return clock}},parseFloat,isNaN,arrayfromargs:a=>Array.from(a.length===1&&a[0]&&typeof a[0]=='object'&&'length'in a[0]?a[0]:a),outlet:(n,...a)=>{out.push([n,...a]);if(n==6)deferred.push(a[0])}};const deferred=[];
vm.createContext(ctx);vm.runInContext(fs.readFileSync(__dirname+'/../build/cowboy_brain.js','utf8'),ctx);
const run=()=>{while(deferred.length||tasks.length){while(deferred.length)ctx[deferred.shift()]();if(tasks.length){const n=sent.length;const t=tasks.shift();t.f.call(t.o);assert(sent.length-n<=1,'nur eine Nachricht auf einmal')}}};
const change=(o,v)=>{change0(o,v);if(!depth)run()};
const midi=(k,v)=>{const c=Object.values(named).find(x=>x.key==k);assert(c,'nicht registriert '+k);change(c,v);run()};
const data=JSON.parse(require('child_process').execFileSync('node',[__dirname+'/../Source/maps.mjs']));
const all=c=>[...new Set([...data[c].k,...data[c].p].filter(Boolean))];
const T={};let n=1;for(const c in data)T[c]=dev(n++,'CC '+c+(c=='MOOSEQ'?' MIDI':''),all(c));
const foreign=dev(50,'Serum',Array.from({length:40},(_,i)=>'Osc '+i));
P['live_set view selected_track view selected_device']=null;
const val=(c,p)=>T[c].parameters.find(x=>x.name==p).value;
ctx.init();run();assert.equal(sent.length,0,'nichts senden, bevor der Controller sich meldet');
// alle Cows: alles gefunden
for(const c in T){out.length=0;ctx.device('id',T[c].id);run();const s=out.filter(x=>x[1]=='slot');assert.equal(s.length,32,c);s.forEach((x,i)=>{if(data[c].k[i])assert.equal(x[5],1,c+' '+data[c].k[i])});assert(out.some(x=>x[1]=='settitle'&&x[2]==c),c)}
console.log('ok  Cows erkannt, alle Regler gefunden:',Object.keys(T).length);
// Twister
ctx.device('id',T['DUB-BULL'].id);run();sent.length=0;
midi('176_0',64);assert(Math.abs(val('DUB-BULL','Time')-64/127)<.001);midi('176_0',70);assert(Math.abs(val('DUB-BULL','Time')-70/127)<.001);
midi('177_15',127);assert.equal(val('DUB-BULL','On'),1);midi('177_15',0);midi('177_15',127);assert.equal(val('DUB-BULL','On'),0);
clock+=1000;change(T['DUB-BULL'].parameters.find(x=>x.name=='Time'),1);assert(sent.some(x=>x+''=='176,0,127'),'LED-Ring folgt');
assert(out.some(x=>x[1]=='signal'&&x[2]==1),'Signal gemeldet');console.log('ok  Twister: drehen, druecken, LED-Ringe');
midi('179_1',127);assert(out.some(x=>x[1]=='setpage'&&x[2]==1));midi('179_0',127);
ctx.device('id',T['LACTIC-ACID'].id);run();midi('177_7',127);assert.equal(val('LACTIC-ACID','Moo'),1);midi('177_7',0);assert.equal(val('LACTIC-ACID','Moo'),0);console.log('ok  Haltetaste MOO');
ctx.device('id',T['FILTER-FARM'].id);run();const cl=[];for(let i=0;i<3;i++){midi('177_4',127);midi('177_4',0);cl.push(val('FILTER-FARM','Clock').toFixed(2))}assert.equal(new Set(cl).size,3);console.log('ok  Schalter mit drei Stellungen',cl.join(' '));
// LOCK
ctx.click('lock',0);run();ctx.device('id',T['TRI-MOO'].id);run();assert.equal(ctx.cow,'FILTER-FARM');ctx.click('lock',0);run();ctx.device('id',T['TRI-MOO'].id);run();assert.equal(ctx.cow,'TRI-MOO');ctx.device('id',me.id);run();assert.equal(ctx.cow,'TRI-MOO');console.log('ok  LOCK, und COW-BOY folgt nie sich selbst');
// MAP
const send=reg('live_set tracks 3 mixer_device sends 0',{type:'DeviceParameter',name:'A-Reverb',min:0,max:1,value:0.5,is_quantized:0});
ctx.click('map',0);run();midi('176_2',50);ctx.device('id',T['GRAZE'].id);run();ctx.selected('id',send.id);run();ctx.click('map',0);run();assert.equal(ctx.cow,'TRI-MOO');midi('176_2',64);assert(Math.abs(send.value-64/127)<.001);
const mem=out.filter(x=>x[0]==5).pop()[1];assert(mem.length<30000&&!/[ ,;]/.test(mem.replace(/%2C/g,'')));ctx.click('clear',2);run();midi('176_2',66);assert(Math.abs(val('TRI-MOO','Bull Morph')-66/127)<.001);
ctx.memory(mem);run();midi('176_2',62);midi('176_2',64);assert(Math.abs(send.value-64/127)<.001);ctx.click('clear',2);run();console.log('ok  MAP, X und Laden aus dem Projekt');
// Configure: Regler kommen dazu, waehrend das Plugin schon ausgewaehlt ist
{const d=T['LACTIC-ACID'],full=d.parameters;d.parameters=full.slice(0,1);ctx.device('id',foreign.id);run();ctx.device('id',d.id);run();assert(ctx.hidden>0);
 const cut=full.find(x=>x.name=='Cutoff');d.parameters=[full[0],cut];depth++;[...d.obs].forEach(x=>x._p=='parameters'&&x.cb(['parameters']));depth--;run();
 midi('176_0',70);assert(Math.abs(cut.value-70/127)<.001);d.parameters=full;[...d.obs].forEach(x=>x._p=='parameters'&&x.cb(['parameters']));run();assert.equal(ctx.hidden,0);console.log('ok  Configure: neue Regler sofort da')}
// fremdes Plugin
ctx.device('id',foreign.id);run();midi('176_4',64);assert(Math.abs(foreign.parameters[5].value-64/127)<.001);midi('177_15',127);assert.equal(foreign.parameters[0].value,0);console.log('ok  Fremdes Plugin: erste 16 Parameter, Device On');
// Farben am Twister
sent.length=0;ctx.device('id',T['BUCK-IT'].id);run();ctx.device('id',T['DUB-BULL'].id);run();
const L=n=>{const g=ch=>(sent.filter(x=>x[0]==ch&&x[1]==n).pop()||[])[2];return[g(177),g(178),g(181)]+''};
assert.equal(L(0),'32,38,95');assert.equal(L(7),'85,38,95');assert.equal(L(12),'108,38,95');assert.equal(L(9),'0,17,65');assert.equal(L(5),'32,'+(val('DUB-BULL','Sequencer')>.02?47:25)+',95');
const b0=L(15);midi('177_15',127);midi('177_15',0);assert.notEqual(L(15),b0,'An/Aus sieht man an der Helligkeit');
sent.length=0;ctx.click('map',0);run();midi('176_1',50);assert.equal(L(1),'1,13,95');ctx.click('map',0);run();assert.equal(L(1),'1,38,95');console.log('ok  Farben am Twister, dunkel wo nichts liegt, pulsiert bei MAP');
ctx.device('id',foreign.id);run();
// alle Controller: jeder Platz erreicht seinen Regler, Potis holen erst ab
for(let k=1;k<8;k++){ctx.click('controller',k);run();const C=ctx.CTL[k];ctx.device('id',T['BUCK-IT'].id);run();ctx.device('id',T['TRI-MOO'].id);run();assert(new Set(C.t.map(String)).size==C.t.length);assert(C.t.length==16||C.t.length==32);assert(C.b.length==16);
 C.t.forEach((t,i)=>{const nm=data['TRI-MOO'].k[i];if(!nm)return;const key=t.join('_');const o=T['TRI-MOO'].parameters.find(x=>x.name==nm);clock+=1000;change(o,0.5);
  if(C.rel&&i<C.rel){midi(key,1);assert(o.value>.5&&o.value<.55);midi(key,127);midi(key,127);assert(o.value<.5,nm)}
  else if(!C.fb){midi(key,5);assert.equal(o.value,.5,'springt '+C.name);midi(key,30);assert.equal(o.value,.5);midi(key,80);assert(Math.abs(o.value-80/127)<.001,C.name+' '+nm)}
  else{midi(key,70);assert(Math.abs(o.value-70/127)<.001)}});
 console.log('ok ',C.name)}
// Twister mit verstellten Kanaelen: Drehen auf 14, Druecken auf 9
{ctx.click('controller',0);run();assert.equal(ctx.bch[0],-1);ctx.device('id',T['DUB-BULL'].id);run();ctx.device('id',T['LACTIC-ACID'].id);run();const o=T['LACTIC-ACID'].parameters.find(x=>x.name=='Cutoff');sent.length=0;
 midi('189_0',40);assert.equal(ctx.chanOf(0),13);midi('189_0',41);assert(Math.abs(o.value-41/127)<.001);assert(sent.some(x=>x[0]==189),'Ringe auf Kanal 14');
 const on=T['LACTIC-ACID'].parameters[0],a=on.value;midi('184_15',127);assert.notEqual(on.value,a);midi('184_15',0);midi('189_0',44);assert(Math.abs(o.value-44/127)<.001);
 clock+=1000;sent.length=0;change(o,1);assert(sent.some(x=>x+''=='189,0,127'));sent.length=0;ctx.device('id',T['DUB-BULL'].id);run();assert(sent.some(x=>x[0]==184&&x[1]==0&&x[2]==32),'Farbe auf dem Drueck-Kanal');assert(!sent.some(x=>x[0]==177),'nichts auf Kanal 2');ctx.device('id',T['LACTIC-ACID'].id);run();console.log('ok  Twister auf Kanal 14: selbst erkannt');
 clock+=1000;change(o,.34);for(let n=0;n<12;n++){clock+=100;midi('189_0',n%2?65:65)}assert(o.value>.38&&o.value<.5,'relativ '+o.value);for(let n=0;n<30;n++){clock+=100;midi('189_0',63)}assert(o.value<.3,'relativ zurueck '+o.value);assert(out.some(x=>x[1]=='came'&&x[2]==189&&x[3]==0));console.log('ok  Twister im relativen Modus')}
// Tims Twister: Bank 2 auf Kanal 8, Bank 1 auf Kanal 14. Er steht beim Laden auf Bank 2
{ctx.click('controller',0);run();const P=n=>T['LACTIC-ACID'].parameters.find(x=>x.name==n);ctx.setpage(0);run();sent.length=0;out.length=0;
 midi('183_16',62);midi('183_16',64);assert.equal(ctx.page,1,'Seite folgt der Bank');assert(out.some(x=>x[1]=='setpage'&&x[2]==1));midi('183_16',66);assert(Math.abs(P('Notes').value-66/127)<.001,'Notes '+P('Notes').value);
 assert(sent.some(x=>x[0]==183&&x[1]==17),'Ringe von Bank 2 auf Kanal 8');assert(!sent.some(x=>x[0]>=176&&![177,178,181,183].includes(x[0])),'sonst nirgends Ringe');
 let v=Math.round(P('Cutoff').value*127);midi('189_0',v||1);midi('189_0',(v||1)+1);assert.equal(ctx.page,0);assert(Math.abs(P('Cutoff').value-((v||1)+1)/127)<.001,'Bank 1 geht auch');
 v=Math.round(P('Notes').value*127);midi('183_16',v-1);assert.equal(ctx.page,1);assert(Math.abs(P('Notes').value-(v-1)/127)<.001);
 sent.length=0;v=Math.round(P('Resonance').value*127);midi('186_33',v+2);midi('186_33',v+3);assert.equal(ctx.page,0,'Bank 3 ist Seite 1');assert(Math.abs(P('Resonance').value-(v+3)/127)<.001);assert(sent.some(x=>x[0]==186&&x[1]==32),'Ringe Bank 3');
 sent.length=0;const m=P('Accent Hold'),was=m.value;midi('156_36',127);assert.notEqual(m.value,was,'Druecken als Note');midi('156_36',0);assert(sent.some(x=>x[0]==156&&x[1]==33),'Farben als Note');assert(sent.some(x=>x[0]==178&&x[1]==33));
 const mm=out.filter(x=>x[0]==5).pop()[1];ctx.pst=[0,0,0,0];ctx.memory(mm);run();assert.equal(ctx.pst[2],156,'gemerkt');
 // Bankwechsel auf Kanal 11: erst 0, dann 127
 ctx.click('controller',0);run();ctx.setpage(0);midi('189_0',60);midi('189_0',61);assert.equal(ctx.page,0);clock+=1000;const st0=JSON.stringify(T['LACTIC-ACID'].parameters.map(x=>x.value));
 midi('186_0',0);midi('186_1',127);assert.equal(ctx.sys,10);assert.equal(ctx.page,1,'Bankwechsel sofort');assert.equal(JSON.stringify(ctx.pst),'[0,0,0,0]');clock+=1000;midi('186_1',0);midi('186_0',127);assert.equal(ctx.page,0);
 assert.equal(JSON.stringify(T['LACTIC-ACID'].parameters.map(x=>x.value)),st0,'Bankwechsel stellt nichts um');sent.length=0;clock+=1000;midi('184_4',127);midi('184_4',0);assert.equal(ctx.pst[0],184);assert(sent.some(x=>x[0]==184&&x[1]==1),'Farben');assert(!sent.some(x=>x[0]==186));
 console.log('ok  jede Bank mit eigenem Kanal, Anzeige folgt der Bank')}
{const A=T['LACTIC-ACID'],B=T['HERD-AGAIN'],par=(d,n)=>['id',d.parameters.find(x=>x.name==n).id];ctx.device('id',A.id);run();ctx.device('id',B.id);run();assert.equal(ctx.cow,'HERD-AGAIN');
 clock+=2000;change(A.parameters.find(x=>x.name=='Cutoff'),.61);run();assert.equal(ctx.cow,'LACTIC-ACID','Regler im Fenster angefasst');const q=n=>B.parameters.find(x=>x.name==n);clock+=100;for(let i=0;i<20;i++){clock+=100;change(q('Dirt'),i/20);run()}assert.equal(ctx.cow,'HERD-AGAIN');clock+=5000;q('Mix').automation_state=1;ctx.device('id',A.id);run();clock+=5000;change(q('Mix'),.2);run();assert.equal(ctx.cow,'LACTIC-ACID','Automation wechselt nicht');clock+=5000;
 ctx.click('lock',0);clock+=5000;change(q('Dirt'),.9);run();assert.equal(ctx.cow,'LACTIC-ACID');ctx.click('lock',0);run();console.log('ok  wechselt auch, wenn man im Plugin-Fenster dreht')}
console.log('Alles bestanden');
