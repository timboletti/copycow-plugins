# Die acht LFOs, die 16 abgeleiteten Quellen und die acht Slots als GenExpr-Code fuer gen~
R=[1,.56,.31,.171,.0936,.0497,.0263,.0131]
SRC=["LFO %d"%i for i in range(1,9)]+["RECT 1","RECT 3","RECT 5","RECT 7","MAX 2+3","MIN 2+3","MAX 6+7","MIN 6+7",
 "TRIG 2","TRIG 2+4","TRIG 2+4+6","TRIG 2+4+6+8","RND 1234","RND 5678","RND 1357","RND 2468"]
def gen():
    L=["// COPYCOW OCHS - 8 free running triangle LFOs plus derived sources"]
    L+=["tri(p) {","\treturn 1 - 4 * abs(p - 0.5);","}"]
    for i in range(1,9): L+=[f"History p{i}(0);"]
    L+=["History started(0);","History lastshake(0);","Param rate(0.8);","Param drift(0);","Param driftsrc(7);","Param hold(0);","Param shake(0);"]
    for i in range(1,9): L+=[f"Param src{i}({i-1});",f"Param depth{i}(50);",f"Param base{i}(50);",f"Param mn{i}(0);",f"Param rg{i}(1);"]
    for i in range(1,9): L+=[f"b{i} = p{i};"]
    L+=["if (started < 0.5 || shake != lastshake) {"]+[f"\tb{i} = abs(noise());" for i in range(1,9)]+["}","started = 1;","lastshake = shake;"]
    L+=["cvp = b1;"]+[f"if (driftsrc > {i-1.5}) {{ cvp = b{i}; }}" for i in range(2,9)]
    L+=["f = rate * exp2(drift * 0.03 * tri(cvp));","if (hold > 0.5) { f = 0; }"]
    for i in range(1,9): L+=[f"ph{i} = wrap(b{i} + min(f * {R[i-1]}, 200) / samplerate, 0, 1);",f"p{i} = ph{i};",f"t{i} = tri(ph{i});"]
    for i in (2,4,6,8): L+=[f"g{i} = ph{i} < min(0.5, 0.05 * rate * {R[i-1]});"]
    e=[f"t{i}" for i in range(1,9)]+[f"abs(t{i})" for i in (1,3,5,7)]+["max(t2, t3)","min(t2, t3)","max(t6, t7)","min(t6, t7)"]
    e+=["g2","max(g2, g4)","max(max(g2, g4), g6)","max(max(g2, g4), max(g6, g8))"]
    e+=[f"((t{a} > 0) * 8 + (t{b} > 0) * 4 + (t{c} > 0) * 2 + (t{d} > 0)) / 7.5 - 1" for a,b,c,d in ("1234","5678","1357","2468")]
    # uni: x in 0..1 ; bipolar halved so that depth 100 = full travel
    for k,x in enumerate(e): L+=[f"s{k} = {x};" if 8<=k<=11 or 16<=k<=19 else f"s{k} = 0.5 * ({x});"]
    for i in range(1,9):
        L+=[f"v{i} = s0;"]
        # binary tree of plain ifs
        def tree(lo,hi,ind):
            t="\t"*ind
            if lo==hi: return [f"{t}v{i} = s{lo};"]
            m=(lo+hi)//2
            return [f"{t}if (src{i} < {m+.5}) {{"]+tree(lo,m,ind+1)+[f"{t}}} else {{"]+tree(m+1,hi,ind+1)+[f"{t}}}"]
        L+=tree(0,23,0)
        L+=[f"out{i} = mn{i} + rg{i} * clamp(base{i} * 0.01 + depth{i} * 0.01 * v{i}, 0, 1);"]
    L+=[f"out{i+8} = ph{i};" for i in range(1,9)]
    return "\n".join(L)+"\n"
