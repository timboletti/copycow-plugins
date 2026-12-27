# Setzt gemeinsame Werte, Glyphen und Namen in die Skripte ein und schreibt sie nach build/
import json,os
from engine import *; from layout import *
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,'..','build'); os.makedirs(OUT,exist_ok=True)
FONT=json.load(open(os.path.join(HERE,'vt323_glyphs.json')))
A="STRAWBERRY VANILLA BANANA CHOCOLATE MALTED DOUBLE FROTHY SPILLED CREAMY SOUR FROZEN MIDNIGHT CARAMEL SPIKED WOBBLY COSMIC LUMPY GOLDEN ROCKET SLEEPY FIZZY SALTED BUBBLE HAUNTED".split()
B="STAMPEDE RIOT TWIST FLOAT SUNDAE STRAW BLENDER JUKEBOX COUNTER HICCUP MOO CHERRY SPRINKLES RODEO UDDER BARTENDER REFILL BRAINFREEZE FOAM WHIRL HERD SCOOP DINER SLURP".split()
MOON=len(A)*len(B)
sq=lambda c:[c[0]-c[2],c[1]-c[2],2*c[2],2*c[2]]
G2=[]
for sm in(0,1):
    g=geo(sm); G2.append(dict(width=round(g['W']),random=sq(g['RANDOM']),clear=sq(g['CLEAR']),badge=list(g['BADGE'])))
WIDE=[f'{n} {i}' for i in range(1,9) for n in('Rate','Depth')]+['screen','touch','grid']
rd=lambda n:open(os.path.join(HERE,n),encoding='utf8').read()
common=rd('common.js')
for k,v in dict(SHAPES=json.dumps(SHAPES),NOTES=json.dumps(NOTES),FSHAPE=json.dumps(FSHAPE),FRATE=json.dumps([round(r,6) for r in FRATE])).items(): common=common.replace(f'@{k}@',v)
ins={'//@@COMMON':common,'//@@FONT':'var FONT = '+json.dumps(FONT,separators=(',',':'))+';','//@@MOO':f'var MOO_A = {json.dumps(A)};\nvar MOO_B = {json.dumps(B)};','//@@GEO':f'var GEO = {json.dumps(G2)};\nvar WIDEONLY = {json.dumps(WIDE)};',
     '@CX0@':str(CX0),'@CW@':str(CW),'@RX0@':str(geo(0)['RX']),'@RX1@':str(geo(1)['RX'])}
SCRIPTS=['map','panel','screen','touch']
for n in SCRIPTS:
    s=rd(n+'.js')
    for a,b in ins.items(): s=s.replace(a,b)
    assert '@' not in s.replace('"@"',''),n
    open(os.path.join(OUT,f'milkbar_{n}.js'),'w',encoding='utf8').write(s)
