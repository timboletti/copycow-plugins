# Geometry of the ELECTRIC-COWBELL front panel: one source for the renderer, the mockup and the plugin.
# Two columns, one per channel: screen, then the plates in the order of the sound. RANDOM and the output below.
import json,math
W,H=1440,791
C=[] # controls: id,label,kind,x,y,r,label y
def add(i,l,k,x,y,r=0,ly=0): C.append(dict(id=i,label=l,kind=k,x=x,y=y,r=r,ly=ly))
BLOCK=[24,728]; BW=688; G=8
P1,P4=(356,258),(622,114) # rows of plates: y, height
K,T='knob','toggle'; TAGS=[]; GROUPS=[]; PLATES=[] # TAGS: the small black sign of each plate
def plate(x,row,w,t): PLATES.append([x,row[0],w,row[1]]); TAGS.append((x,row[0],t))
for c,x0 in zip((1,2),BLOCK):
    p=f'c{c}_'
    def a(i,l,k,x,y,r,ly=0): add(i,l,k,x0+x,y,r,ly)
    plate(x0,P1,BW,f'CHANNEL {c}'); y=P1[0]+68; l=P1[0]+121
    a(p+'mute','',T,46,P1[0]+80,.66); a(f'hit{c}','HIT','button',118,y,26,l) # one switch per channel: off means silent and off the keys
    a(p+'mode','OSC MODE','nose',222,y+9,30,l) # click switch with a nose, six lamps around it
    for n in range(6): t=math.radians(-105+42*n); a(f'lamp{c}{n}','','led',222+44*math.sin(t),y+9-44*math.cos(t),4.6)
    for i,t,x in (('tune','TUNE',330),('decay','DECAY',414),('width','WIDTH',498)): a(p+i,t,K,x,y,37,l) # weighted: what makes the sound is big
    a(p+'pan','PAN',K,574,y,22,l); a(p+'output','VOLUME',K,636,y,27,l)
    y=P1[0]+199; l=P1[0]+241 # second row, three groups under brackets
    GROUPS.extend([(x0+26,x0+172,'SWEEP'),(x0+218,x0+400,'LFO'),(x0+442,x0+674,'SOUND')]); a(p+'sweep_speed','SPEED',K,48,y,21,l); a(p+'sweep_range','RANGE',K,102,y,21,l); a(p+'sweep_dir','',T,150,y+1,.56)
    q=194; a(p+'lfo_speed','SPEED',K,q+48,y,21,l); a(p+'lfo_depth','DEPTH',K,q+102,y,21,l); a(p+'lfo_wave','',T,q+148,y+1,.56); a(p+'sh','S/H',T,q+187,y+1,.56,l)
    q=418
    for i,t,x in (('osc1_wave','WAVE',46),('osc_mix','MIX',94),('osc2_detune','DETUNE',142),('fm','FM',189),('noise','NOISE',235)): a(p+i,t,K,q+x,y,20,l)
plate(24,P4,1206,'LUCK'); plate(1238,P4,178,'OUTPUT')
RY=P4[0]+52; l=P4[0]+95
for i,t,x in (('rnd1','1',140),('rnd12','1+2',196),('rnd2','2',252)): add(i,t,'button',x,RY,13,l) # which channels RANDOM rolls
add('amount','AMOUNT','knob',604,RY-6,27,l); add('random','RANDOM','button',740,RY-8,26,l+2)
for i,t,x in (('keep1','TUNE',858),('keep2','DECAY',922),('keep3','TONE',986),('keep4','MOVE',1050)): add(i,t,'button',x,RY,13,l) # lit: RANDOM leaves it alone
add('save','SAVE','button',1156,RY-4,18,l); add('master','LEVEL','knob',1366,RY-2,26,l)
SCREENS=[[x+16,130,BW-32,200] for x in BLOCK]; LCD=[312,P4[0]+31,176,30]
BADGE=[1170,26,230,66]; FOOT=763 # foot line: SIZE left, LOOKS in the middle, MOD right (places from the design pack, spread to 1440)
SIZE=[108,140]; LOOKS=[723,755,787]; MOD=1380; TITLEW=574 # the wider one of name and line below
add('modsw','','toggle',MOD,FOOT,.51,0)
def dev(w,h,r,screen,plates,screws,knobs,buttons,leds,toggles,**e): return dict(w=w,h=h,r=r,paint=[.62,.27,.004],wood='eiche',woodseed=2,fur='fleckvieh',furseed=5,screen=screen,plates=plates,screws=screws,sr=.075,knobs=knobs,buttons=buttons,leds=leds,toggles=toggles,**e)
xyr=lambda *k:[[c['x'],c['y'],c['r']] for c in C if c['kind'] in k and c['id']!='modsw']
MODR=[1335,FOOT-28,1425,FOOT+28] # on the casing, so needed in every look
D=dev(W,H,8,None,PLATES,[[x,y,1] for a in PLATES for x,y in ((a[0]+15,a[1]+a[3]-15),(a[0]+a[2]-15,a[1]+15))],xyr('knob','select','dial'),xyr('button'),xyr('led'),xyr('toggle')+[[MOD,FOOT,.51,None,1,1]],noses=xyr('nose'),badge=BADGE,screens=SCREENS,lcds=[LCD],
  minis=[[x,FOOT,12,0] for x in SIZE]+[[x,FOOT,12,n] for x,n in zip(LOOKS,('metall','holz','fell'))],patches=[[22,10,TITLEW+36,97],[31,FOOT-18,134,36],[628,FOOT-18,185,36],[1298,FOOT-18,118,36]])
D['parts_b']=[MODR,*[[x0+a,b,x0+c,d] for x0 in BLOCK for a,b,c,d in ((12,390,160,482),(160,372,284,452),(116,515,184,599),(308,515,418,599))],[112,652,280,696],[696,620,784,708],[830,652,1078,696],[1122,642,1190,698]]
D['parts_b_holz']=D['parts_b_fell']=[MODR]
# MILK-SHAKE, the drawer to the right: measures of the design kit, everything in a row moved together to fit this height
MW,TOP=424,102; PITCH=(H-TOP-79)/8; RND=H-37
row=[TOP+PITCH*i for i in range(8)]
M=dev(MW,H,8,[24,74,230,round(PITCH*8)+32],[[274,round(y+3),138,round(PITCH-6)] for y in row],[],[k for y in row for k in ([295,y+40,14.5],[349,y+31,20.5])],[[158,RND,17],[356,RND,17]],[[290,y+15,5.5] for y in row],[],ledz=0,patches=[[12,6,266,52],[36,RND-22,352,44]])
M['woodseed']=6; M['furseed']=8
M['parts_b']=M['parts_b_holz']=M['parts_b_fell']=[[280,TOP-4,302,H-79],[130,RND-28,186,RND+28],[328,RND-28,384,RND+28]]
NOSE=[dict(D,nosecrop=[c['x']-34,c['y']-34,68,68]) for c in C if c['kind']=='nose'] # one strip per channel: the metal below differs
if __name__=='__main__':
    for n,q in enumerate(NOSE): json.dump(q,open(f'nose{n+1}.json','w'))
    json.dump(D,open('main.json','w')); json.dump(M,open('milk.json','w')); print(len(C),M['screen'],PITCH)
