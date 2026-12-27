# Baut build/CC MILK-BAR.amxd. Nur Python-Standardbibliothek: python3 Source/build.py
import json,struct,os
import build_js
from build_js import *
ROOT=os.path.join(HERE,'..'); VERSION=open(os.path.join(ROOT,'VERSION')).read().strip(); NAME='CC MILK-BAR'
open(os.path.join(OUT,'engine.genexpr'),'w').write(gen())
FULL=geo(0); W=round(FULL['W'])
APP={"major":8,"minor":6,"revision":5,"architecture":"x64","modernui":1}
boxes=[];lines=[];params={};n=[0];CLR=[0,0,0,0]
def box(maxclass,ni,no,rect=None,pres=None,ot=None,**k):
    n[0]+=1; i=f'obj-{n[0]}'; b=dict(id=i,maxclass=maxclass,numinlets=ni,numoutlets=no,patching_rect=rect or [0,0,60,22])
    if no: b['outlettype']=ot or ['']*no
    if pres: b['presentation']=1; b['presentation_rect']=[float(v) for v in pres]
    b.update(k); boxes.append({'box':b}); return i
def obj(text,ni,no,x,y,w=None,ot=None,**k): return box('newobj',ni,no,[x,y,w or max(40,len(text)*6.5+12),22],ot=ot,text=text,**k)
def msg(text,x,y): return box('message',2,1,[x,y,max(40,len(text)*6.5+12),22],text=text)
def con(a,o,b,i): lines.append({'patchline':{'source':[a,o],'destination':[b,i]}})
def param(kind,name,pres,x,y,valueof,ni,no,ot,**k):
    v=dict(parameter_longname=name,parameter_shortname=name,parameter_modmode=0,parameter_initial_enable=1); v.update(valueof)
    i=box(kind,ni,no,[x,y,44,48 if kind=='live.dial' else 18],pres,ot,parameter_enable=1,varname=name,saved_attribute_attributes={'valueof':v},**k)
    params[i]=[name,name,0]; return i
DC={c:CLR for c in('activedialcolor','activefgdialcolor','activeneedlecolor','bordercolor','dialcolor','fgdialcolor','focusbordercolor','needlecolor','panelcolor','textcolor','tricolor')}
TC={c:CLR for c in('activebgcolor','activebgoncolor','activetextcolor','activetextoncolor','bgcolor','bgoncolor','bordercolor','focusbordercolor','textcolor','textoffcolor')}
def dial(name,c,x,y,lo,hi,init,unit,hint): return param('live.dial',name,sq(c),x,y,dict(parameter_type=0,parameter_mmin=lo,parameter_mmax=hi,parameter_initial=[init],parameter_unitstyle=unit),1,2,['','float'],showname=0,shownumber=0,annotation_name=name,annotation=hint,**DC)
def menu(name,enum,init,x,y,inv=0): return param('live.menu',name,None,x,y,dict(parameter_type=2,parameter_enum=enum,parameter_mmax=len(enum)-1,parameter_initial=[init],parameter_invisible=inv),1,3,['','','float'])
def num(name,lo,hi,init,x,y,inv=0,unit=1): return param('live.numbox',name,None,x,y,dict(parameter_type=0,parameter_mmin=lo,parameter_mmax=hi,parameter_initial=[init],parameter_unitstyle=unit,parameter_invisible=inv),1,2,['','float'])
def button(name,r,x,y,hint): return param('live.text',name,r,x,y,dict(parameter_type=2,parameter_enum=['off','on'],parameter_mmax=1,parameter_initial=[0]),1,2,['',''],mode=0,text='',texton='',annotation_name=name,annotation=hint,**TC)

ctl={}; ctl['shake']=dial('Shake',SHAKE,20,60,0.0,200.0,100.0,5,'How strongly all eight modulators move their targets.')
hitb=button('Hit',sq(HIT),80,60,'Fires HIT, VELO and DICE by hand. Incoming MIDI notes do the same.')
rndb=button('Random',G2[0]['random'],140,60,'New shapes, timing, depths and name. Your mappings and resting points stay.')
clrb=button('Clear',G2[0]['clear'],200,60,'Sets every depth to zero. Shapes, timing and main targets stay.')
for i in M:
    x=20+170*(i-1); ox=CX0+CW*(i-1)
    ctl[f'rate{i}']=dial(f'Rate {i}',(ox+RKN[0],*RKN[1:]),x,120,0.0,1.0,round(FRATE[i-1],6),1,'Speed: note values with SYNC, 0.02 to 40 Hz with FREE. Decay time for HIT and VELO.')
    ctl[f'depth{i}']=dial(f'Depth {i}',(ox+DKN[0],*DKN[1:]),x+50,120,-100.0,100.0,0.0,5,'How far the target moves. Negative turns the shape upside down.')
    ctl[f'shape{i}']=menu(f'Shape {i}',SHAPES,FSHAPE[i-1],x+100,120); ctl[f'sync{i}']=menu(f'Sync {i}',['FREE','SYNC'],1,x+100,140); ctl[f'on{i}']=menu(f'On {i}',['OFF','ON'],1,x+100,160)
