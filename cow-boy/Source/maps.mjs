// Macht aus maps_data.js (dieselben Daten wie im Mockup) die kompakte Tabelle fuers Device
import fs from 'fs';
const src=fs.readFileSync(new URL('maps_data.js',import.meta.url),'utf8');
const {COWS,farbe}=new Function(src+';return{COWS,farbe}')();
const grid=s=>{const r=(s||'').split('|');return[0,1,2,3].flatMap(i=>{const c=(r[i]||'').split(',');return[0,1,2,3].map(k=>(c[k]||'').replace('*',''))})};
const push=s=>{const a=Array(16).fill('');(s||'').split(',').forEach(x=>{const m=x.match(/^(\d+)=(.*)$/);if(m)a[m[1]-1]=m[2]});return a};
const out={};
for(const c in COWS){const d=COWS[c],k=[...grid(d[1]),...grid(d[2])];
 out[c]={k,p:[...push(d[3]),...push(d[5])],c:k.map(farbe)}}
process.stdout.write(JSON.stringify(out));
