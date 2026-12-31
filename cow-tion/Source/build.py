# Baut "CC COW-TION.amxd" und "CC COW-TION CALF.amxd": python3 Source/build.py. Verpackung wie bei COW-BOY, aber als Audio-Effekt
import json,struct,os
HERE=os.path.dirname(os.path.abspath(__file__)); ROOT=os.path.join(HERE,'..'); OUT=os.path.join(ROOT,'build'); os.makedirs(OUT,exist_ok=True)
VERSION=open(os.path.join(ROOT,'VERSION')).read().strip()
rd=lambda n:open(os.path.join(HERE,n),encoding='utf8').read()
G=json.loads(rd('layout.json')); font=json.dumps(json.loads(rd('vt323_glyphs.json')),separators=(',',':'))
for n in('brain','screen','calf'):
    s=rd(n+'.js').replace('//@@FONT','var FONT = '+font+';').replace('//@@GEO','var GEO = '+json.dumps(G)+';'); assert '@@' not in s
    open(os.path.join(OUT,f'cowtion_{n}.js'),'w',encoding='utf8').write(s)
APP={"major":8,"minor":6,"revision":5,"architecture":"x64","modernui":1}
BUS='copycow_cowtion'
class Patch:
    def __init__(s): s.boxes=[]; s.lines=[]; s.n=0
    def box(s,maxclass,ni,no,rect=None,pres=None,ot=None,**k):
        s.n+=1; i=f'obj-{s.n}'; b=dict(id=i,maxclass=maxclass,numinlets=ni,numoutlets=no,patching_rect=rect or [0,0,60,22])
        if no: b['outlettype']=ot or ['']*no
        if pres: b['presentation']=1; b['presentation_rect']=[float(v) for v in pres]
        b.update(k); s.boxes.append({'box':b}); return i
    def obj(s,text,ni,no,x,y,w=None,ot=None,**k): return s.box('newobj',ni,no,[x,y,w or max(40,len(text)*6.5+12),22],ot=ot,text=text,**k)
    def msg(s,text,x,y): return s.box('message',2,1,[x,y,max(40,len(text)*6.5+12),22],text=text)
    def con(s,a,o,b,i): s.lines.append({'patchline':{'source':[a,o],'destination':[b,i]}})
    def check(s):
        ib={b['box']['id']:b['box'] for b in s.boxes}
        for l in s.lines:
            a,d=l['patchline']['source'],l['patchline']['destination']; assert a[1]<ib[a[0]]['numoutlets'] and d[1]<ib[d[0]]['numinlets'],(ib[a[0]],ib[d[0]])

def audio(P,target,inlet=0):
    pi=P.obj('plugin~',2,2,600,20,None,['signal','signal']); po=P.obj('plugout~',2,2,600,200,None,['signal','signal']); pk=P.obj('pack 0. 0.',2,1,600,110); pp=P.obj('prepend peak',1,1,600,140)
    for c in(0,1): a=P.obj('peakamp~ 100',2,1,600+100*c,70,None,['float']); P.con(pi,c,po,c); P.con(pi,c,a,0); P.con(a,0,pk,c)
    P.con(pk,0,pp,0); P.con(pp,0,target,inlet)
def start(P,target):
    td=P.obj('live.thisdevice',1,3,20,140,None,['bang','int','int']); dl=P.obj('deferlow',1,1,20,165); im=P.msg('init',20,190); P.con(td,0,dl,0); P.con(dl,0,im,0); P.con(im,0,target,0)
def pic(P,f,r,**k): return P.box('fpic',1,1,[420,400,360,85],r,['jit_matrix'],pic=f,autofit=1,forceaspect=0,background=1,ignoreclick=1,**k)
def pack(NAME,P,W,files,params,desc):
    P.check(); order={'jsui':0,'fpic':2}; P.boxes.sort(key=lambda b:order.get(b['box']['maxclass'],1)+(0.5 if b['box'].get('varname')=='case' else 0))
    params['parameterbanks']={'0':{'index':0,'name':'','parameters':['-']*8,'buttons':['-']*8}}; params['inherited_shortname']=1
    now=1798675200+2082844800
    D={'patcher':{'fileversion':1,'appversion':APP,'classnamespace':'box','rect':[60,100,1100,620],'openrect':[0.0,0.0,float(W),169.0],'bglocked':0,'openinpresentation':1,'default_fontsize':10.0,'default_fontface':0,'default_fontname':'Arial Bold','gridonopen':1,'gridsize':[8,8],'gridsnaponopen':1,'objectsnaponopen':1,'statusbarvisible':2,'toolbarvisible':1,'boxanimatetime':500,'enablehscroll':1,'enablevscroll':1,'devicewidth':float(W),'description':desc,'digest':'','tags':'','style':'','boxes':P.boxes,'lines':P.lines,'parameters':params,
     'dependency_cache':[{'name':f,'bootpath':'.','patcherrelativepath':'.','type':t,'implicit':1} for f,t in files],'latency':0,'is_mpe':0,'minimum_live_version':'','minimum_max_version':'','platform_compatibility':0,
     'project':{'version':1,'creationdate':now,'modificationdate':now,'viewrect':[25,106,300,500],'autoorganize':1,'hideprojectwindow':1,'showdependencies':1,'autolocalize':0,'contents':{'patchers':{},'media':{f:{'kind':'imagefile','local':1} for f,t in files if t=='PNG '},'code':{f:{'kind':'javascript','local':1} for f,t in files if t=='TEXT'}},'layout':{},'searchpath':{},'detailsvisible':0,'amxdtype':1633771873,'readonly':0,'devpathtype':0,'devpath':'.','sortmode':0,'viewmode':0},'autosave':0}}
    main=json.dumps(D,indent=1).encode()+b'\n\0'
    fld=lambda t,d:t+struct.pack('>I',8+len(d))+d
    def cstr(s): s=s.encode()+b'\0'; return s+b'\0'*(-len(s)%4)
    I=lambda v:struct.pack('>I',v&0xffffffff); data=b'';ent=b''
    for f,t,flg,c in [(NAME+'.amxd','JSON',0x11,main)]+[(f,t,0,open(os.path.join(OUT if t=='TEXT' else os.path.join(ROOT,'Resources'),f),'rb').read()) for f,t in files]:
        ent+=fld(b'dire',fld(b'type',t.encode())+fld(b'fnam',cstr(f))+fld(b'sz32',I(len(c)))+fld(b'of32',I(16+len(data)))+fld(b'vers',I(0))+fld(b'flag',I(flg))+fld(b'mdat',I(now))); data+=c
    pt=b'mx@c'+struct.pack('>III',16,0,16+len(data))+data+fld(b'dlst',ent)
    open(os.path.join(ROOT,NAME+'.amxd'),'wb').write(b'ampf'+struct.pack('<I',4)+b'aaaa'+b'meta'+struct.pack('<II',4,7)+b'ptch'+struct.pack('<I',len(pt))+pt)
    print(NAME,VERSION,len(P.boxes),'Objekte',len(pt),'Bytes')