TN=['NONE']+[f'GLASS {k}' for k in range(1,OWN+1)]+['NEXT RATE','NEXT DEPTH']
for i in M: ctl[f'target{i}']=menu(f'Target {i}',TN,0,20+170*(i-1)+100,180,1)
for k in range(1,OWN+1): ctl[f'base{k}']=num(f'Base {k}',0.0,100.0,50.0,20+60*(k-1),210,0,5)
for i in M:
    for k in range(1,ND+1): ctl[f'x{i}_{k}']=num(f'Extra {i} {k}',-100.0,100.0,0.0,20+50*(k-1),240+20*(i-1),1)
own={'moo':num('Moo',0.0,float(MOON),25.0,800,60,1),'look':menu('Look',['METAL','WOOD','COWHIDE'],0,860,60,1),'size':menu('Size',['FULL','SMALL'],0,920,60,1)}
JX=lambda f,pres,y,vn,ig=1:box('jsui',1,1,[20,y,200,40],pres,filename=f'milkbar_{f}.js',parameter_enable=0,ignoreclick=ig,border=0,varname=vn)
touch=JX('touch',[CX0,DY,CW*8,DH],560,'touch',0); screen=JX('screen',[CX0-8,0,CW*8+16,H],610,'screen'); panel=JX('panel',[0,0,W,H],660,'panel')
def genbox():
    b=[{'box':dict(id='obj-1',maxclass='newobj',numinlets=0,numoutlets=1,outlettype=[''],patching_rect=[20,10,30,22],text='in 1')},
       {'box':dict(id='obj-2',maxclass='codebox',code=gen(),fontface=0,fontname='<Monospaced>',fontsize=12.0,numinlets=1,numoutlets=28,outlettype=['']*28,patching_rect=[20,50,1500,500])}]; l=[]
    for i in range(28):
        b.append({'box':dict(id=f'obj-{i+3}',maxclass='newobj',numinlets=1,numoutlets=0,patching_rect=[20+55*i,570,45,22],text=f'out {i+1}')}); l.append({'patchline':{'source':['obj-2',i],'destination':[f'obj-{i+3}',0]}})
    return {'fileversion':1,'appversion':APP,'classnamespace':'dsp.gen','rect':[100,100,1560,640],'bglocked':0,'openinpresentation':0,'default_fontsize':12.0,'default_fontface':0,'default_fontname':'Arial','gridonopen':1,'gridsize':[15,15],'gridsnaponopen':1,'boxes':b,'lines':l}
G=obj('gen~',1,28,500,440,1200,['signal']*28,patcher=genbox())
js=obj('js milkbar_map.js',1,7,20,480,200,['']*7,saved_object_attributes={'filename':'milkbar_map.js','parameter_enable':0})
rect_of=lambda i:next(b['box'] for b in boxes if b['box']['id']==i)['patching_rect']
for k,i in ctl.items():
    x,y=rect_of(i)[:2]; a=obj(f'prepend {k}',1,1,x+3,y+4); con(i,0,a,0)
    for d in(G,panel,screen,js): con(a,0,d,0)
for k,i in own.items(): a=obj(f'prepend {k}',1,1,rect_of(i)[0],90); con(i,0,a,0); con(a,0,js,0)
con(touch,0,js,0); con(js,0,G,0); con(js,1,panel,0); con(js,1,screen,0)
R12=' '.join(str(k) for k in range(1,OWN+1))
rem=obj('route '+R12,OWN+1,OWN+1,700,480,300); mem=obj('route '+R12,OWN+1,OWN+1,700,560,300); con(js,2,rem,0); con(js,3,mem,0)
allc={**ctl,**own}; back=obj('route '+' '.join(allc),len(allc)+1,len(allc)+1,20,720,2400); con(js,4,back,0)
for j,k in enumerate(allc): con(back,j,allc[k],0)
for k in range(OWN):
    x=20+130*k
    r=obj('live.remote~',2,0,x,520,saved_object_attributes={'_persistence':0,'smoothing':1.0}); con(G,k,r,0); con(rem,k,r,1)
    o=obj('live.observer id',2,2,x,600,saved_object_attributes={'_persistence':1}); con(mem,k,o,1); q=obj(f'prepend memory {k+1}',1,1,x,630); con(o,0,q,0); con(q,0,js,0)
