// Mit Netz immer der neueste Stand, ohne Netz der zuletzt geladene
const C='tf1',GRUND=['./','app.webmanifest','icon-192.png','icon-180.png'];
self.addEventListener('install',e=>{self.skipWaiting();e.waitUntil(caches.open(C).then(c=>c.addAll(GRUND)))});
self.addEventListener('activate',e=>e.waitUntil(caches.keys().then(k=>Promise.all(k.filter(x=>x.startsWith('tf')&&x!=C).map(x=>caches.delete(x)))).then(()=>self.clients.claim())));
self.addEventListener('fetch',e=>{const u=new URL(e.request.url);if(e.request.method!='GET')return;
 if(/^fonts\.(googleapis|gstatic)\.com$/.test(u.hostname)){e.respondWith(caches.open(C).then(async c=>{const h=await c.match(e.request);if(h)return h;const r=await fetch(e.request);if(r.ok||r.type=='opaque')c.put(e.request,r.clone());return r}));return}
 if(!u.href.startsWith(self.registration.scope))return;
 const key=e.request.mode=='navigate'?new URL('./',self.registration.scope).href:e.request;
 e.respondWith((async()=>{const c=await caches.open(C),alt=await c.match(key),netz=fetch(e.request,{cache:'no-cache'}).then(r=>{if(r.ok)c.put(key,r.clone());return r});
  if(!alt)return netz;netz.catch(()=>{});
  return Promise.race([netz.then(r=>r.ok?r:alt),new Promise(z=>setTimeout(()=>z(alt),4000))]).catch(()=>alt)})())});
