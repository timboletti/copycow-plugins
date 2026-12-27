# Baut build/COPYCOW OCHS.amxd. Nur Python-Standardbibliothek: python3 Source/build.py
import json,struct,time,sys,os
import build_js
ROOT=os.path.join(build_js.HERE,'..'); OUT=build_js.OUT
open(os.path.join(OUT,'engine.genexpr'),'w').write(__import__('engine').gen())
from engine import *; from layout import *
FULL=geo(0); W=round(FULL['W']); HOLD=FULL['HOLD']; RND=FULL['RND']; G2=build_js.G2
MOON=build_js.MOON
NAME='COPYCOW OCHS'
APP={"major":8,"minor":6,"revision":5,"architecture":"x64","modernui":1}
boxes=[];lines=[];params={};n=[0]
py=[20]
def box(maxclass,ni,no,rect=None,pres=None,ot=None,**k):
    n[0]+=1; i=f'obj-{n[0]}'
    b=dict(id=i,maxclass=maxclass,numinlets=ni,numoutlets=no,patching_rect=rect or [0,0,60,22])
    if no: b['outlettype']=ot or ['']*no
    if pres: b['presentation']=1; b['presentation_rect']=[float(v) for v in pres]
    b.update(k); boxes.append({'box':b}); return i
def obj(text,ni,no,x,y,w=None,ot=None,**k): return box('newobj',ni,no,[x,y,w or max(40,len(text)*6.5+12),22],ot=ot,text=text,**k)
def msg(text,x,y): return box('message',2,1,[x,y,max(40,len(text)*6.5+12),22],text=text)
def con(a,o,b,i): lines.append({'patchline':{'source':[a,o],'destination':[b,i]}})
CLR=[0,0,0,0]
def param(kind,name,short,pres,x,y,valueof,ni,no,ot,**k):
    v=dict(parameter_longname=name,parameter_shortname=short,parameter_modmode=0,parameter_initial_enable=1); v.update(valueof)
    i=box(kind,ni,no,[x,y,44,48 if kind=='live.dial' else 18],pres,ot,parameter_enable=1,varname=name,saved_attribute_attributes={'valueof':v},**k)
    params[i]=[name,short,0]; return i
DC={c:CLR for c in('activedialcolor','activefgdialcolor','activeneedlecolor','bordercolor','dialcolor','fgdialcolor','focusbordercolor','needlecolor','panelcolor','textcolor','tricolor')}
def dial(name,short,cx,cy,r,x,y,lo,hi,init,unit,hint,exp=1.0):
    v=dict(parameter_type=0,parameter_mmin=lo,parameter_mmax=hi,parameter_initial=[init],parameter_unitstyle=unit)
    if exp!=1: v['parameter_exponent']=exp
    return param('live.dial',name,short,[cx-r,cy-r,2*r,2*r],x,y,v,1,2,['','float'],showname=0,shownumber=0,annotation_name=name,annotation=hint,**DC)
MC={c:CLR for c in('activebgcolor','bgcolor','bordercolor','focusbordercolor','textcolor','tricolor')}
def menu(name,short,enum,init,pres,x,y,hint):
    return param('live.menu',name,short,pres,x,y,dict(parameter_type=2,parameter_enum=enum,parameter_mmax=len(enum)-1,parameter_initial=[init]),1,3,['','','float'],annotation_name=name,annotation=hint,**MC)
TC={c:CLR for c in('activebgcolor','activebgoncolor','activetextcolor','activetextoncolor','bgcolor','bgoncolor','bordercolor','focusbordercolor','textcolor','textoffcolor')}
def button(name,mode,pres,x,y,hint):
    return param('live.text',name,name,pres,x,y,dict(parameter_type=2,parameter_enum=['off','on'],parameter_mmax=1,parameter_initial=[0]),1,2,['',''],mode=mode,text='',texton='',annotation_name=name,annotation=hint,**TC)