# hits: every note-on and the red button
mi=obj('midiin',1,1,1420,20,None,['int']); mo=obj('midiout',1,0,1500,20); con(mi,0,mo,0)
mp=obj('midiparse',1,8,1420,45,None,['','','','int','int','','int','']); un=obj('unpack 0 0',1,2,1420,70,None,['int','int']); se=obj('sel 0',2,2,1480,95,None,['bang','']); tr=obj('t b f',1,2,1480,120,None,['bang','float'])
con(mi,0,mp,0); con(mp,0,un,0); con(un,1,se,0); con(se,1,tr,0)
dv=obj('/ 127.',2,1,1560,145,None,['float']); pv=obj('prepend velo',1,1,1560,170); con(tr,1,dv,0); con(dv,0,pv,0); con(pv,0,G,0)
ct=obj('counter 1 8000000',5,4,1480,195,None,['int','','','int']); ph=obj('prepend hit',1,1,1480,220); con(tr,0,ct,0); con(ct,0,ph,0); con(ph,0,G,0)
hb=obj('t b b b',1,3,1700,95,None,['bang']*3); one=msg('velo 1.',1760,120); pr=msg('press hit',1700,145); con(hitb,0,hb,0); con(hb,2,one,0); con(one,0,G,0); con(hb,1,ct,0); con(hb,0,pr,0); con(pr,0,panel,0)
for b_,m_,x in((rndb,'random',140),(clrb,'clear',200)): m=msg(m_,x,90); con(b_,0,m,0); con(m,0,js,0)
# song position from Live
mt=obj('metro 10',2,1,1420,260,None,['bang']); tp=obj('transport',2,9,1420,285,300,['int','int','float','float','float','','int','float','']); con(mt,0,tp,0)
a=obj('prepend bpm',1,1,1420,315); con(tp,4,a,0); con(a,0,G,0); a=obj('prepend tempo',1,1,1420,340); con(tp,4,a,0); con(a,0,panel,0)
a=obj('prepend play',1,1,1540,315); con(tp,6,a,0); con(a,0,G,0); q=obj('/ 480.',2,1,1640,315,None,['float']); a=obj('prepend ppq',1,1,1640,340); con(tp,7,q,0); con(q,0,a,0); con(a,0,G,0)
# display clock
tick=obj('qmetro 40',2,1,1420,380,None,['bang']); tb=obj('t b b',1,2,1420,405,None,['bang','bang']); tm=msg('tick',1420,430); con(tick,0,tb,0); con(tb,0,tm,0); con(tm,0,screen,0)
for i in range(8):
    for j,nm in enumerate(('setout','setphase')):
        s=obj('snapshot~',2,1,1720+90*i,460+60*j,None,['float']); con(G,OWN+8*j+i,s,0); con(tb,1,s,0); q=obj(f'prepend {nm} {i+1}',1,1,1720+90*i,485+60*j); con(s,0,q,0); con(q,0,screen,0)
# housekeeping
td=obj('live.thisdevice',1,3,20,400,None,['bang','int','int']); dl=obj('deferlow',1,1,20,425); im=msg('init',20,450); on=msg('1',90,450)
con(td,0,dl,0); con(dl,0,on,0); con(on,0,tick,0); con(on,0,mt,0); con(dl,0,im,0); con(im,0,js,0)
a=obj('prepend isActive',1,1,140,425); con(td,1,a,0); con(a,0,js,0)
sp=obj('live.path live_set view selected_parameter',1,3,260,400); d2=obj('deferlow',1,1,260,425); q=obj('prepend selected',1,1,260,450); con(sp,1,d2,0); con(d2,0,q,0); con(q,0,js,0)
tp1=obj('live.path this_device',1,3,560,400); d3=obj('deferlow',1,1,560,425); mm=msg('moved',560,450); con(tp1,1,d3,0); con(d3,0,mm,0); con(mm,0,js,0)
tpt=obj('thispatcher',1,2,700,640,None,['','']); con(js,5,tpt,0); con(js,6,td,0)
for j,(sz,w) in enumerate((('klein',G2[1]['width']),('voll',W))):
    for k,lk in enumerate(('fell','holz','metall')):
        box('fpic',1,1,[20+440*k,760+90*j,420,80],[0,0,w,H],['jit_matrix'],pic=f'milkbar_{sz}_{lk}.png',autofit=1,forceaspect=0,background=1,ignoreclick=1,varname=f'{sz}_{lk}',**({} if (sz,lk)==('voll','metall') else {'hidden':1}))
def click(nm,r,m_,hint,vn=None,x=0):
    u=box('ubutton',1,4,[980+90*x,60,30,20],r,['bang','bang','','int'],hltcolor=CLR,parameter_enable=0,annotation_name=nm,annotation=hint,hint=nm,**({'varname':vn} if vn else {}))
    if m_: m=msg(m_,980+90*x,85); con(u,0,m,0); con(m,0,js,0)
