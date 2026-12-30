import json
W,H=960,874
P1=[24,430,912,204]                 # MOTION
P2=[[24,642,336,174],[368,642,224,174],[600,642,336,174]]   # RANGE, LUCK, MASTER
FY=845                             # Mitte der Fusszeile
FOOT=[[31,FY-18,134,36],[388,FY-18,185,36]]   # Leder unter SIZE und LOOKS
SCREWS=[s for x,y,w,h in [P1]+P2 for s in ([x+w-19,y+19,1],[x+19,y+h-19,1])]     # je Platte oben rechts und unten links
base=dict(w=W,h=H,r=8,band=[392,784],screen=[40,130,880,250],plates=[P1]+P2,badge=[690,26,230,66],ledz=1,screws=SCREWS,
 minis=[[108,FY,12,0],[140,FY,12,0],[483,FY,12,'metall'],[515,FY,12,'holz'],[547,FY,12,'fell']],
 leds=[[62+76*i,413,9] for i in range(12)])
G,M,K=54,40,29                      # gross, mittel, klein
R1,R2,L1,L2=526,724,608,790        # Reihen, Beschriftungen
c6=[120,264,408,552,696,840]
time=dict(base,paint=[.075,.085,.10],wood='kirsche',woodseed=5,fur='rotbunt',furseed=4,patches=[[22,10,415,97]]+FOOT,
 knobs=[[c6[0],R1,G],[c6[1],R1,G],[c6[2],R1,G],[c6[4],R1,M],[c6[5],R1,M],[c6[0],R2,M],[c6[1],R2,M],[c6[4],R2,K]],
 toggles=[[c6[3],R1]],buttons=[[480,R2,34],[c6[5],R2,34]])
for n,l in(('time',time),): json.dump(l,open(f'layout_{n}.json','w'))
