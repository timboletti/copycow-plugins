# Alle Masse in Geraete-Pixeln. Direkt aufgerufen schreibt die Datei die Layouts fuer design/render.py nach build/
import json,os
H=169; CX0,CW=190,80; DY,DH=11,86; FY=158.5
SHAKE,HIT=(51,88,27),(129,88,19)
LP=(8,51,166,95); SHY,SHH=108,57
RKN,DKN=(21.5,133,10),(54,127.5,15)          # RATE und DEPTH je Blech, x ab Spaltenanfang
def geo(small):
    RX=180 if small else CX0+8*CW+14
    g=dict(small=small,RX=RX,W=RX+134,RANDOM=(RX+37,74,15),CLEAR=(RX+89,74,15),BADGE=(RX+11,8,115,33),MINI=(RX+8,130,110,26))
    g['PL']=[LP,(RX,47,126,70)]; g['SHEETS']=[] if small else [(CX0+CW*i+3,SHY,CW-6,SHH) for i in range(8)]
    g['LOOK']=[129.5,145.5,161.5]; g['SIZE']=[46.5,62.5]
    return g
D=lambda v:[round(q*2) for q in v]
def layout(g):
    scr=[[(x+a)*2,(y+b)*2,1] for x,y,w,h in g['PL'] for a in(5.5,w-5.5) for b in(5.5,h-5.5)]
    sm=g['small']; ch=[] if sm else range(8)
    return dict(w=round(g['W']*2),h=H*2,r=8,scale=1,paint=[0.86,0.33,0.42],wood='wenge',woodseed=5,fur='rotschimmel',furseed=9,
     screens=([] if sm else [D((CX0,DY,CW*8,DH))])+[D(g['MINI'])],plates=[D(p) for p in g['PL']+g['SHEETS']],badge=D(g['BADGE']),
     sr=0.055,sky=2.2,skys=1.5,key=900 if not sm else 620,
     knobs=[D(SHAKE)]+[D((CX0+CW*i+k[0],k[1],k[2])) for i in ch for k in(RKN,DKN)],
     buttons=[D(HIT)+[0],D(g['RANDOM'])+[0],D(g['CLEAR'])+[0]],
     leds=[[(CX0+CW*i+12)*2,round(116*2),6,0] for i in ch],screws=scr,toggles=[],
     minis=[[x*2,FY*2,12,0] for x in g['SIZE']]+[[x*2,FY*2,12,k] for x,k in zip(g['LOOK'],('metall','holz','fell'))],
     patches=[[22,6,304,86],[16,round(FY*2-18),134,36],[164,round(FY*2-18),185,36]])
if __name__=='__main__':
    B=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','build'); os.makedirs(B,exist_ok=True)
    for n,s in(('voll',0),('klein',1)): json.dump(layout(geo(s)),open(os.path.join(B,f'layout_{n}.json'),'w'))
