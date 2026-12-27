# Geometry of the ZAPSTOCK front panel: one source for the renderer, the mockup and (later) the plugin.
import json
W,H=1440,978; DY=18 # everything below the header sits 18 lower than in the first design, to make room for the line under the name
C=[] # controls: id,label,kind,x,y,r,label y
def add(i,l,k,x,y,r=0,ly=0,**e): C.append(dict(id=i,label=l,kind=k,x=x,y=y+DY,r=r,ly=ly+DY if ly else 0,**e))
for c,y0 in ((1,390),(2,530)):
    p=f'c{c}_'; cy=y0+66; ly=y0+117
    add(f'hit{c}','HIT','button',84,cy+2,28,ly); add(f'sel{c}','','button',146,cy-18,11,0) # channel on the keys and the lower plate
    add(p+'mode','OSC MODE','dial',228,cy,27,ly)
    for i,l,x,r in (('tune','TUNE',336,38),('decay','DECAY',428,38),('width','WIDTH',520,38),('sweep_speed','SPEED',608,18),('sweep_range','RANGE',674,27),('lfo_speed','SPEED',840,18),('lfo_depth','DEPTH',908,27),('output','OUTPUT',1118,27)): add(p+i,l,'knob',x,cy,r,ly) # weighted: what makes the sound is big
    add(p+'sweep_dir','','toggle3',738,cy,.62); add(p+'lfo_wave','','toggle3',980,cy,.62); add(p+'sh','S/H','toggle',1044,cy-2,.62,ly)
    for i,l,x in (('pan','PAN',1190),('sense','SENSE',1248),('pedal','PEDAL',1308)): add(p+i,l,'knob',x,cy+2,18,ly)
    add(p+'mute',f'CH {c}','toggle',1364,cy-2,.62,ly)
X=lambda i:82+i*71.9
def row(cy,ly,items):
    for i,it in enumerate(items):
        if it is None: continue
        d,l,k=it; add(d,l,k,round(X(i),1),cy,(27 if d in BIG else 18) if k in('knob','select') else .58,ly)
BIG={'fm','noise','penv_amt','flt_cut','flt_res','lfo2_rate','lfo2_depth','sat'}
K,S,T='knob','select','toggle'
add('play','CHANNEL','toggle3',118,727,.58,773)
row(727,773,[None,None,('osc1_wave','OSC 1',S),('osc2_wave','OSC 2',S),('phase','PHASE',S),('osc_mix','MIX',K),('osc2_detune','DETUNE',K),('fm','FM',K),('noise','NOISE',K),('penv_amt','PUNCH',K),('penv_time','TIME',K),('attack','ATTACK',K),('hold','HOLD',K),('curve','CURVE',K),('gate','GATE',T),('release','RELEASE',K)])
row(843,887,[('flt_type','FILTER',S),('flt_cut','CUTOFF',K),('flt_res','RESO',K),('flt_drive','DRIVE',K),('flt_env','ENV',K),('lfo2_wave','WAVE',S),('lfo2_dest','TARGET',S),('lfo2_sync','START',T),('lfo2_rate','RATE',K),('lfo2_depth','DEPTH',K),('sh_mode','CLOCK',T),('sh_amt','RANGE',K),('drift','DRIFT',K),('sat','SAT',K),('clip','CLIP',K),('spread','SPREAD',K)])
for d,l,x,cy,r,ly in (('master','LEVEL',1284,727,27,773),('stereo','WIDTH',1364,727,18,773),('velocity','VELOCITY',1323,843,18,887)): add(d,l,K,x,cy,r,ly)
add('random','RANDOM','button',1311,160,40,224); add('undo','UNDO','button',1262,311,19,346); add('save','SAVE','button',1360,311,19,346)
for i,l,x in (('rnd1','1',1262),('rnd12','1+2',1311),('rnd2','2',1360)): add(i,l,'button',x,254,11,277) # which channels RANDOM rolls
for ch in range(2):
    for i in range(8): add(f'meter{ch}_{i}','','led',(405 if ch==0 else 625)+i*26,372,6.5)
PLATES=[[1206,98+DY,210,262],[24,390+DY,1392,132],[24,530+DY,1392,132],[24,670+DY,1192,232],[1224,670+DY,192,232]]
BADGE=[1170,26,230,66]; FOOT=949 # foot line: SIZE left, LOOKS in the middle, MOD right (places from the design pack, spread to 1440)
SIZE=[108,140]; LOOKS=[723,755,787]; MOD=1380; TITLEW=574 # the wider one of name and line below
add('modsw','','toggle',MOD,FOOT-DY,.51,0)
def dev(w,h,r,screen,plates,screws,knobs,buttons,leds,toggles,**e): return dict(w=w,h=h,r=r,paint=[.62,.27,.004],wood='eiche',woodseed=2,fur='fleckvieh',furseed=5,screen=screen,plates=plates,screws=screws,sr=.075,knobs=knobs,buttons=buttons,leds=leds,toggles=toggles,**e)
xyr=lambda *k:[[c['x'],c['y'],c['r']] for c in C if c['kind'] in k and c['id']!='modsw']
MET=[390,358+DY,830,388+DY]; MODR=[1345,FOOT-34,1415,FOOT+28] # on the casing, so needed in every look
D=dev(W,H,8,[40,112+DY,1130,232],PLATES,[[x,y,1] for a in PLATES for x in (a[0]+15,a[0]+a[2]-15) for y in (a[1]+15,a[1]+a[3]-15)],xyr('knob','select','dial'),xyr('button'),xyr('led'),xyr('toggle','toggle3')+[[MOD,FOOT,.51,None,1]],ledz=1,badge=BADGE,
  minis=[[x,FOOT,12,0] for x in SIZE]+[[x,FOOT,12,n] for x,n in zip(LOOKS,('metall','holz','fell'))],patches=[[22,10,TITLEW+36,97],[31,FOOT-18,134,36],[628,FOOT-18,185,36],[1298,FOOT-18,118,36]])
D['parts_b']=[MET,MODR,[40,402+DY,182,646+DY],[690,410+DY,790,642+DY],[930,410+DY,1096,642+DY],[1318,410+DY,1410,642+DY],[1210,102+DY,1412,340+DY],[70,680+DY,166,774+DY],[1034,680+DY,1132,774+DY],[530,796+DY,636,888+DY],[748,796+DY,852,888+DY]]
D['parts_c']=[[690,410+DY,790,642+DY],[930,410+DY,1030,642+DY],[70,680+DY,166,774+DY]]
D['parts_b_holz']=D['parts_b_fell']=[MET,MODR]
g=(1360-64)/8; CX=[104+g*(i+.5) for i in range(8)]
M=dev(1440,376,12,[40,76,1360,164],[[round(x-(g-8)/2),264,round(g-8),98] for x in CX],[],[[x-30,311,15.5] for x in CX]+[[x+32,304,22.5] for x in CX],[[1266,34,17],[1376,34,17]],[[x-60,280,6] for x in CX],[],ledz=1,patches=[[24, 4, 222, 55],[1162, 4, 248, 55]])
M['parts_b']=[[CX[0]-90,264,CX[7]-40,298],[1236,6,1406,62]]; M['parts_b_holz']=M['parts_b_fell']=[[1236,6,1406,62]]
if __name__=='__main__':
    for n,d in (('main',D),('milk',M)): json.dump(d,open(f'{n}.json','w'))
    print(len(C))