# controls first = in front
ctl={}
ctl['rate']=dial('Rate','Rate',*RATE,20,60,0.05,40.0,0.8,3,'Speed of LFO 1. The other seven follow, each slower than the one before.',4.0)
ctl['drift']=dial('Drift','Drift',*DRIFT,80,60,-100.0,100.0,0.0,5,'Lets one LFO speed up and slow down the whole herd.')
ctl['driftsrc']=menu('Drift By','Drift By',[f'LFO {i}' for i in range(1,9)],7,G2[0]['driftby'],140,60,'Which LFO does the drifting.')
ctl['hold']=button('Hold',1,G2[0]['hold'],200,60,'Stops all LFOs where they are.')
rnd=button('Random',0,G2[0]['random'],260,60,'New speed, drift, sources and name. Mappings, DEPTH and BASE stay as they are.')
case=param('live.menu','Case','Case',None,420,60,dict(parameter_type=2,parameter_enum=['METAL','WOOD','COWHIDE'],parameter_mmax=2,parameter_initial=[0],parameter_invisible=1),1,3,['','','float'])
moo=param('live.numbox','Moo','Moo',None,320,60,dict(parameter_type=0,parameter_mmin=0.0,parameter_mmax=float(MOON),parameter_initial=[25.0],parameter_unitstyle=0,parameter_invisible=1),1,2,['','float'])
mapb=[]
for i in range(1,9):
    ox=CX0+CW*(i-1); x=20+170*(i-1)
    ctl[f'depth{i}']=dial(f'Depth {i}',f'Depth {i}',ox+14.5,CY,KR,x,140,-100.0,100.0,50.0,5,'How far the target swings. Negative turns the curve upside down.')
    ctl[f'base{i}']=dial(f'Base {i}',f'Base {i}',ox+41.5,CY,KR,x+50,140,0.0,100.0,50.0,5,'Resting point of the target. Set automatically when you map.')
    ctl[f'src{i}']=menu(f'Source {i}',f'Source {i}',SRC,i-1,[ox+2,DY,CW-4,13],x+100,140,'Which curve drives this slot.')
    mapb.append(box('ubutton',1,4,[x,195,30,20],[ox+56,CY-9,20,20],['bang','bang','','int'],hltcolor=CLR,parameter_enable=0,varname=f'Map {i}',annotation_name=f'Map {i}',annotation='Press, then click any parameter in Live. Press again to release it.'))
JX=lambda f,pres,y,vn:box('jsui',1,1,[20,y,200,40],pres,filename=f,parameter_enable=0,ignoreclick=1,border=0,varname=vn)
screen=JX('ochs3_screen.js',[CX0-8,0,CW*8+16,H],560,'screen'); panel=JX('ochs3_panel.js',[0,0,W,H],610,'panel')
# engine
def genbox():
    b=[{'box':dict(id='obj-1',maxclass='newobj',numinlets=0,numoutlets=1,outlettype=[''],patching_rect=[20,10,30,22],text='in 1')},
       {'box':dict(id='obj-2',maxclass='codebox',code=gen(),fontface=0,fontname='<Monospaced>',fontsize=12.0,numinlets=1,numoutlets=16,outlettype=['']*16,patching_rect=[20,50,900,500])}]
    l=[]
    for i in range(16):
        b.append({'box':dict(id=f'obj-{i+3}',maxclass='newobj',numinlets=1,numoutlets=0,patching_rect=[20+55*i,570,45,22],text=f'out {i+1}')}); l.append({'patchline':{'source':['obj-2',i],'destination':[f'obj-{i+3}',0]}})
    return {'fileversion':1,'appversion':APP,'classnamespace':'dsp.gen','rect':[100,100,960,640],'bglocked':0,'openinpresentation':0,'default_fontsize':12.0,'default_fontface':0,'default_fontname':'Arial','gridonopen':1,'gridsize':[15,15],'gridsnaponopen':1,'boxes':b,'lines':l}
G=obj('gen~',1,16,500,330,900,['signal']*16,patcher=genbox())
js=obj('js ochs3_map.js',1,7,20,480,200,['']*7,saved_object_attributes={'filename':'ochs3_map.js','parameter_enable':0})
for k,i in ctl.items():
    x,y=next(b['box'] for b in boxes if b['box']['id']==i)['patching_rect'][:2]
    a=obj(f'prepend {k}',1,1,x,y+90); con(i,0,a,0); con(a,0,G,0)
    b=obj(f'prepend p {k}',1,1,x,y+115); con(i,0,b,0); con(b,0,screen,0); con(b,0,panel,0)
