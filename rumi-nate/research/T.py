import numpy as np,ctypes
from scipy.io import wavfile
from scipy.signal import resample_poly,butter,sosfilt,sosfiltfilt
L=ctypes.CDLL('./lib.so');SR=48000;R=['RUMEN','RETICULUM','OMASUM','ABOMASUM'];NL=[16,8,16,8]
def P(a,t):return a.ctypes.data_as(ctypes.POINTER(t))
def spec(r):
    d=np.zeros(62);L.getspec(r,P(d,ctypes.c_double));return d
F={'time':slice(0,16),'loop':slice(16,32),'diff':slice(32,38),'pre':38,'early':39,'et':slice(40,48),'damp':48,'hiLow':49,'hiHigh':50,'bass':51,'rate':52,'depth':53,'cut':54,'top':55,'trim':56,'direct':57,'lines':58,'twist':59,'pull':60,'coil':61}
BASE=[spec(r) for r in range(4)]
def render(r,s,x,digest=.45,belly=.55,gas=.5,mood=.5,gulp=1.,lead=0):
    k=np.array([gulp,belly,digest,gas,mood]+[0]*7,np.float32);x=np.ascontiguousarray(x,np.float32);o=np.zeros(2*len(x),np.float32);s=np.ascontiguousarray(s,np.float64)
    L.render(r,P(s,ctypes.c_double),P(k,ctypes.c_float),P(x,ctypes.c_float),len(x),lead//32*32,P(o,ctypes.c_float));return o.reshape(-1,2)
def pad(x,s):return np.concatenate([x,np.zeros(int(s*SR))])
def src():
    q=np.random.default_rng(4);t=np.arange(int(.35*SR))/SR
    n=q.standard_normal(len(t));n=sosfilt(butter(2,[900,11000],'band',fs=SR,output='sos'),n)
    sn=n*np.exp(-t*17)*.55+np.sin(2*np.pi*(186*t+18*(1-np.exp(-t*60))/60))*np.exp(-t*24)*.6+np.sin(2*np.pi*331*t)*np.exp(-t*32)*.25;sn*=np.minimum(1,t/.0006);sn*=.5/abs(sn).max()
    c=np.zeros(200);c[:24]=np.hanning(24)*.8;c[24:48]=-np.hanning(24)*.5
    sr,v=wavfile.read('arctic_a0007.wav');v=resample_poly(v.astype(float),SR,sr);v*=.45/abs(v).max()
    return {'snare':sn,'voice':v,'click':c}
def bp(x,lo,hi):return sosfiltfilt(butter(3,[lo,hi],'band',fs=SR,output='sos'),x,axis=0)
def imp(s,d=2.):
    x=np.zeros(int(d*SR));x[10]=.9;return x
def rt(e,t0,t1):  # Schroeder
    s=np.cumsum(e[::-1])[::-1]+1e-30;l=10*np.log10(s/s[0]);i=np.argmax(l<t0);j=np.argmax(l<t1);
    if j<=i:return np.nan
    a=np.polyfit(np.arange(i,j)/SR,l[i:j],1)[0];return -60/a
def measure(r,s,digest=.45,belly=.55,gas=.5,leads=(0,24000,72000)):
    T=.4*60**digest*[1.7,.7,1,1][r];d=max(2.2,T*1.3)
    out=[]
    for lead in leads:
        y=render(r,s,imp(s,d),digest,belly,gas,lead=lead);m={}
        # Klingeln: wie weit ragen einzelne Toene aus der Fahne (gutes Rauschen 5.6 dB, groesste Spitze)
        a=int(.12*SR+.1*T*SR);w=int(min(1.3,max(.5,T*.6))*SR);z=y[a:a+w]
        for nm,lo,hi in(('lo',90,350),('mid',350,1600),('hi',1600,7000)):
            pk=[]
            for ch in(0,1):
                b=z[:,ch];e=np.sqrt(np.convolve(b*b,np.ones(2400)/2400,'same'))+1e-12;q=b/e;S=20*np.log10(abs(np.fft.rfft(q*np.hanning(len(q)),1<<17))+1e-9);f=np.fft.rfftfreq(1<<17,1/SR);k=(f>lo)&(f<hi);S=S[k]
                # Terzglaettung als Bezug
                g=np.log2(f[k]);p=10**(S/10);cs=np.cumsum(np.r_[0,p]);wd=int(len(p)*.12)|1;tr=np.array([cs[min(len(p),i+wd//2+1)]-cs[max(0,i-wd//2)] for i in range(0,len(p),4)])/wd;D=S[::4]-10*np.log10(tr+1e-30);pk.append(np.percentile(D,99.5))
            m['ring_'+nm]=np.mean(pk)
        # Flattern: regelmaessige Wiederholung in der Huellkurve 8..90 ms und im Signal
        h=bp(y,700,6000);e=(h**2).sum(1);e=np.convolve(e,np.hanning(96)/48,'same')[::24];n=np.arange(len(e));u=e[int(.03*2000):int(min(.45,T*.5)*2000)];sm=np.convolve(u,np.ones(121)/121,'same');u=u/(sm+1e-20)-1;u=u[60:-60] if len(u)>400 else u;ac=np.correlate(u,u,'full')[len(u)-1:];ac/=ac[0];m['flut']=ac[int(.007*2000):int(.09*2000)].max()
        # Dichte bei 40 und 100 ms
        for tt in(.04,.1):
            v=y[int(tt*SR):int((tt+.02)*SR),0];m[f'dens{int(tt*1000)}']=(abs(v)>v.std()).mean()/.3173
        # Bass: Abklingzeit und Pegel gegen 1 kHz
        ref=(bp(y,700,1400)**2).sum(1);R0=rt(ref,-5,-28)
        for nm,lo,hi in(('b80',56,112),('b160',112,224),('b315',224,450),('t4k',2800,5600)):
            q=(bp(y,lo,hi)**2).sum(1);m['rt_'+nm]=rt(q,-5,-28)/R0;m['lv_'+nm]=10*np.log10(q.sum()/(hi-lo)/(ref.sum()/700))
        m['rt']=R0/T;out.append(m)
    return {k:float(np.nanmean([o[k] for o in out])) for k in out[0]}
