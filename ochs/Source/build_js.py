# Setzt gemeinsame Werte, Glyphen und Namen in die drei Skripte ein und schreibt sie nach build/
import json
from engine import *; from layout import *
import os
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,'..','build'); os.makedirs(OUT,exist_ok=True)
G=json.load(open(os.path.join(HERE,'vt323_glyphs.json')))
common=f'''var CX0 = {CX0}, CW = {CW}, RMIN = 0.05, RMAX = 40, REXP = 4;
var RATIO = {R};
var RATE = {list(RATE)}, DRIFT = {list(DRIFT)}, CY = {CY}, KR = {KR};
var SRC = {json.dumps(SRC)};
var PINK = [1, 0.42, 0.651], CYAN = [0.49, 1, 0.902], VIOLET = [0.56, 0.47, 1], YELLOW = [1, 0.894, 0.361];
function defaults() {{
	var o = {{ rate: 0.8, drift: 0, driftsrc: 7, hold: 0 }};
	for (var i = 1; i <= 8; i++) {{ o["src" + i] = i - 1; o["depth" + i] = 50; o["base" + i] = 50; }}
	return o;
}}'''
A="DROOLING COSMIC WOBBLY GRUMPY HOLY MIDNIGHT TIPSY ELECTRIC LAZY FERAL VELVET SLEEPY RUSTY DIZZY STICKY PSYCHIC SOGGY TURBO MELTING LONESOME FUNKY HAUNTED LIQUID BAROQUE".split()
B="RUMINATOR TRACTOR MEADOW CUD HOOVES BARN DISCO MOO UDDER HAYSTACK PASTURE MILKMAN STAMPEDE COWBELL SILO TIPPING BUTTERFLY MOLASSES OX GRASS ORBIT SATELLITE RODEO MANURE FARMHAND LULLABY".split()
moo=f"var MOO_A = {json.dumps(A)};\nvar MOO_B = {json.dumps(B)};"
G2=[]
for sm in(0,1):
    g=geo(sm); b2=lambda c:[c[0]-c[2],c[1]-c[2],2*c[2],2*c[2]]
    G2.append(dict(width=round(g['W']),hold=b2(g['HOLD']),random=b2(g['RND']),driftby=[g['MINI'][0]+82,g['MINI'][1]+13,28,12]))
SB=[f'{n} {i}' for i in range(1,9) for n in('Depth','Base','Source','Map')]+['screen']
geojs=f"var GEO = {json.dumps(G2)};\nvar SLOTBOXES = {json.dumps(SB)};"
for n in('screen','panel','map'):
    s=open(os.path.join(HERE,n+'.js'),encoding='utf8').read().replace('//@@COMMON',common).replace('//@@FONT','var FONT = '+json.dumps(G,separators=(',',':'))+';').replace('//@@MOO',moo).replace('//@@GEO',geojs)
    open(os.path.join(OUT,f'ochs3_{n}.js'),'w',encoding='utf8').write(s)
MOON=len(A)*len(B)
