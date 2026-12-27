from T import *;import json
H=['ring_lo','ring_mid','ring_hi','flut','dens40','dens100','rt_b80','rt_b160','lv_b80','rt_t4k','lv_t4k','rt']
print(' '*18+' '.join('%8s'%h for h in H))
for r in range(4):
    for n in '0ABC':
        s=BASE[r] if n=='0' else np.array(json.load(open(f'v_{r}{n}.json')))
        M=[measure(r,s,d,b,leads=(0,24000)) for d,b in((.45,.55),(.45,.08),(.15,.55),(.8,.55),(.45,1.))]
        print('%-10s %s mittel '%(R[r],n)+' '.join('%8.2f'%np.mean([m[h] for m in M]) for h in H));print('%-10s %s schlimm'%('','')+' '.join('%8.2f'%np.max([m[h] for m in M]) for h in H[:4]))
