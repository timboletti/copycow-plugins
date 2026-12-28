#!/usr/bin/env python3
# Writes Source/Presets.inc: the factory presets named in keep.json. families.py still describes 420 sounds; in 1.8.0 all of
# them were rendered with the same piece of music and only those that differ audibly were kept.
# Every family of sounds is designed by hand below; a~b is a range, a|b a choice. For each name the script takes the
# variant that is furthest away from everything chosen so far, skipping seeds listed in rejected.json (levels, see Tests).
import json,math,os,random,re,sys
here=os.path.dirname(os.path.abspath(__file__)); rej=set(map(tuple,json.load(open(here+'/rejected.json')))) if os.path.exists(here+'/rejected.json') else set()
P=dict(freak=(0,1),density=(0,1),size=(0,1),shape=(0,1),time=(0,1),pitch=(-24,24),rsize=(-1,1),rshape=(-1,1),rtime=(-1,1),rpitch=(-1,1),mode=(0,1),seed=(0,2),rate=(0,9),sense=(0,1),scale=(0,6),flip=(0,1),hop=(0,1),hiccup=(0,1),glide=(0,1),wander=(0,1),moo=(0,1),feedback=(0,1),reverb=(0,1),quality=(0,3),mix=(0,1))
D=dict(freak=1,density=.82,size=.72,shape=.6,time=.12,rtime=.15,rate=7,sense=.6,mix=.5)
INT={'mode','seed','rate','scale','quality'}
NOTE='C C# D D# E F F# G G# A A# B'.split()
def hz(n): m=re.match(r'([A-G]#?)(\d)$',n); return 440*2**((NOTE.index(m[1])+12*(int(m[2])+1)-69)/12)
def val(k,t,r):
    t=r.choice(t.split('|'))
    if t[0]=='@': f=hz(t[1:]); return .5-math.log2(f*4)/18        # tuned delay, bright milk (4 s buffer)
    if t[0]=='%': f=hz(t[1:]); return math.log2(130.8/f)/16        # tuned stream of grains
    if '~' in t: a,b=map(float,t.split('~')); return a+(b-a)*r.random()
    return float(t)
def variant(spec,r):
    v={};m=[]
    for tok in spec.split():
        k,t=tok.split('=')
        if re.match(r'm\d$',k):
            sh,tg,dp,rt=t.split(':'); sh=r.choice(sh.split('|')); tg=r.choice(tg.split('|')); d=val('',dp,r); n=k[1]; free=rt[0]=='f'; q=val('',rt[1:] if free else rt,r)
            m.append(f'mod{n}Shape={sh} mod{n}Target={tg} mod{n}Depth={d:.2f} mod{n}Rate={q if free else round(q)/15:.4f} mod{n}Sync={0 if free else 1}'); v[k+sh+tg]=d
        else:
            x=val(k,t,r); v[k]=round(x) if k in INT else x
    return v,m
def text(v,m):
    o=[]
    for k in P:
        if k in v and abs(v[k]-D.get(k,0))>1e-6: o.append(f'{k}={v[k]:d}' if k in INT else f'{k}='+(f'{v[k]:.4f}' if k=='density' else f'{v[k]:.2f}').rstrip('0').rstrip('.'))
    return ' '.join(o+m)
def dist(a,b):
    s=0
    for k in set(a)|set(b):
        if k in P: lo,hi=P[k]; q=(a.get(k,D.get(k,0))-b.get(k,D.get(k,0)))/(hi-lo); s+=min(1,(q*(1.5 if k not in INT else 1))**2) if k not in INT else (.35 if q else 0)
        else: s+=.5*(a.get(k,0)-b.get(k,0))**2+(.3 if (k in a)!=(k in b) else 0)
    return s
exec(open(here+'/families.py').read())
out=[]; names=set()
for cat,old,fam in CATS:
    done=[]; rows=[(n,t,None) for n,t in old]
    for spec,ns in fam:
        ns=[n.strip() for n in ns.split(',')]
        for n in ns:
            best=None
            for s in range(60):
                if (n,s) in rej: continue
                r=random.Random(f'{n}/{s}'); v,m=variant(spec,r); d=min([dist(v,w) for w in done] or [1]);
                if best is None or d>best[0]: best=(d,s,v,m)
            done.append(best[2]); rows.append((n,text(best[2],best[3]),best[1]))
    assert len(rows)==30,(cat,len(rows))
    for n,t,s in rows:
        assert n not in names,n; names.add(n); assert len(n)<=26,n; out.append((cat,n,t,s))
assert len({t for _,_,t,_ in out})==len(out)
keep=json.load(open(here+'/keep.json')); assert set(keep)<=names and len(set(keep))==len(keep) and out[0][1] in keep; out=[o for o in out if o[1] in set(keep)]
with open(here+'/../Source/Presets.inc','w') as f:
    f.write('// Written by tools/make_presets.py, do not edit by hand. { category, name, values that differ from the defaults }\n')
    for c,n,t,_ in out: f.write(f'{{ "{c}", "{n}", "{t}" }},\n')
json.dump([[n,s] for _,n,_,s in out],open(here+'/seeds.json','w')); print(len(out),'presets')
