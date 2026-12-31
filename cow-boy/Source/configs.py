# Erzeugt fuer jede Cow die Datei, mit der Live ihre Regler zeigt (Plug-In Configurations). Nummern der Regler: JUCE-Hash der Parameter-Id
import json,os,re,subprocess,shutil,struct
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); M=json.loads(subprocess.run(['node',R+'/Source/maps.mjs'],capture_output=True,text=True,check=True).stdout)
def cid(m,c): h=('abcdef019182faeb'+(m+c).encode().hex()); return '-'.join([h[:8],h[8:12],h[12:16],h[16:20],h[20:]])
ID={'BUCK-IT':'Bukt','COW-LAPSE':'Lpse','COW-RUS':'Cwrs','COWA-BONGO':'Cbon','DEJA-MOO':'Deja','DUB-BULL':'Dbbl','FAT-COW':'Fatc','FILTER-FARM':'Flfm','GRAZE':'Graz','HAY-HAT':'Hayh','HAY-WIRE':'Hayw','HERD-AGAIN':'Herd','LACTIC-ACID':'Lact','MAD-COW':'Madc','MILKY-WAY':'Mlky','MOO-BIUS':'Mbiu','MOO-WER':'Mowr','MOOCHLA':'Moch','MOOSEQ':'Carp','PAN-COW':'Pncw','RUMI-NATE':'Rumi','RUMP-SHOT':'Rump','TRI-MOO':'Trim'}
ID={k:('Cpcw',v) for k,v in ID.items()}; ID.update({'MOUH-SAIC':('Copy','Moos'),'PITCH-FORK':('Copy','Pfrk'),'ELECTRIC-COWBELL':('Copy','Zapk'),'MOUHVE-OVER':('Tmbo','Spdk'),'PUMP-HOUSE':('Tmbo','Tmdk')})
INSTR='BUCK-IT COWA-BONGO ELECTRIC-COWBELL GRAZE HAY-HAT HAY-WIRE LACTIC-ACID MILKY-WAY MOOCHLA MOOSEQ RUMP-SHOT TRI-MOO'.split()
def jh(s):
    h=0
    for c in s: h=(h*31+ord(c))&0xffffffff
    return h&0x7fffffff
def four(c): return struct.unpack('>I',c.encode())[0]
def au(kind,m,c): return f"device:au:{kind}:{four(m)}:{four(c)}:{four('aumu' if kind=='instr' else 'aufx')}"
assert au('instr','Cpcw','Lact')=='device:au:instr:1131438967:1281450868:1635085685'  # so speichert Live sie selbst
OUT=R+'/build/Plug-In Configurations'; shutil.rmtree(OUT,ignore_errors=True); fehlt=[]; n=0
def write(cow,name,dev):
    P={}
    for l in open(f'{R}/Source/params/{cow.lower()}.tsv').read().split('\n'):
        if '\t' in l: i,k=l.split('\t',1); P.setdefault(k.lower(),(int(i[1:]) if i[0]=='#' else jh(i),k))
    m=M[cow]; q=[]; seen=set()
    def add(k,x,y):
        if not k or k in seen: return False
        if k.lower() not in P: fehlt.append((name,k)); return False
        seen.add(k); i,kk=P[k.lower()]; q.append({'name':kk,'id':i,'x-slot':x,'y-slot':y}); return True
    for i,k in enumerate(m['k']): add(k,i%4+4*(i//16),i%16//4)
    c=8
    for k in m['p']:
        if add(k,8+(c-8)//4,(c-8)%4): c+=1
    d={'id':'application/vnd.ableton.plugin-configuration','version':'1.0','device-id':f'{dev}?n={name.replace(" ","%20")}','mpe-enabled':False,'mpe-settings':{'zone-type':0,'first-note-channel':1,'last-note-channel':15},'groups':[{'name':'Default','parameters':q}]}
    p=f"{OUT}/{'Audio Units' if ':au:' in dev else 'VST3s'}/COPYCOW/{name}"; os.makedirs(p); open(p+'/Default.appc','w').write(json.dumps(d,indent=4,ensure_ascii=False)); return len(q)
for cow in M:
    if cow=='NOSE-RING': a=[write(cow,'CC NOSE-RING','device:vst3:audiofx:434f5059-434f-574e-4f53-4552494e4731'),write(cow,'CC NOSE-RING SYNTH','device:vst3:instr:434f5059-434f-574e-4f53-4552494e4732'),write(cow,'CC NOSE-RING',au('audiofx','Cpcw','Nose')),write(cow,'CC NOSE-RING SYNTH',au('instr','Cpcw','Nosy'))]
    else: a=[write(cow,'CC '+cow,f"device:vst3:{'instr' if cow in INSTR else 'audiofx'}:{cid(*ID[cow])}"),write(cow,'CC '+cow,au('instr' if cow in INSTR else 'audiofx',*ID[cow]))]
    n+=len(a); assert max(a)<=128
print(n,'Dateien, fehlt:',fehlt)
