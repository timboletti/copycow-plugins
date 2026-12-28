# Geometry of the ELECTRIC-COWBELL front panel: one source for the renderer, the mockup and the plugin.
# Two columns, one per channel: screen with its narrow level screen, then the plates in the order of the sound. RANDOM and the output below.
import json
W,H=1440,923
C=[] # controls: id,label,kind,x,y,r,label y
def add(i,l,k,x,y,r=0,ly=0): C.append(dict(id=i,label=l,kind=k,x=x,y=y,r=r,ly=ly))
BLOCK=[24,728]; BW=688; G=8
P1,P2,P3,P4=(356,138),(502,118),(628,118),(754,114) # rows of plates: y, height
K,T='knob','toggle'; TAGS=[]; PLATES=[] # TAGS: the small black sign of each plate
def plate(x,row,w,t): PLATES.append([x,row[0],w,row[1]]); TAGS.append((x,row[0],t))
for c,x0 in zip((1,2),BLOCK):
    p=f'c{c}_'
    def a(i,l,k,x,y,r,ly=0): add(i,l,k,x0+x,y,r,ly)
    plate(x0,P1,BW,f'CHANNEL {c}'); y=P1[0]+60; l=P1[0]+121
    a(f'sel{c}','SELECT','button',62,P1[0]+66,13,l); a(f'hit{c}','HIT','button',164,y+4,26,l) # sel: channel on the keys
    a(p+'mode','OSC MODE','dial',276,y+4,27,l)
    for i,t,x in (('tune','TUNE',396),('decay','DECAY',500),('width','WIDTH',604)): a(p+i,t,K,x,y,40,l) # weighted: what makes the sound is big
    y=P2[0]+60; l=P2[0]+103
    plate(x0,P2,286,'SWEEP'); a(p+'sweep_speed','SPEED',K,64,y,23,l); a(p+'sweep_range','RANGE',K,146,y,23,l); a(p+'sweep_dir','',T,228,y,.62)
    plate(x0+294,P2,394,'LFO'); a(p+'lfo_speed','SPEED',K,294+64,y,23,l); a(p+'lfo_depth','DEPTH',K,294+146,y,23,l); a(p+'lfo_wave','',T,294+228,y,.62); a(p+'sh','S/H',T,294+322,y-4,.62,l)
    y=P3[0]+60; l=P3[0]+103
    plate(x0,P3,336,'SOUND')
    for i,t,x in (('osc1_wave','WAVE',58),('osc_mix','MIX',119),('osc2_detune','DETUNE',180),('fm','FM',241),('noise','NOISE',302)): a(p+i,t,K,x,y,22,l)
    plate(x0+344,P3,144,'TOUCH'); a(p+'sense','SENSE',K,344+56,y,20,l); a(p+'pedal','PEDAL',K,344+114,y,20,l)
    plate(x0+496,P3,192,'VOLUME'); a(p+'pan','PAN',K,496+46,y,20,l); a(p+'output','OUTPUT',K,496+102,y,22,l); a(p+'mute',f'CH {c}',T,496+156,y-4,.56,l)
plate(24,P4,1206,'LUCK'); plate(1238,P4,178,'OUTPUT')
RY=P4[0]+52; l=P4[0]+95
for i,t,x in (('rnd1','1',140),('rnd12','1+2',196),('rnd2','2',252)): add(i,t,'button',x,RY,13,l) # which channels RANDOM rolls
add('amount','AMOUNT','knob',590,RY-6,27,l); add('random','RANDOM','button',720,RY-8,26,l+2)
for i,t,x in (('keep1','TUNE',824),('keep2','DECAY',886),('keep3','TONE',948),('keep4','MOVE',1010)): add(i,t,'button',x,RY,13,l) # lit: RANDOM leaves it alone
add('undo','UNDO','button',1096,RY-4,18,l); add('save','SAVE','button',1168,RY-4,18,l); add('master','LEVEL','knob',1366,RY-2,26,l)
LEVELW=30; SCREENS=[[x+16,130,BW-32-LEVELW-42,200] for x in BLOCK]; LEVELS=[[x+BW-16-LEVELW,130,LEVELW,200] for x in BLOCK]; LCD=[312,P4[0]+31,176,30]
BADGE=[1170,26,230,66]; FOOT=895 # foot line: SIZE left, LOOKS in the middle, MOD right (places from the design pack, spread to 1440)
SIZE=[108,140]; LOOKS=[723,755,787]; MOD=1380; TITLEW=574 # the wider one of name and line below
add('modsw','','toggle',MOD,FOOT,.51,0)
def dev(w,h,r,screen,plates,screws,knobs,buttons,leds,toggles,**e): return dict(w=w,h=h,r=r,paint=[.62,.27,.004],wood='eiche',woodseed=2,fur='fleckvieh',furseed=5,screen=screen,plates=plates,screws=screws,sr=.075,knobs=knobs,buttons=buttons,leds=leds,toggles=toggles,**e)
xyr=lambda *k:[[c['x'],c['y'],c['r']] for c in C if c['kind'] in k and c['id']!='modsw']
MODR=[1335,FOOT-28,1425,FOOT+28] # on the casing, so needed in every look
D=dev(W,H,8,None,PLATES,[[x,y,1] for a in PLATES for x,y in ((a[0]+15,a[1]+a[3]-15),(a[0]+a[2]-15,a[1]+15))],xyr('knob','select','dial'),xyr('button'),[],xyr('toggle')+[[MOD,FOOT,.51,None,1,1]],ledz=1,badge=BADGE,screens=SCREENS+LEVELS,lcds=[LCD],
  minis=[[x,FOOT,12,0] for x in SIZE]+[[x,FOOT,12,n] for x,n in zip(LOOKS,('metall','holz','fell'))],patches=[[22,10,TITLEW+36,97],[31,FOOT-18,134,36],[628,FOOT-18,185,36],[1298,FOOT-18,118,36]])
D['parts_b']=[MODR,*[[x0+a,b,x0+c,d] for x0 in BLOCK for a,b,c,d in ((36,374,210,466),(188,520,268,604),(482,520,562,604),(576,516,656,600),(620,644,684,730))],[112,784,280,828],[676,752,764,840],[796,784,1038,828],[1066,774,1200,830]]
D['parts_b_holz']=D['parts_b_fell']=[MODR]
# MILK-SHAKE, the drawer to the right: measures of the design kit, rows stretched to this height
MW,TOP=424,102; PITCH=(H-TOP-79)/8; RND=H-37
row=[TOP+PITCH*i for i in range(8)]; o=(PITCH-88)/2 # o: everything in a row sits this much lower
M=dev(MW,H,8,[24,74,230,round(PITCH*8)+32],[[274,round(y+3+o),138,82] for y in row],[],[k for y in row for k in ([295,y+47+o,15.5],[349,y+37+o,22.5])],[[158,RND,17],[356,RND,17]],[[290,y+19+o,6] for y in row],[],ledz=0,patches=[[12,6,266,52],[36,RND-22,352,44]])
M['woodseed']=6; M['furseed']=8
M['parts_b']=M['parts_b_holz']=M['parts_b_fell']=[[280,TOP-4,302,H-79],[130,RND-28,186,RND+28],[328,RND-28,384,RND+28]]
if __name__=='__main__': json.dump(D,open('main.json','w')); json.dump(M,open('milk.json','w')); print(len(C),M['screen'],PITCH)
