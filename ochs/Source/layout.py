# Alle Masse in Geraete-Pixeln. Direkt aufgerufen schreibt die Datei die Layouts fuer design/render.py
import json
H=169; CX0,CW=190,77; CY=128; KR=12; DY,DH=12,80; FY=158.5
RATE,DRIFT=(49,88,27),(127,88,20)
LP=(8,51,166,95)
def geo(small):
    RX=180 if small else 820
    g=dict(small=small,RX=RX,W=RX+134,HOLD=(RX+37,74,15),RND=(RX+89,74,15),BADGE=(RX+11,8,115,33),MINI=(RX+8,130,110,26))
    g['PL']=[LP,(RX,47,126,70)]+([] if small else [(CX0-6,103,628,61)])
    g['LOOK']=[129.5,145.5,161.5]; g['SIZE']=[46.5,62.5]
    return g
D=lambda v:[round(q*2) for q in v]
TITLE_W=[130]
def layout(g):
    scr=[]
    for x,y,w,h in g['PL']:
        m=5.5
        scr+=[[(x+a)*2,(y+b)*2,1] for a in(m,w-m) for b in(m,h-m)]
    sm=g['small']; ch=[] if sm else range(8)
    return dict(w=round(g['W']*2),h=H*2,r=8,scale=1,paint=[0.20,0.62,0.86],wood='zebrano',woodseed=3,fur='graurind',furseed=4,
     screens=([] if sm else [D((CX0,DY,CW*8,DH))])+[D(g['MINI'])],plates=[D(p) for p in g['PL']],badge=D(g['BADGE']),
     sr=0.055,sky=2.2,skys=1.5,key=900 if not sm else 620,
     knobs=[D(RATE),D(DRIFT)]+[D((CX0+CW*i+x,CY,KR)) for i in ch for x in (14.5,41.5)],
     buttons=[D(g['HOLD'])+[0],D(g['RND'])+[0]]+[D((CX0+CW*i+66,CY+1,8))+[0] for i in ch],
     leds=[[(CX0+CW*i+66)*2,round((CY-16)*2),6,0] for i in ch],screws=scr,toggles=[],
     minis=[[x*2,FY*2,12,0] for x in g['SIZE']]+[[x*2,FY*2,12,k] for x,k in zip(g['LOOK'],('metall','holz','fell'))],
     patches=[[22,6,(TITLE_W[0]+18)*2,86],[16,round(FY*2-18),134,36],[164,round(FY*2-18),185,36]])
if __name__=='__main__':
    for n,s in(('voll',0),('klein',1)): json.dump(layout(geo(s)),open(f'layout_{n}.json','w'))