# COW-TION
P=Patch(); obj,con,box=P.obj,P.con,P.box; W=G['W']
js=obj('js cowtion_brain.js',1,6,20,300,200,['']*6,saved_object_attributes={'filename':'cowtion_brain.js','parameter_enable':0})
scr=box('jsui',1,1,[20,400,360,85],[0,0,W,169],filename='cowtion_screen.js',parameter_enable=0,ignoreclick=0,border=0,varname='screen'); con(js,0,scr,0)
v=dict(parameter_longname='Pop-up',parameter_shortname='Pop-up',parameter_modmode=0,parameter_initial_enable=1,parameter_type=2,parameter_enum=['OFF','RED','ALL'],parameter_mmax=2,parameter_initial=[1],parameter_invisible=1)
mn=box('live.menu',1,3,[20,60,90,18],None,['','','float'],parameter_enable=1,varname='popup',saved_attribute_attributes={'valueof':v}); a=obj('prepend popup',1,1,20,90); con(mn,0,a,0); con(a,0,js,0); con(js,1,mn,0)
start(P,js); audio(P,js)
r_=obj('r '+BUS,0,1,300,140); con(r_,0,js,0)
df=obj('deferlow',1,1,300,340); con(scr,0,df,0); con(df,0,js,0)
tp=obj('thispatcher',1,2,400,340,None,['','']); con(js,2,tp,0)
F=Patch(); i1=F.box('inlet',0,1,[20,10,25,25],ot=[''],index=1,comment=''); i2=F.box('inlet',0,1,[120,10,25,25],ot=[''],index=2,comment=''); i3=F.box('inlet',0,1,[220,10,25,25],ot=[''],index=3,comment='')
fs=F.box('jsui',1,1,[20,60,330,112],[0,0,330,112],filename='cowtion_screen.js',jsarguments=['float'],parameter_enable=0,ignoreclick=0,border=0); ft=F.obj('thispatcher',1,2,220,40,None,['','']); fo=F.box('outlet',1,0,[20,380,25,25],index=1,comment='')
F.con(i2,0,fs,0); F.con(i3,0,ft,0); F.con(fs,0,fo,0); F.check()
sub={'fileversion':1,'appversion':APP,'classnamespace':'box','rect':[200.0,140.0,330.0,112.0],'bglocked':0,'openinpresentation':1,'default_fontsize':12.0,'default_fontface':0,'default_fontname':'Arial','gridonopen':1,'gridsize':[15.0,15.0],'gridsnaponopen':1,'objectsnaponopen':1,'statusbarvisible':0,'toolbarvisible':0,'enablehscroll':0,'enablevscroll':0,'boxes':F.boxes,'lines':F.lines,'title':'COW-TION'}
fl=obj('p COW-TION',3,1,20,440,80,[''],patcher=sub,saved_object_attributes={'description':'','digest':'','globalpatchername':'','tags':''})
pc=obj('pcontrol',1,1,140,370,None,['']); con(js,3,pc,0); con(pc,0,fl,0); con(js,0,fl,1); con(js,4,fl,2); con(fl,0,df,0)
pic(P,'cowtion_case.png',[0,0,W,169],varname='case'); pic(P,'cowtion_clear.png',G['clearbox'],varname='clear_on',hidden=1)
for i in range(3): pic(P,f'cowtion_key{i}.png',G['keybox'][i],varname=f'key{i}',hidden=1)
pack('CC COW-TION',P,W,[('cowtion_brain.js','TEXT'),('cowtion_screen.js','TEXT'),('cowtion_case.png','PNG '),('cowtion_clear.png','PNG ')]+[(f'cowtion_key{i}.png','PNG ') for i in range(3)],{mn:['Pop-up','Pop-up',0]},'Sees red before you do')
# CALF
C=Patch(); w=G['calfW']; u=C.box('jsui',1,1,[20,300,192,169],[0,0,w,169],filename='cowtion_calf.js',parameter_enable=0,ignoreclick=1,border=0); start(C,u); audio(C,u); s_=C.obj('s '+BUS,1,0,20,500); C.con(u,0,s_,0); pic(C,'cowtion_calf.png',[0,0,w,169],varname='case')
pack('CC COW-TION CALF',C,w,[('cowtion_calf.js','TEXT'),('cowtion_calf.png','PNG ')],{},'Stands behind a device and tells COW-TION when it is too loud')
