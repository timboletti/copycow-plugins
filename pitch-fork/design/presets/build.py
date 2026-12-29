# presets.txt -> Source/plugin/PresetData.inc.  Aufruf: python3 design/presets/build.py (im Projektordner)
# Kurven: sin tri up down hump dip zap scoop | s:Halbtonstufen (0*3 = dreimal) | g:Halbtoene gleitend | p:x y Biegung Stufe, ...
# R Range, D Depth, r Rate, F Feel, sm/at/re Glaettung, hu/dr/mu/st/sd Variation, sc Skala, so/sp Stereo, dk/sn/sx DRUNK, STONED, SPACED OUT, lf/lr/ls LFO, fo/link/dv/mx Klang,
# ch Tape, sy/fr freie Rate, th Schwelle, ev Every, len Laenge, AU = startet bei jedem Anschlag, m:Form,Ziel,Staerke,Tempo = MILKSHAKE (f0.5 = Hertz)
import re,math
F={'sin':'0 0 -0.15; 0.25 1 0.15; 0.5 0 -0.15; 0.75 -1 0.15; 1 0','tri':'0 0; 0.25 1; 0.75 -1; 1 0','up':'0 0; 1 1','down':'0 1; 1 0','hump':'0 0; 0.5 1; 1 0','dip':'0 0; 0.5 -1; 1 0','zap':'0 1 -0.55; 0.6 0; 1 0','scoop':'0 -1 -0.35; 0.7 0; 1 0'}
K=dict(R='range',D='depth',r='rate',sm='smoothing',at='attack',re='release',hu='humanize',dr='drift',mu='mutate',st='stepChance',sd='seed',sc='scale',so='stereoOffset',sp='stereoSpread',lf='lfoDepth',lr='lfoRate',ls='lfoShape',fo='formant',link='formantLink',dv='drive',mx='mix',ch='character',tr='trigger',dk='drunk',sn='stoned',sx='spaced',sy='sync',fr='freeRate',th='threshold',ev='every',len='length')
SH=['Sine','Triangle','SawUp','SawDown','Square','Random','Wander','Follow','Hit','Dice']; TG=['tPitch','tDepth','tSmooth','tMutate','tDrift','tPhase','tSpread','tFormant','tDrive','tMix','tLevel','tRate','tFine','tMotion','tHumanize','tSteps','tAttack','tRelease','tLength','tThresh','tOffset','tLfoDepth','tLfoRate','tDrunk','tStoned','tSpaced']+[f'tMod{i}{w}' for w in ('Rate','Depth') for i in range(1,9)]
# Tempo 0 bis 15 = die 16 Notenwerte bis 1.12, hier als Stelle in der Liste mit 30 Werten (milkshake.h)
N30=[0,2,4,7,9,12,14,15,17,19,20,21,23,24,25,26]
g=lambda v:f'{v:.5g}'
out=[]; cat=''; seen={}
for n,l in enumerate(open('design/presets/presets.txt'),1):
    l=l.strip()
    if not l or l[0]=='#': continue
    if l[0]=='[': cat=l[1:-1]; continue
    name,cv,*ps=l.split('|'); ps=ps[0].split() if ps else []; v={}
    if cv in F: c=F[cv]
    elif cv[:2]=='p:': c='; '.join(x.strip() for x in cv[2:].split(','))
    else:
        q=[]
        for t in cv[2:].split(): a,_,b=t.partition('*'); q+=[float(a)]*int(b or 1)
        r=max(map(abs,q)); v['range']=r
        if cv[0]=='s': c='; '.join([f'{g(i/len(q))} {g(a/r)} 0 1' for i,a in enumerate(q)]+[f'1 {g(q[0]/r)}'])
        else: c='; '.join(f'{g(i/(len(q)-1))} {g(a/r)}' for i,a in enumerate(q))
    m=0
    for p in ps:
        if p=='AU': v.update(sync=0,trigger=1,loop=0,threshold=-30); continue
        if p in('Fd','Ft'): v['feel']='dt'.index(p[1])+1; continue
        if p[:2]=='m:':
            m+=1; s,t,d,r=p[2:].split(','); free=r[0]=='f'; v.update({f'mod{m}Shape':SH.index(s),f'mod{m}Target':TG.index(t),f'mod{m}Depth':float(d),f'mod{m}Sync':0 if free else 1,f'mod{m}Rate':math.log(float(r[1:])/.02)/math.log(2000) if free else N30[int(r)]/29}); continue
        k,x=re.fullmatch(r'([A-Za-z]+)(-?[\d.]+)',p).groups(); x=float(x)
        if k=='ev': x=math.log2(x)
        v[K[k]]=x
    key=(c,tuple(sorted(v.items()))); dup=seen.get(key); dup and print("DOPPELT",name,"=",dup); seen[key]=name
    out.append(f'    "{name}|{cat}|{c}|'+';'.join(f'{a}={g(b)}' for a,b in v.items())+'",')
open('Source/plugin/PresetData.inc','w').write('// Automatisch erzeugt von design/presets/build.py aus presets.txt\n'+'\n'.join(out)+'\n'); print(len(out))
