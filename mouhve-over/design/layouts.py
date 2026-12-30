import json
W,H=960,852
P=[[24,408,544,204],[576,408,360,204],[24,620,224,174],[256,620,680,174]]   # DUCKING, RANGE, SAFE, MASTER
FY=823                             # Mitte der Fusszeile
FOOT=[[31,FY-18,134,36],[388,FY-18,185,36]]   # Leder unter SIZE und LOOKS
SCREWS=[s for x,y,w,h in P for s in ([x+w-19,y+19,1],[x+19,y+h-19,1])]     # je Platte oben rechts und unten links
base=dict(w=W,h=H,r=8,band=[430,762],screen=[40,130,880,250],plates=P,badge=[690,26,230,66],ledz=1,screws=SCREWS,
 minis=[[108,FY,12,0],[140,FY,12,0],[483,FY,12,'metall'],[515,FY,12,'holz'],[547,FY,12,'fell']],leds=[])
G,M,K=54,40,29                      # gross, mittel, klein
R1,R2,L1,L2=504,702,586,768        # Reihen, Beschriftungen
top,low=[120,296,472,672,840],[136,368,520,672,824]
space=dict(base,paint=[.008,.045,.33],wood='raeuchereiche',woodseed=2,fur='blauschimmel',furseed=3,patches=[[22,10,471,97]]+FOOT,
 knobs=[[top[0],R1,G],[top[1],R1,G],[top[2],R1,G],[top[3],R1,M],[top[4],R1,M],[low[1],R2,K],[low[2],R2,K]],
 toggles=[[low[0],R2],[low[3],R2]],buttons=[[low[4],R2,34]])
for n,l in(('space',space),): json.dump(l,open(f'layout_{n}.json','w'))
