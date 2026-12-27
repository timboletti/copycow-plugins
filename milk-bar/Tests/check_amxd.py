# Oeffnet die fertige .amxd wieder und prueft Aufbau, Inhalt, Parameter und Klickflaechen
import json,struct,sys,os
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); d=open(os.path.join(R,'build','CC MILK-BAR.amxd'),'rb').read()
assert d[:4]==b'ampf' and d[8:12]==b'mmmm','kein MIDI-Effekt'
i=d.index(b'ptch'); n=struct.unpack('<I',d[i+4:i+8])[0]; p=d[i+8:]; assert len(p)==n
off=struct.unpack('>I',p[12:16])[0]; ft=p[off:]; assert ft[:4]==b'dlst'; q=8; F={}
while q<len(ft):
    s=struct.unpack('>I',ft[q+4:q+8])[0]; e=ft[q+8:q+s]; k=0; D={}
    while k+8<=len(e): z=struct.unpack('>I',e[k+4:k+8])[0]; D[e[k:k+4]]=e[k+8:k+z]; k+=z
    o,l=(int.from_bytes(D[x],'big') for x in(b'of32',b'sz32')); F[D[b'fnam'].rstrip(b'\0').decode()]=p[o:o+l]; q+=s
for f,c in F.items():
    if f.endswith('.png'): assert c==open(os.path.join(R,'Resources',f),'rb').read(),f
    if f.endswith('.js'): assert c==open(os.path.join(R,'build',f),'rb').read(),f
assert len(F)==11
P=json.loads(F['CC MILK-BAR.amxd'].rstrip(b'\0\n'))['patcher']; B=[b['box'] for b in P['boxes']]
par={b['varname'] for b in B if b.get('parameter_enable')}
soll={'Shake','Hit','Random','Clear','Moo','Look','Size'}|{f'{a} {i}' for a in('Rate','Depth','Shape','Sync','On','Target') for i in range(1,9)}|{f'Base {k}' for k in range(1,13)}|{f'Extra {i} {k}' for i in range(1,9) for k in range(1,15)}
assert par==soll,par^soll
W=P['devicewidth']; r=[b['presentation_rect'] for b in B if b.get('presentation') and b['maxclass'] not in('fpic','jsui')]
for i,a in enumerate(r):
    assert a[0]>=0 and a[1]>=0 and a[0]+a[2]<=W and a[1]+a[3]<=169,a
    for b in r[i+1:]: assert a[0]>=b[0]+b[2] or b[0]>=a[0]+a[2] or a[1]>=b[1]+b[3] or b[1]>=a[1]+a[3],(a,b)
print('Datei, 179 Parameter und',len(r),'Klickflaechen in Ordnung')
