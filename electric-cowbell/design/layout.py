# Geometry of the ELECTRIC-COWBELL front panel: one source for the renderer, the mockup and the plugin.
# Two blocks side by side, one per channel: screen, meter and controls in one column. RANDOM in a strip below.
import json
W,H=1440,921
C=[] # controls: id,label,kind,x,y,r,label y
def add(i,l,k,x,y,r=0,ly=0): C.append(dict(id=i,label=l,kind=k,x=x,y=y,r=r,ly=ly))
BLOCK=[24,728]; BW=688; R1,R2,R3=452,578,692 # block positions and the three rows
for c,x0 in zip((1,2),BLOCK):
    p=f'c{c}_'; K,T='knob','toggle'
    def a(i,l,k,x,y,r,ly=0): add(i,l,k,x0+x,y,r,ly)
    a(f'hit{c}','HIT','button',62,R1+2,28,R1+51); a(f'sel{c}','','button',121,R1-18,11) # sel: channel on the keys
    a(p+'mode','OSC MODE','dial',200,R1,27,R1+51)
    for i,l,x,r in (('tune','TUNE',312,38),('decay','DECAY',404,38),('width','WIDTH',496,38),('output','OUTPUT',584,27)): a(p+i,l,K,x,R1,r,R1+51) # weighted: what makes the sound is big
    a(p+'mute',f'CH {c}',T,648,R1-2,.62,R1+51)
    for i,l,x,r in (('sweep_speed','SPEED',62,23),('sweep_range','RANGE',142,27),('lfo_speed','SPEED',334,23),('lfo_depth','DEPTH',414,27)): a(p+i,l,K,x,R2,r,R2+42)
    a(p+'sweep_dir','',T,222,R2,.62); a(p+'lfo_wave','',T,494,R2,.62); a(p+'sh','S/H',T,606,R2-2,.62,R2+42)
    for i,l,x,r in (('osc1_wave','WAVE',62,23),('osc_mix','MIX',142,27),('osc2_detune','DETUNE',222,23),('fm','FM',302,23),('noise','NOISE',382,23),('pan','PAN',484,20),('sense','SENSE',558,20),('pedal','PEDAL',632,20)): a(p+i,l,K,x,R3,r,R3+42)
RY=809 # the RANDOM strip
for i,l,x in (('rnd1','1',98),('rnd12','1+2',156),('rnd2','2',214)): add(i,l,'button',x,RY,13,RY+41) # which channels RANDOM rolls
add('amount','AMOUNT','knob',560,RY-6,27,RY+41); add('random','RANDOM','button',720,RY-6,31,RY+43)
for i,l,x in (('keep1','TUNE',850),('keep2','DECAY',915),('keep3','TONE',980),('keep4','MOVE',1045)): add(i,l,'button',x,RY,13,RY+41) # lit: RANDOM leaves it alone
add('undo','UNDO','button',1146,RY-3,19,RY+41); add('save','SAVE','button',1222,RY-3,19,RY+41); add('master','LEVEL','knob',1328,RY-6,27,RY+41)
METER=[277,981]
for ch in range(2):
    for i in range(8): add(f'meter{ch}_{i}','','led',METER[ch]+i*26,358,6.5)
PLATES=[[x,376,BW,376] for x in BLOCK]+[[24,766,1392,100]]
SCREENS=[[x+16,130,BW-32,200] for x in BLOCK]; LCD=[278,789,188,30]
BADGE=[1170,26,230,66]; FOOT=892 # foot line: SIZE left, LOOKS in the middle, MOD right (places from the design pack, spread to 1440)
SIZE=[108,140]; LOOKS=[723,755,787]; MOD=1380; TITLEW=574 # the wider one of name and line below
add('modsw','','toggle',MOD,FOOT,.51,0)
def dev(w,h,r,screen,plates,screws,knobs,buttons,leds,toggles,**e): return dict(w=w,h=h,r=r,paint=[.62,.27,.004],wood='eiche',woodseed=2,fur='fleckvieh',furseed=5,screen=screen,plates=plates,screws=screws,sr=.075,knobs=knobs,buttons=buttons,leds=leds,toggles=toggles,**e)
xyr=lambda *k:[[c['x'],c['y'],c['r']] for c in C if c['kind'] in k and c['id']!='modsw']
MET=[[x-17,340,x+199,376] for x in METER]; MODR=[1345,FOOT-34,1415,FOOT+28] # on the casing, so needed in every look
D=dev(W,H,8,None,PLATES,[[x,y,1] for a in PLATES for x in (a[0]+15,a[0]+a[2]-15) for y in (a[1]+15,a[1]+a[3]-15)],xyr('knob','select','dial'),xyr('button'),xyr('led'),xyr('toggle','toggle3')+[[MOD,FOOT,.51,None,1]],ledz=1,badge=BADGE,screens=SCREENS,lcds=[LCD],
  minis=[[x,FOOT,12,0] for x in SIZE]+[[x,FOOT,12,n] for x,n in zip(LOOKS,('metall','holz','fell'))],patches=[[22,10,TITLEW+36,97],[31,FOOT-18,134,36],[628,FOOT-18,185,36],[1298,FOOT-18,118,36]])
D['parts_b']=[*MET,MODR,*[[x0+a,b,x0+c,d] for x0 in BLOCK for a,b,c,d in ((16,408,144,500),(608,410,686,490),(182,536,262,620),(454,536,534,620),(566,534,646,618))],[76,786,236,832],[670,752,770,854],[828,786,1068,832],[1112,772,1256,840]]
D['parts_b_holz']=D['parts_b_fell']=[*MET,MODR]
g=(1360-64)/8; CX=[104+g*(i+.5) for i in range(8)]
M=dev(1440,376,12,[40,76,1360,164],[[round(x-(g-8)/2),264,round(g-8),98] for x in CX],[],[[x-30,311,15.5] for x in CX]+[[x+32,304,22.5] for x in CX],[[1266,34,17],[1376,34,17]],[[x-60,280,6] for x in CX],[],ledz=1,patches=[[24, 4, 222, 55],[1162, 4, 248, 55]])
M['parts_b']=[[CX[0]-90,264,CX[7]-40,298],[1236,6,1406,62]]; M['parts_b_holz']=M['parts_b_fell']=[[1236,6,1406,62]]
if __name__=='__main__':
    for n,d in (('main',D),('milk',M)): json.dump(d,open(f'{n}.json','w'))
    print(len(C))
