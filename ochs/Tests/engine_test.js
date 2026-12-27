// Rechnet den GenExpr-Code nach und vergleicht ihn mit der Anzeige. Danach Mapping-Logik mit einer nachgebauten LiveAPI
const B=__dirname+'/../build/';
const fs=require('fs'),vm=require('vm'),assert=require('assert');
let g=fs.readFileSync(B+'engine.genexpr','utf8');
fs.writeFileSync('/dev/null','');
function compile(src){
  const H=[],P=[]; let fn='';
  src=src.replace(/tri\(p\) \{[\s\S]*?\n\}/,m=>{fn='function '+m;return''});
  src=src.replace(/^History (\w+)\((.*?)\);$/gm,(m,n,v)=>{H.push([n,+v]);return''}).replace(/^Param (\w+)\((.*?)\);$/gm,(m,n,v)=>{P.push([n,+v]);return''});
  for(const [n] of H) src=src.replace(new RegExp('(^|\\n)'+n+' = ','g'),'$1S1.'+n+' = ');
  const code=`with(M){ ${fn}
  return function(S,Pm,O){ const S1=Object.assign({},S); with(Pm){ with(S){ ${src.replace(/^(\t*)([a-z]+\d*) = /gm,(m,t,n)=>n.startsWith('S1')?m:`${t}var ${n} = `).replace(/var (out\d+) = /g,'O.$1 = ')} } } return S1; } }`;
  const M={abs:Math.abs,min:Math.min,max:Math.max,exp2:x=>2**x,noise:()=>Math.random()*2-1,wrap:(x,a,b)=>x-Math.floor(x),clamp:(x,a,b)=>Math.min(b,Math.max(a,x)),samplerate:1000};
  return {run:new Function('M',code)(M),S:Object.fromEntries(H),P:Object.fromEntries(P)};
}
const E=compile(g);
// screen.js as reference
const mk=(f,x)=>{const c=vm.createContext(Object.assign({mgraphics:{init(){},redraw(){}},Math,console},x));vm.runInContext(fs.readFileSync(B+f,'utf8'),c);return c};
const sc=mk('ochs3_screen.js');
let S=E.S,Pm=E.P,O={},worst=0;
Object.assign(Pm,{rate:3,drift:40,driftsrc:4});
for(let r=0;r<3;r++){ for(let i=1;i<=8;i++){Pm['src'+i]=r*8+i-1;Pm['depth'+i]=i%2?80:-60;Pm['base'+i]=40+i;}
 for(const k in Pm) sc.p(k,Pm[k]);
 for(let n=0;n<20000;n++){ S=E.run(S,Pm,O); if(n>2&&n%37==0){ for(let i=1;i<=8;i++) sc.phase(i,O['out'+(i+8)]); for(let i=0;i<8;i++){const d=Math.abs(sc.value(i,0,3,0.05)-O['out'+(i+1)]);worst=Math.max(worst,d);} } } }
console.log('engine vs display, worst difference',worst); assert(worst<1e-9);
// rate check
Object.assign(Pm,{rate:5,drift:0}); let c=0,last=O.out9; for(let n=0;n<20000;n++){S=E.run(S,Pm,O); if(O.out9<last)c++; last=O.out9;} console.log('LFO1 @5Hz, cycles in 20 s:',c);
Pm.hold=1; S=E.run(S,Pm,O); let a=O.out9; for(let n=0;n<500;n++)S=E.run(S,Pm,O); assert(O.out9===a); 
Pm.shake=.3; S=E.run(S,Pm,O); S=E.run(S,Pm,O); assert(O.out9!==a); console.log('hold + shake ok');
let lo=9,hi=-9; Pm.hold=0;Pm.mn1=-24;Pm.rg1=48;Pm.src1=0;Pm.depth1=100;Pm.base1=50; for(let n=0;n<2000;n++){S=E.run(S,Pm,O);lo=Math.min(lo,O.out1);hi=Math.max(hi,O.out1)} console.log('range',lo.toFixed(2),hi.toFixed(2));
// mapping
const params={11:{path:'"live_set tracks 0 devices 1 parameters 3"',name:['Filter Freq'],min:20,max:135,value:60},12:{path:'"live_set tracks 0 devices 0 parameters 2"',name:['Rate'],min:0,max:1,value:.2}};
const log=[]; class LiveAPI{constructor(p){this.id=+String(p).replace('id ','');this.o=params[this.id];this.path=p=='this_device'?'"live_set tracks 0 devices 0"':this.o?this.o.path:''} get(k){return this.o?[].concat(this.o[k]):[0]}}
const m=mk('ochs3_map.js',{LiveAPI,outlet:(...a)=>log.push(a.join(' ')),post(){} });
const step=(t,f)=>{log.length=0;f();console.log(t,'=>',log.join(' | '))};
m.memory(2,11); m.random; step('load with saved mapping',()=>m.init()); step('map 3',()=>m.map(3)); step('own knob',()=>m.selected('id',12)); step('take over 11',()=>m.selected('id',11)); step('device off',()=>m.isActive(0)); step('on',()=>m.isActive(1)); step('target deleted',()=>m.memory(3,0)); step('random',()=>m.random()); step('moo',()=>m.moo(25));
