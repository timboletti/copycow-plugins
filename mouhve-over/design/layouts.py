import json
W,H=960,810
PX,PY,PW,PH=24,430,912,322
FY=781                             # Mitte der Fusszeile
FOOT=[[31,FY-18,134,36],[388,FY-18,185,36]]   # Leder unter SIZE und LOOKS
base=dict(w=W,h=H,r=8,band=[392,716],screen=[40,130,880,250],plate=[PX,PY,PW,PH],badge=[690,26,230,66],ledz=1,
 screws=[[PX+19,PY+19,1],[PX+PW-19,PY+19,1],[PX+19,PY+PH-19,1],[PX+PW-19,PY+PH-19,1]],
 minis=[[108,FY,12,0],[140,FY,12,0],[483,FY,12,'metall'],[515,FY,12,'holz'],[547,FY,12,'fell']],
 leds=[[62+76*i,413,9] for i in range(12)])
G,M,K=54,40,29                      # gross, mittel, klein
R1,R2,L1,L2=504,656,581,720        # Reihen, Beschriftungen
c5=[128,304,480,656,832]
c6=[120,264,408,552,696,840]
space=dict(base,paint=[.008,.045,.33],wood='raeuchereiche',woodseed=2,fur='blauschimmel',furseed=3,patches=[[22,10,471,97]]+FOOT,
 knobs=[[c5[0],R1,G],[c5[1],R1,G],[c5[2],R1,G],[c5[3],R1,M],[c5[4],R1,M],[c5[0],R2,K],[c5[1],R2,K]],
 toggles=[[c5[2],R2],[c5[3],R2]],buttons=[[c5[4],R2,34]])
for n,l in(('space',space),): json.dump(l,open(f'layout_{n}.json','w'))
