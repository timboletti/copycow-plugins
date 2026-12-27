import json
from PIL import ImageFont
W,H=1200,962
K,B,T='knob','button','toggle'
F=lambda s:ImageFont.truetype('../pack/BILLE-Tim.ttf',s)
BIG,MED,SML=50,37,26   # Verhaeltnis wie DESIGN.md (54, 40, 29), etwas kleiner, sonst passen 41 Bedienelemente nicht nebeneinander
# Reihe 1: Hauptregler. Reihen 2 und 3: Feineinstellung
rows=[
 dict(h=192,font=23,cy=106,ly=164,groups=[
  ('PITCH',[(K,'range','RANGE','+12 st',.625,BIG),(K,'depth','DEPTH','100 %',1,MED)]),
  ('TIME',[(K,'rate','RATE','1/2',.58,BIG),(K,'smoothing','SMOOTH','0.0 ms',0,MED)]),
  ('VARIATION',[(B,'randomize','RANDOMIZE','',0,36),(K,'mutate','MUTATE','0 %',0,BIG)]),
  ('VOICE',[(K,'formant','FORMANT','0.0 st',.5,MED),(K,'drive','DRIVE','0 %',0,MED)]),
  ('OUTPUT',[(K,'mix','DRY WET','100 %',1,BIG),(B,'bypass','ON','ON',1,33)])]),
 dict(h=124,font=15,cy=75,ly=106,groups=[
  ('PITCH',[(K,'fine','FINE','0 ct',.5),(K,'motion','MOTION','100 %',1),(K,'scale','SCALE SNAP','OFF',0)]),
  ('TIME',[(T,'sync','SYNC','ON',1),(K,'feel','FEEL','STRAIGHT',0),(K,'length','LENGTH','x1',0),(K,'phase','PHASE','0°',0),(T,'trigger','RETRIGGER','HOST',1),(K,'threshold','THRESH','-24.0 dB',.6),(K,'every','EVERY','1',0),(T,'loop','LOOP','ON',1)]),
  ('ENVELOPE',[(K,'attack','ATTACK','0.0 ms',0),(K,'release','RELEASE','0.0 ms',0),(B,'freeze','FREEZE','OFF',0)])]),
 dict(h=124,font=15,cy=75,ly=106,groups=[
  ('VARIATION',[(K,'randomAmount','AMOUNT','100 %',1),(K,'humanize','HUMANIZE','0 %',0),(K,'drift','DRIFT','0 %',0),(K,'stepChance','STEPS','0 %',0),(K,'seed','SEED','1',0),(T,'seedLock','LOCK','OFF',0)]),
  ('STEREO',[(K,'stereoOffset','OFFSET','0°',0),(K,'stereoSpread','SPREAD','0 ct',0)]),
  ('LFO',[(K,'lfoDepth','DEPTH','0 %',0),(K,'lfoShape','SHAPE','SINE',0),(T,'lfoSync','SYNC','OFF',0),(K,'lfoRate','RATE','2.00 Hz',.5)]),
  ('FORMANT',[(T,'formantLink','LINK','ON',1)]),
  ('ENGINE',[(T,'character','CHARACTER','CLEAN',1),(K,'quality','QUALITY','BALANCED',.5)]),
  ('OUTPUT',[(K,'gain','GAIN','0.0 dB',.667)])])]
screen=[40,130,1120,258]; plate=[24,418,1152,486]; FY=933   # Fusszeile, 29 unter der Platte
L=dict(w=W,h=H,r=8,paint=[0,.18,.175],screen=screen,plate=plate,badge=[930,26,230,66],wood='nussbaum',woodseed=1,fur='schwarzbunt',furseed=1,minis=[[108,FY,12,0],[140,FY,12,0],[603,FY,12,'metall'],[635,FY,12,'holz'],[667,FY,12,'fell']],patches=[[22,10,376,97],[31,FY-18,134,36],[508,FY-18,185,36],[1058,FY-18,118,36]],screws=[[43,437,1],[1157,437,1],[43,885,1],[1157,885,1]],knobs=[],buttons=[],toggles=[],leds=[[600+(i-3.5)*34,438,8] for i in range(8)],strips=[],grooves=[],ts=.7)
ctl=[]; X0,X1=54,1146; y=plate[1]+37
for ri,row in enumerate(rows):
    f=F(row['font']); gap=20 if ri<2 else 14; items=[i for g in row['groups'] for i in g[1]]
    rad=lambda i:i[5] if len(i)>5 else 23 if i[0]==B else SML
    base=[max(2*rad(i)+(6 if ri else 7),f.getlength(i[2])+8,len(i[3])*7.4+6) for i in items]
    base=[b+(12 if i[1]=='bypass' else 0) for b,i in zip(base,items)]   # ON nicht an DRY WET kleben
    extra=(X1-X0-gap*(len(row['groups'])-1)-sum(base))/len(items); print(ri,'Luft je Regler',round(extra,1)); assert extra>=0
    x=X0; k=0
    for gi,(name,its) in enumerate(row['groups']):
        gx=x
        for it in its:
            w=base[k]+extra; k+=1; cx=round(x+w/2,1); r=rad(it); L[{K:'knobs',B:'buttons',T:'toggles'}[it[0]]].append([cx,y+row['cy']]+([r] if it[0]!=T else []))
            ctl.append(dict(kind=it[0],id=it[1],label=it[2],value=it[3],pos=it[4],x=cx,y=y+row['cy'],r=r,ly=y+row['ly'],font=row['font'],w=w,group=name,vy=y+27)); x+=w
        L['strips'].append([gx,y+2,x-gx,34,name])
        if gi<len(row['groups'])-1: L['grooves'].append([x+gap/2-1,y+4,2,row['h']-14])
        x+=gap
    y+=row['h']+4
json.dump(L,open('main.json','w')); 
# MILKSHAKE-Schublade, auf 1200 verbreitert
CX,CW=170,132
D=json.load(open('../pack3/layout_milkshake.json')); D.update(w=W,paint=L['paint'],r=8,screen=[40,76,1120,164],screws=[],wood='nussbaum',fur='schwarzbunt',patches=[[24, 4, 222, 55],[922, 4, 248, 55]])
c=[CX+CW*i for i in range(8)]
D['knobs']=[[x-33,311,17] for x in c]+[[x+24,304,26] for x in c]; D['leds']=[[x-41,280,6] for x in c]; D['plates']=[[x-62,264,124,98] for x in c]; D['buttons']=[[1026,34,17],[1136,34,17]]
json.dump(D,open('shake.json','w')); json.dump(dict(layout=L,controls=ctl,shake=D,cx=c),open('controls.json','w'),indent=1,ensure_ascii=False); print(len(ctl))
