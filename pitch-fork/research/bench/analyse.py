"""Auswertung des Phase-0-Benchmarks. Aufruf: python3 analyse.py build/out [fs]"""
import sys, os, numpy as np, csv
from scipy.signal import hilbert, butter, sosfiltfilt
d = sys.argv[1]; fs = float(sys.argv[2]) if len(sys.argv) > 2 else 48000.
L = lambda e, s, c: np.fromfile(f"{d}/{e}__{s}__{c}.f32", np.float32).astype(float)
eng = []
for f in csv.DictReader(open(f"{d}/timing.csv")):
    if f["engine"] not in eng: eng.append(f["engine"])
def purity(x, freqs, bw=12):
    x = x[int(3*fs):int(7*fs)]; X = np.abs(np.fft.rfft(x*np.blackman(len(x))))**2; f = np.fft.rfftfreq(len(x), 1/fs)
    m = np.zeros(len(f), bool)
    for q in freqs: m |= abs(f-q) < bw
    return 10*np.log10(X[m].sum()/(X[~m].sum()+1e-20))
def hits(x):
    lat, wid = [], []
    for k in range(4, 14):
        a = int(k*.5*fs); s = x[a-int(.02*fs):a+int(.4*fs)]**2; c = np.cumsum(s)/(s.sum()+1e-20)
        lat.append(np.searchsorted(c, .5)/fs*1e3-20); wid.append((np.searchsorted(c, .95)-np.searchsorted(c, .05))/fs*1e3)
    return np.mean(lat), np.mean(wid)
def track(x, c):
    t = np.arange(len(x))/fs
    st = 12*np.sin(2*np.pi*float(c[3:])*t) if c[:3] == "lfo" else np.where(t % 1 < .5, 0, 12)
    sos = butter(4, [150, 1200], "band", fs=fs, output="sos"); a = hilbert(sosfiltfilt(sos, x))
    f = np.gradient(np.unwrap(np.angle(a)))*fs/2/np.pi; w = int(.004*fs); f = np.convolve(f, np.ones(w)/w, "same")
    p = 12*np.log2(np.clip(f, 50, 4000)/440); r = np.arange(int(3*fs), int(7*fs), 24); best = (1e9, 0)
    for lag in range(0, int(.25*fs), 48):
        e = np.median(abs(p[r]-st[r-lag]))
        if e < best[0]: best = (e, lag)
    return best[0]*100, best[1]/fs*1e3
ch = [f*h for f in (220., 277.18, 329.63, 415.3) for h in range(1, 6)]; ba = [55.*h for h in range(1, 12)]
R = lambda s: 2**(s/12)
print("engine | sine+7 | chord +7/-5/+12/-12 dB | bass +7/-5 dB | Latenz ms (0/+5/-5) | Hit-Breite ms | LFO1/2/4 Hz Fehler ct | Step ct")
for e in eng:
    o = [purity(L(e,"sine","st7"), [440*R(7)])] + [purity(L(e,"chord",f"st{s}"), [f*R(s) for f in ch]) for s in (7,-5,12,-12)] + [purity(L(e,"bass",f"st{s}"), [f*R(s) for f in ba]) for s in (7,-5)]
    if e.startswith("tape"): h = [(0,0)]*3
    else: h = [hits(L(e,"hits",c)) for c in ("0","st5","st-5")]
    t = [track(L(e,"sine",c), c) for c in ("lfo1","lfo2","lfo4","step")]
    print(f"{e:15s}| {o[0]:5.1f} | "+" ".join(f"{v:5.1f}" for v in o[1:5])+" | "+" ".join(f"{v:5.1f}" for v in o[5:])+" | "+" ".join(f"{a[0]:5.0f}" for a in h)+" | "+" ".join(f"{a[1]:4.0f}" for a in h)+" | "+" ".join(f"{a[0]:5.0f}" for a in t))
