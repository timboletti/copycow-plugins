# Der Modulationsteil von MILK-SHAKE (milkshake.h aus dem Design-Kit) als GenExpr-Code fuer gen~.
# Gerechnet wird alle 32 Samples. Ausgaenge: 1-12 Zielwerte, 13-20 Modulatoren (-1..1), 21-28 Phase (0..1)
SHAPES=["SINE","TRIANGLE","SAW UP","SAW DOWN","SQUARE","RANDOM","WANDER","VELO","HIT","DICE"]
NOTES=["8 BARS","4 BARS","2 BARS","1/1","1/2D","1/2","1/4D","1/2T","1/4","1/8D","1/4T","1/8","1/8T","1/16","1/16T","1/32"]
BEATS=[32,16,8,4,3,2,1.5,4/3,1,.75,2/3,.5,1/3,.25,1/6,.125]
OWN=12; NR,ND=OWN+1,OWN+2          # Ziele 1..12, dann NEXT RATE und NEXT DEPTH, 0 = keins
FSHAPE=[0,6,8,5,6,0,8,9]; FRATE=[3/15,5/15,8/15,10/15,6/15,9/15,8/15,8/15]
M=range(1,9)
def tree(var,lo,hi,leaf,ind):
    t="\t"*ind
    if lo==hi: return [t+x for x in leaf(lo)]
    m=(lo+hi)//2
    return [f"{t}if ({var} < {m+.5}) {{"]+tree(var,lo,m,leaf,ind+1)+[f"{t}}} else {{"]+tree(var,m+1,hi,leaf,ind+1)+[f"{t}}}"]
