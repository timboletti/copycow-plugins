// Fuehrt den GenExpr-Code von Source/engine.py in Node aus
const fs=require('fs');
module.exports=function(file,noise,sr){ let src=fs.readFileSync(file,'utf8');const H={},P={};
 src=src.replace(/^History (\w+)\((.*?)\);$/gm,(m,n,v)=>{H[n]=+v;return''}).replace(/^Param (\w+)\((.*?)\);$/gm,(m,n,v)=>{P[n]=+v;return''});
 const O={}; const vars=new Set([...src.matchAll(/^\t*(\w+) = /gm)].map(m=>m[1]).filter(n=>!(n in H)&&!/^out\d+$/.test(n)));
 for(const v of vars) if(v in P) throw Error('Name doppelt: '+v);
 const io=src.replace(/\bout(\d+) = /g,'O[$1] = ').replace(/\bh_(\w+)/g,'H.h_$1');
 const fn=new Function('H','P','O','noise','samplerate','abs','min','max','exp','pow','sin','cos','floor','wrap','clamp',
  Object.keys(P).map(n=>`const ${n}=P.${n}`).join(';')+';let '+[...vars].join(',')+';'+io);
 return {H,P,O,step(){fn(H,P,O,noise,sr,Math.abs,Math.min,Math.max,Math.exp,Math.pow,Math.sin,Math.cos,Math.floor,(x,a,b)=>a+((x-a)%(b-a)+(b-a))%(b-a),(x,a,b)=>Math.min(b,Math.max(a,x)));return O}};
};
