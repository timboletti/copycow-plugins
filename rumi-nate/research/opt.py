from T import *
import json,sys
def mk(r,**k):
    s=BASE[r].copy()
    for a,v in k.items():s[F[a]]=v
    return s
# lo/hi der Leitungen und Allpaesse in ms, dazu feste Werte des Charakters. Ziel: Dichte bei 40/100 ms, Bass (rt80, rt160), Flattern
V={
 (0,'A'):dict(t=(37,131),l=(9,27),d=(3.1,7.3,13.9,23.9,37.3,0),k=dict(direct=.7,early=.3,pre=12,bass=1.05,depth=2.4,rate=.27,cut=48),want=(.6,.9,1.12,1.08)),
 (0,'B'):dict(t=(47,167),l=(11,37),d=(6.1,14.3,26.9,43.1,61.7,0),k=dict(direct=.35,early=.3,pre=16,bass=.95,depth=3.2,rate=.19,cut=62,damp=5200,hiHigh=.82,top=13000),want=(.35,.8,1.,1.)),
 (0,'C'):dict(t=(41,149),l=(11,37),d=(4.3,9.7,19.1,33.7,53.9,79.3),k=dict(direct=.5,early=.34,pre=16,bass=1.18,depth=4.4,rate=.33,cut=40,damp=3400,top=9000),want=(.5,.85,1.25,1.15)),
 (1,'A'):dict(t=(31,58),l=None,d=(0,)*6,k=dict(twist=14,coil=1.7,depth=.6,rate=3.1,cut=125,pull=4.6,bass=.62),want=(.1,.8,.8,1.)),
 (1,'B'):dict(t=(27,71),l=None,d=(0,)*6,k=dict(twist=34,coil=2.1,depth=.8,rate=2.3,cut=115,pull=3.4,bass=.7,damp=4300,top=6400),want=(.3,.9,.8,1.)),
 (1,'C'):dict(t=(37,67),l=None,d=(0,)*6,k=dict(twist=22,coil=1.9,depth=.55,rate=4.1,cut=140,pull=6.6,bass=.55,damp=2700,top=4300),want=(.1,.8,.8,.9)),
 (2,'A'):dict(t=(29,97),l=(5,15),d=(1.7,3.1,5.3,8.3,0,0),k=dict(direct=.8,depth=.8,rate=.71,bass=.8,cut=105),want=(.9,1,.95,.95)),
 (2,'B'):dict(t=(35,127),l=(8,27),d=(2.3,4.1,6.7,10.3,14.9,0),k=dict(direct=.75,depth=1.1,rate=.47,bass=.92,cut=82,damp=6400,hiHigh=.8,top=11500),want=(.9,1,1.,1.)),
 (2,'C'):dict(t=(31,107),l=(6,19),d=(1.9,3.7,6.1,9.1,13.3,0),k=dict(direct=.7,depth=1.9,rate=.83,bass=.85,cut=95),want=(.9,1,.95,.97)),
 (3,'A'):dict(t=(41,127),l=(5,17),d=(3.7,6.7,11.3,17.9,0,0),k=dict(lines=8,direct=.4,early=.22,pre=12,depth=1.7,rate=.91,bass=.98,cut=62),want=(.35,.95,1.05,1.03)),
 (3,'B'):dict(t=(37,137),l=(5,17),d=(3.1,5.9,10.1,16.7,0,0),k=dict(lines=16,direct=.45,early=.16,pre=12,depth=1.5,rate=.73,bass=1.,cut=58),want=(.5,.95,1.08,1.05)),
 (3,'C'):dict(t=(43,149),l=(6,19),d=(4.1,7.9,13.1,19.3,0,0),k=dict(lines=16,direct=.35,early=.26,pre=18,depth=2.8,rate=1.13,bass=1.05,cut=52,damp=4300,top=6300),want=(.3,.9,1.12,1.08))}
SET=((.45,.55),(.45,.08),(.15,.55),(.45,1.))
def cost(r,s,w,full=False):
    c=0
    for d,b in SET:
        m=measure(r,s,d,b,leads=(0,24000,72000) if full else (24000,))
        c+=sum(max(0,m['ring_'+x]-7.5)**1.5*g for x,g in(('lo',1),('mid',1.3),('hi',1.2)))+22*max(0,m['flut']-.13)
        if b==.55:c+=3*max(0,w[0]-m['dens40'])+4*max(0,w[1]-m['dens100'])
        c+=2*max(0,m['rt_b80']-w[2])+2*max(0,m['rt_b160']-w[3])
    return c
def new(r,v,q,old=None,j=1.):
    s=mk(r,**v['k']);N=int(s[58]);s[F['diff']]=v['d']
    def spread(lo,hi,n):
        u=(np.arange(n)+.5+q.uniform(-.45,.45,n))/n;return np.sort(lo*(hi/lo)**u)
    if old is None:
        t=spread(*v['t'],N);l=q.permutation(spread(*v['l'],N)) if v['l'] else np.ones(N)
    else:
        t=old[F['time']][:N].copy();l=old[F['loop']][:N].copy();i=q.integers(0,N,3);t[i]*=1+q.normal(0,.05*j,3);t=np.clip(t,v['t'][0],v['t'][1]);
        if v['l']:l[q.integers(0,N,3)]*=1+q.normal(0,.12*j,3)
    if r!=1 or 1:t=t[np.argsort(t)]
    s[:16]=0;s[:N]=t;s[16:32]=1;s[16:16+N]=l;return s
def run(key,n0=16,n1=40):
    r,nm=key;v=V[key];q=np.random.default_rng(100+r*10+ord(nm));best=None
    for i in range(n0+n1):
        s=new(r,v,q,None if i<n0 else best[1]);c=cost(r,s,v['want'])
        if best is None or c<best[0]:best=(c,s)
    return best
if __name__=='__main__':
    for key in list(V)[int(sys.argv[1])::2]:
        c,s=run(key);json.dump(list(s),open(f'v_{key[0]}{key[1]}.json','w'));print(key,'%.2f'%c,'vorher %.2f'%cost(key[0],BASE[key[0]],V[key]['want']),flush=True)