def gen():
    H=["cnt","started","lasthit","lastppq","songpos"]+[f"{a}{i}" for i in M for a in("phase","cyc","rfrom","rto","env","dice","mo")]+[f"off{k}" for k in range(1,OWN+1)]
    L=["// CC MILK-BAR, eight modulators, recalculated every 32 samples"]+[f"History h_{n}(0);" for n in H]
    L+=["Param play(0);","Param ppq(0);","Param bpm(120);","Param hit(0);","Param velo(1);","Param shake(100);"]
    for i in M:
        L+=[f"Param shape{i}({FSHAPE[i-1]});",f"Param sync{i}(1);",f"Param rate{i}({FRATE[i-1]:.6f});",f"Param depth{i}(0);",f"Param target{i}(0);",f"Param on{i}(1);"]
        L+=[f"Param x{i}_{k}(0);" for k in range(1,ND+1)]
    for k in range(1,OWN+1): L+=[f"Param base{k}(50);",f"Param mn{k}(0);",f"Param rg{k}(1);"]
    L+=[f"{n} = h_{n};" for n in H]
    L+=["run = 0;","if (cnt < 0.5) {","\trun = 1;","\tcnt = 32;","}","cnt = cnt - 1;"]
    B=["dt = 32 / samplerate;","tempo = max(bpm, 1);","beatstep = dt * tempo / 60;","ishit = hit != lasthit;","lasthit = hit;",
       "songpos = songpos + beatstep;","if (ppq != lastppq) {","\tdrift = ppq - songpos;","\tif (abs(drift) > 0.1) {","\t\tsongpos = ppq;","\t} else {","\t\tsongpos = songpos + max(drift * 0.2, beatstep * -0.9);","\t}","}","lastppq = ppq;"]
    B+=[f"sum{k} = 0;" for k in range(1,OWN+1)]
    amt=lambda i,k:f"on{i} * clamp((target{i} == {k}) * depth{i} * 0.01 + x{i}_{k} * 0.01, -1, 1)"
    for i in M:
        p=8 if i==1 else i-1
        B+=[f"r{i} = clamp(rate{i} + ({amt(p,NR)}) * mo{p} * 0.5, 0, 1);",f"push{i} = ({amt(p,ND)}) * mo{p};",f"n{i} = floor(r{i} * 15 + 0.5);",f"beats{i} = 1;"]
        B+=tree(f"n{i}",0,15,lambda q:[f"beats{i} = {BEATS[q]:.12g};"],0)
        B+=[f"period{i} = beats{i} * 60 / tempo;",f"if (sync{i} < 0.5) {{",f"\tperiod{i} = 50 * pow(2000, 0 - r{i});","}",f"wrapped{i} = started < 0.5;",
            f"if (sync{i} * play > 0.5) {{",f"\tcyclepos{i} = songpos / beats{i};",f"\tnewcyc{i} = floor(cyclepos{i});",f"\tif (newcyc{i} != cyc{i}) {{",f"\t\twrapped{i} = 1;","\t}",f"\tcyc{i} = newcyc{i};",f"\tphase{i} = cyclepos{i} - newcyc{i};",
            "} else {",f"\tphase{i} = phase{i} + dt / period{i};",f"\tif (phase{i} >= 1) {{",f"\t\tphase{i} = phase{i} - floor(phase{i});",f"\t\twrapped{i} = 1;","\t}","}",
            f"if (wrapped{i} > 0.5) {{",f"\trfrom{i} = rto{i};",f"\trto{i} = noise();","}",f"fall{i} = exp(0 - dt * 3 / period{i});",f"val{i} = 0;",f"smooth{i} = 0.0003;",f"width{i} = 0.5;"]
        def shape(q):
            v=f"val{i}"; ph=f"phase{i}"; e=f"smooth{i} = 0.0012;"
            return [[f"{v} = sin(6.283185307 * {ph});"],[f"{v} = 1 - 4 * abs(wrap({ph} + 0.25, 0, 1) - 0.5);"],[f"{v} = 2 * {ph} - 1;",e],[f"{v} = 1 - 2 * {ph};",e],[f"{v} = 1 - 2 * ({ph} >= 0.5);",e],[f"{v} = rto{i};",e],
              [f"{v} = rfrom{i} + (rto{i} - rfrom{i}) * (0.5 - 0.5 * cos(3.141592654 * {ph}));"],
              [f"env{i} = env{i} * fall{i};",f"if (ishit > 0.5) {{",f"\tenv{i} = velo;","}",f"{v} = env{i};",f"width{i} = 1;"],
              [f"env{i} = env{i} * fall{i};",f"if (ishit > 0.5) {{",f"\tenv{i} = 1;","}",f"{v} = env{i};",f"width{i} = 1;"],
              [f"if (ishit > 0.5) {{",f"\tdice{i} = noise();","}",f"{v} = dice{i};",e]][q]
        B+=tree(f"shape{i}",0,9,shape,0)
        B+=[f"mo{i} = mo{i} + (val{i} - mo{i}) * (1 - exp(0 - dt / smooth{i}));"]
        for k in range(1,OWN+1):
            B+=[f"a{i}_{k} = {amt(i,k)};",f"if (target{i} == {k}) {{",f"\ta{i}_{k} = a{i}_{k} + push{i} * on{i};","} else {",f"\ta{i}_{k} = a{i}_{k} * max(0, 1 + push{i});","}",
                f"sum{k} = sum{k} + mo{i} * clamp(a{i}_{k}, -1, 1) * width{i};"]
    B+=["started = 1;"]+[f"off{k} = sum{k};" for k in range(1,OWN+1)]
    L+=["if (run > 0.5) {"]+["\t"+x for x in B]+["}"]
    L+=[f"h_{n} = {n};" for n in H]
    L+=[f"out{k} = mn{k} + rg{k} * clamp(base{k} * 0.01 + shake * 0.01 * off{k}, 0, 1);" for k in range(1,OWN+1)]
    L+=[f"out{OWN+i} = mo{i};" for i in M]+[f"out{OWN+8+i} = phase{i};" for i in M]
    return "\n".join(L)+"\n"