click(f'MILK-BAR {VERSION}',G2[0]['badge'],None,'COPYCOW','version')
click('Grid',[FULL['MINI'][0]+80,142,30,14],'grid','Table with all modulators and all targets.','grid',1)
click('Size small',[FULL['SIZE'][0]-8,FY-8.5,16,17],'pick size 1','Narrow view. Everything keeps running.',None,2); click('Size full',[FULL['SIZE'][1]-8,FY-8.5,16,17],'pick size 0','Full view.',None,3)
for j,(x,t) in enumerate(zip(FULL['LOOK'],('Metal','Wood','Cowhide'))): click(t,[x-8,FY-8.5,16,17],f'pick look {j}','Changes the case only.',None,4+j)
boxes.sort(key=lambda b:0 if b['box']['maxclass']=='ubutton' else 1)  # Klickflaechen nach vorn
pb=[('Bar',['Shake','Hit','Random','Clear','-','-','-','-'])]+[(b,[f'{b} {i}' for i in M]) for b in('Depth','Rate','Shape','On','Sync')]
params['parameterbanks']={str(i):{'index':i,'name':a,'parameters':p,'buttons':['-']*8} for i,(a,p) in enumerate(pb)}; params['inherited_shortname']=1
files=[(f'milkbar_{s}.js','TEXT') for s in SCRIPTS]+[(f'milkbar_{a}_{b}.png','PNG ') for a in('voll','klein') for b in('metall','holz','fell')]
now=1798329600+2082844800  # fester Zeitstempel, damit gleicher Code dieselbe Datei ergibt
P={'patcher':{'fileversion':1,'appversion':APP,'classnamespace':'box','rect':[60,100,1500,900],'openrect':[0.0,0.0,float(W),169.0],'bglocked':0,'openinpresentation':1,'default_fontsize':10.0,'default_fontface':0,'default_fontname':'Arial Bold','gridonopen':1,'gridsize':[8,8],'gridsnaponopen':1,'objectsnaponopen':1,'statusbarvisible':2,'toolbarvisible':1,'boxanimatetime':500,'enablehscroll':1,'enablevscroll':1,'devicewidth':float(W),'description':'Serves the whole herd','digest':'','tags':'','style':'','boxes':boxes,'lines':lines,'parameters':params,
 'dependency_cache':[{'name':f,'bootpath':'.','patcherrelativepath':'.','type':t,'implicit':1} for f,t in files],'latency':0,'is_mpe':0,'minimum_live_version':'','minimum_max_version':'','platform_compatibility':0,
 'project':{'version':1,'creationdate':now,'modificationdate':now,'viewrect':[25,106,300,500],'autoorganize':1,'hideprojectwindow':1,'showdependencies':1,'autolocalize':0,'contents':{'patchers':{},'media':{f:{'kind':'imagefile','local':1} for f,t in files if t=='PNG '},'code':{f:{'kind':'javascript','local':1} for f,t in files if t=='TEXT'}},'layout':{},'searchpath':{},'detailsvisible':0,'amxdtype':1835887981,'readonly':0,'devpathtype':0,'devpath':'.','sortmode':0,'viewmode':0},'autosave':0}}
main=json.dumps(P,indent=1).encode()+b'\n\0'
def fld(t,d): return t+struct.pack('>I',8+len(d))+d
def cstr(s): s=s.encode()+b'\0'; return s+b'\0'*(-len(s)%4)
data=b'';ent=b''
for f,t,fl,c in [(NAME+'.amxd','JSON',0x11,main)]+[(f,t,0,open(os.path.join(OUT if t=='TEXT' else os.path.join(ROOT,'Resources'),f),'rb').read()) for f,t in files]:
    I=lambda v:struct.pack('>I',v&0xffffffff)
    ent+=fld(b'dire',fld(b'type',t.encode())+fld(b'fnam',cstr(f))+fld(b'sz32',I(len(c)))+fld(b'of32',I(16+len(data)))+fld(b'vers',I(0))+fld(b'flag',I(fl))+fld(b'mdat',I(now))); data+=c
pt=b'mx@c'+struct.pack('>III',16,0,16+len(data))+data+fld(b'dlst',ent)
open(os.path.join(OUT,NAME+'.amxd'),'wb').write(b'ampf'+struct.pack('<I',4)+b'mmmm'+b'meta'+struct.pack('<II',4,7)+b'ptch'+struct.pack('<I',len(pt))+pt)
ib={b['box']['id']:b['box'] for b in boxes}
for l in lines:
    s,d=l['patchline']['source'],l['patchline']['destination']; assert s[1]<ib[s[0]]['numoutlets'] and d[1]<ib[d[0]]['numinlets'],(ib[s[0]],ib[d[0]])
print(NAME,VERSION,len(boxes),'Objekte',len(params)-2,'Parameter',len(pt),'Bytes')