m=msg('random',260,130); con(rnd,0,m,0); con(m,0,js,0)
a=obj('prepend moo',1,1,320,130); con(moo,0,a,0); con(a,0,js,0)
con(js,0,G,0); con(js,1,screen,0); con(js,1,panel,0)
rem=obj('route 1 2 3 4 5 6 7 8',9,9,700,480,200); mem=obj('route 1 2 3 4 5 6 7 8',9,9,700,560,200)
con(js,2,rem,0); con(js,3,mem,0)
keep=n[0]; n[0]=899
size=param('live.menu','Size','Size',None,520,60,dict(parameter_type=2,parameter_enum=['FULL','SMALL'],parameter_mmax=1,parameter_initial=[0],parameter_invisible=1),1,3,['','','float'])
n[0]=keep
names=[*ctl,'moo','look','size']; ctl['moo']=moo; ctl['look']=case; ctl['size']=size
back=obj('route '+' '.join(names),len(names)+1,len(names)+1,20,680,1200); con(js,4,back,0)
for j,k in enumerate(names): con(back,j,ctl[k],0)
tick=obj('qmetro 40',2,1,1420,330,None,['bang']); tb=obj('t b b',1,2,1420,360,None,['bang','bang']); con(tick,0,tb,0)
tm=msg('tick',1420,390); con(tb,0,tm,0); con(tm,0,screen,0)
for i in range(8):
    x=20+170*i
    m=msg(f'map {i+1}',x,220); con(mapb[i],0,m,0); con(m,0,js,0)
    r=obj('live.remote~',2,0,x,520,saved_object_attributes={'_persistence':0,'smoothing':1.0}); con(G,i,r,0); con(rem,i,r,1)
    o=obj('live.observer id',2,2,x,600,saved_object_attributes={'_persistence':1}); con(mem,i,o,1)
    q=obj(f'prepend memory {i+1}',1,1,x,630); con(o,0,q,0); con(q,0,js,0)
    s=obj('snapshot~',2,1,1420+80*i,420,None,['float']); con(G,8+i,s,0); con(tb,1,s,0)
    q=obj(f'prepend phase {i+1}',1,1,1420+80*i,450); con(s,0,q,0); con(q,0,screen,0)
# housekeeping
td=obj('live.thisdevice',1,3,20,300,None,['bang','int','int']); dl=obj('deferlow',1,1,20,330); im=msg('init',20,360)
on=msg('1',90,360); con(dl,0,on,0); con(on,0,tick,0); con(td,0,dl,0); con(dl,0,im,0); con(im,0,js,0)
ac=obj('prepend isActive',1,1,120,330); con(td,1,ac,0); con(ac,0,js,0)
sp=obj('live.path live_set view selected_parameter',1,3,20,400); d2=obj('deferlow',1,1,20,425); q=obj('prepend selected',1,1,20,450); con(sp,1,d2,0); con(d2,0,q,0); con(q,0,js,0)
tp=obj('live.path this_device',1,3,300,400); d3=obj('deferlow',1,1,300,425); mm=msg('moved',300,450); con(tp,1,d3,0); con(d3,0,mm,0); con(mm,0,js,0)
mi=obj('midiin',1,1,1420,60,None,['int']); mo=obj('midiout',1,0,1420,100); con(mi,0,mo,0)
box('comment',1,0,[1420,20,360,20],text='MIDI passes straight through')
for j,(sz,w) in enumerate((('klein',G2[1]['width']),('voll',W))):
    for k,lk in enumerate(('fell','holz','metall')):
        box('fpic',1,1,[20+440*k,720+90*j,420,80],[0,0,w,H],['jit_matrix'],pic=f'ochs3_{sz}_{lk}.png',autofit=1,forceaspect=0,background=1,ignoreclick=1,varname=f'{sz}_{lk}',**({} if (sz,lk)==('voll','metall') else {'hidden':1}))
tp2=obj('thispatcher',1,2,700,640,None,['','']); con(js,5,tp2,0); con(js,6,td,0)
for i,m_ in ((case,'setlook'),(size,'setsize')):
    a=obj('prepend '+m_,1,1,420 if i==case else 540,100); con(i,0,a,0); con(a,0,js,0)
for cx,m_,nm,hint in [(FULL['SIZE'][0],'pick size 1','Size small','Narrow view. Everything keeps running.'),(FULL['SIZE'][1],'pick size 0','Size full','Full view.')]+[(x,f'pick look {j}',f'Look {j+1}: {t}','Changes the case only.') for j,(x,t) in enumerate(zip(FULL['LOOK'],('Metal','Wood','Cowhide')))]:
    u=box('ubutton',1,4,[cx*4,240,30,20],[cx-8,FY-8.5,16,17],['bang','bang','','int'],hltcolor=CLR,parameter_enable=0,annotation_name=nm,annotation=hint)
    m=msg(m_,cx*4,265); con(u,0,m,0); con(m,0,js,0)
