// LOOKS und SIZE: genau ein Gehaeuse sichtbar, richtige Breite, gleicher Zustand nach dem Laden
const fs=require('fs'),vm=require('vm'),A=require('assert');const ev=[];
class LiveAPI{constructor(p){this.path='x'}get(){return [0]}}
const run=(first)=>{const vis={voll_metall:1},rect={};let width=954,size=0;const c=vm.createContext({LiveAPI,Math,outlet(o,...a){if(o==5){if(a[1]=='show')vis[a[2]]=1;if(a[1]=='hide')vis[a[2]]=0;if(a[1]=='sendbox')rect[a[2]]=a.slice(4)}if(o==6)width=a[1];if(o==1&&a[0]=='size')size=a[1];if(o==4)c[a[0]=='look'?'setlook':a[0]=='size'?'setsize':'nop'](a[1])},nop(){}});vm.runInContext(fs.readFileSync(__dirname+'/../build/ochs3_map.js','utf8'),c);return{c,st:()=>({bg:Object.keys(vis).filter(k=>/_/.test(k)&&vis[k]).join(),slots:vis['Depth 1'],width,size,hold:rect.Hold})}};
for(let l=0;l<3;l++)for(let z=0;z<2;z++){let d=run();d.c.init();d.c.pick('look',l);d.c.pick('size',z);const s=d.st();A.equal(s.bg,(z?'klein_':'voll_')+['metall','holz','fell'][l]);A.equal(s.width,z?314:954);
 let r=run();r.c.setlook(l);r.c.setsize(z);r.c.init();A.deepEqual(r.st(),s);console.log(JSON.stringify(s))}
let d=run();d.c.setlook(9);d.c.init();A.equal(d.st().bg,'voll_metall');console.log('ok');
