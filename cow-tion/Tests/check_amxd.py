# Oeffnet beide .amxd wieder und vergleicht den Inhalt
import json,struct,os
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')
for N,z_ in(('CC COW-TION',8),('CC COW-TION CALF',3)):
    d=open(f'{R}/{N}.amxd','rb').read(); assert d[:4]==b'ampf' and d[8:12]==b'aaaa'; i=d.index(b'ptch'); n=struct.unpack('<I',d[i+4:i+8])[0]; p=d[i+8:]; assert len(p)==n
    ft=p[struct.unpack('>I',p[12:16])[0]:]; assert ft[:4]==b'dlst'; q=8; F={}
    while q<len(ft):
        s=struct.unpack('>I',ft[q+4:q+8])[0]; e=ft[q+8:q+s]; k=0; D={}
        while k+8<=len(e): z=struct.unpack('>I',e[k+4:k+8])[0]; D[e[k:k+4]]=e[k+8:k+z]; k+=z
        o,l=(int.from_bytes(D[x],'big') for x in(b'of32',b'sz32')); F[D[b'fnam'].rstrip(b'\0').decode()]=p[o:o+l]; q+=s
    for f,c in F.items():
        if f.endswith(('.png','.js')): assert c==open(os.path.join(R,'Resources' if f.endswith('.png') else 'build',f),'rb').read(),f
    assert len(F)==z_,len(F); json.loads(F[N+'.amxd'].rstrip(b'\0\n')); print(N,'in Ordnung')