boxes.sort(key=lambda b:0 if b['box']['maxclass']=='ubutton' else 1)  # Klickflaechen nach vorn
def bank(name,p): return {'index':0,'name':name,'parameters':p,'buttons':['-']*8}
pb=[bank('Herd',['Rate','Drift','Drift By','Hold','-','-','-','-'])]+[bank(b,[f'{b} {i}' for i in range(1,9)]) for b in('Depth','Base','Source')]
for i,b in enumerate(pb): b['index']=i
params['parameterbanks']={str(i):b for i,b in enumerate(pb)}; params['inherited_shortname']=1
files=[('ochs3_map.js','TEXT'),('ochs3_panel.js','TEXT'),('ochs3_screen.js','TEXT'),*[(f'ochs3_{a}_{b}.png','PNG ') for a in('voll','klein') for b in('metall','holz','fell')]]
now=1798243200+2082844800  # fester Zeitstempel, damit gleicher Code dieselbe Datei ergibt
P={'patcher':{'fileversion':1,'appversion':APP,'classnamespace':'box','rect':[60,100,1500,820],'openrect':[0.0,0.0,float(W),169.0],'bglocked':0,'openinpresentation':1,'default_fontsize':10.0,'default_fontface':0,'default_fontname':'Arial Bold','gridonopen':1,'gridsize':[8,8],'gridsnaponopen':1,'objectsnaponopen':1,'statusbarvisible':2,'toolbarvisible':1,'boxanimatetime':500,'enablehscroll':1,'enablevscroll':1,'devicewidth':float(W),'description':'Eight stomachs, no sync','digest':'','tags':'','style':'','boxes':boxes,'lines':lines,'parameters':params,
 'dependency_cache':[{'name':f,'bootpath':'.','patcherrelativepath':'.','type':t,'implicit':1} for f,t in files],'latency':0,'is_mpe':0,'minimum_live_version':'','minimum_max_version':'','platform_compatibility':0,
 'project':{'version':1,'creationdate':now,'modificationdate':now,'viewrect':[25,106,300,500],'autoorganize':1,'hideprojectwindow':1,'showdependencies':1,'autolocalize':0,'contents':{'patchers':{},'media':{f:{'kind':'imagefile','local':1} for f,t in files if t=='PNG '},'code':{f:{'kind':'javascript','local':1} for f,t in files if t=='TEXT'}},'layout':{},'searchpath':{},'detailsvisible':0,'amxdtype':1835887981,'readonly':0,'devpathtype':0,'devpath':'.','sortmode':0,'viewmode':0},'autosave':0}}
main=json.dumps(P,indent=1).encode()+b'\n\0'
def fld(t,d): return t+struct.pack('>I',8+len(d))+d
def cstr(s): s=s.encode()+b'\0'; return s+b'\0'*(-len(s)%4)
def entry(ty,name,size,off,flag):
    e=fld(b'type',ty.encode())+fld(b'fnam',cstr(name))+fld(b'sz32',struct.pack('>I',size))+fld(b'of32',struct.pack('>I',off))+fld(b'vers',b'\0'*4)+fld(b'flag',struct.pack('>I',flag))+fld(b'mdat',struct.pack('>I',now&0xffffffff))
    return fld(b'dire',e)
data=b'';ent=b''
for f,t,fl,c in [(NAME+'.amxd','JSON',0x11,main)]+[(f,t,0,open(os.path.join(OUT if t=='TEXT' else os.path.join(ROOT,'Resources'),f),'rb').read()) for f,t in files]:
    ent+=entry(t,f,len(c),16+len(data),fl); data+=c
pt=b'mx@c'+struct.pack('>III',16,0,16+len(data))+data+fld(b'dlst',ent)
open(os.path.join(OUT,NAME+'.amxd'),'wb').write(b'ampf'+struct.pack('<I',4)+b'mmmm'+b'meta'+struct.pack('<II',4,7)+b'ptch'+struct.pack('<I',len(pt))+pt)
# self check
ib={b['box']['id']:b['box'] for b in boxes}
for l in lines:
    s,d=l['patchline']['source'],l['patchline']['destination']; assert s[1]<ib[s[0]]['numoutlets'] and d[1]<ib[d[0]]['numinlets'],(ib[s[0]],ib[d[0]])
print(len(boxes),'boxes',len(lines),'lines',len(pt))
