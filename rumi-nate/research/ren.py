from T import *;import json,subprocess,concurrent.futures as cf
OL=ctypes.CDLL('./old.so')
def old(r,x,dg):
    d=np.zeros(80);OL.getspec(r,P(d,ctypes.c_double));k=np.array([1,.55,dg,.5,.5]+[0]*7,np.float32);x=np.ascontiguousarray(x,np.float32);o=np.zeros(2*len(x),np.float32)
    OL.render(r,P(d,ctypes.c_double),P(k,ctypes.c_float),P(x,ctypes.c_float),len(x),48000,P(o,ctypes.c_float));return o.reshape(-1,2)
def kw(y):
    a=sosfilt(butter(2,70,'high',fs=SR,output='sos'),y,axis=0);b=sosfilt(butter(1,1800,'high',fs=SR,output='sos'),a,axis=0);return np.sqrt(((a+.55*b)**2).mean())
q=np.random.default_rng(20261228);key={};S=src();LEN=((.15,2.6),(.45,4.4),(.74,7.6))
for r in range(4):
    sp={n:np.array(json.load(open(f'v_{r}{n}.json'))) for n in 'ABC'}
    if r==0:sp['B'][F['early']]=.2;sp['C'][F['early']]=.2
    order=list(q.permutation(list('ABC')));key[R[r]]={L_:dict(variante=o,spec=[round(float(z),3) for z in sp[o]]) for L_,o in zip('ABC',order)}
    g={n:[] for n in 'ABC'};B={n:[] for n in 'ABC0'};D=[]
    for si,(sn,x) in enumerate(S.items()):
        hits=[0.,.5,1.] if sn!='voice' else [0.]
        for li,(dg,du) in enumerate(LEN):
            n=int((du+(1.2 if sn=='voice' else 0))*SR);z=np.zeros(n)
            for h in hits:
                a=int((h+.02)*SR);m=min(len(x),n-a);z[a:a+m]+=x[:m]
            if r==0 and li==0:
                pass
            y={'0':old(r,z,dg)};ref=kw(y['0'])
            for L_,o in zip('ABC',order):
                w=render(r,sp[o],z,dg,lead=48000);f=ref/kw(w);g[o].append(f);y[L_]=w*f
            fd=np.ones(n);k=int(.5*SR);fd[-k:]=np.cos(np.linspace(0,np.pi/2,k))**2
            pk=max(abs(v).max() for v in y.values());assert pk<1.2,pk
            for L_,v in y.items():B[L_].append(v*fd[:,None]*2)
            D.append(z)
    wavfile.write(f'site/raum{r}.wav',SR,(np.clip(np.concatenate([q for n in 'ABC0' for q in B[n]]),-1,1)*32000).astype(np.int16))
    if r==0:wavfile.write('site/trocken.wav',SR,(np.concatenate(D)*32000).astype(np.int16));print([len(q)/SR for q in D])
    for L_,o in zip('ABC',order):key[R[r]][L_]['trim_faktor']=round(float(np.exp(np.mean(np.log(g[o])))),3)
    print(R[r],{o:np.round(20*np.log10(g[o]),1).tolist() for o in 'ABC'})
json.dump(key,open('schluessel.json','w'),indent=1)
import glob
def enc(f):subprocess.run(['ffmpeg','-loglevel','error','-y','-i',f,'-c:a','libmp3lame','-q:a','2',f[:-3]+'mp3'],check=True);__import__('os').remove(f)
with cf.ThreadPoolExecutor(3) as e:list(e.map(enc,glob.glob('site/*.wav')))
