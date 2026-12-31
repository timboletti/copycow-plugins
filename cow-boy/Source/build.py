# Baut "build/CC COW-BOY.amxd": python3 Source/build.py (braucht node fuer maps.mjs). Verpackung wie bei MILK-BAR
import json,struct,os,subprocess
HERE=os.path.dirname(os.path.abspath(__file__)); ROOT=os.path.join(HERE,'..'); OUT=os.path.join(ROOT,'build'); os.makedirs(OUT,exist_ok=True)
VERSION=open(os.path.join(ROOT,'VERSION')).read().strip(); NAME='CC COW-BOY'
rd=lambda n:open(os.path.join(HERE,n),encoding='utf8').read()
G=json.loads(rd('layout.json')); W=G['W']; H=169
maps=subprocess.run(['node',os.path.join(HERE,'maps.mjs')],capture_output=True,text=True,check=True).stdout
font=json.dumps(json.loads(rd('vt323_glyphs.json')),separators=(',',':'))
ins={'//@@COMMON':rd('common.js'),'//@@MAPS':'var COWS = '+maps+';','//@@FONT':'var FONT = '+font+';'}
x,y,w,h=G['lcd']; cx,cy,cw,ch=G['ctl']
for k,v in dict(X=x,Y=y,W=w,H=h,CX=cx,CY=cy,CW=cw,LX=G['lock'][0],LY=G['lock'][1]).items(): ins[f'@{k}@']=str(round(v,2))
for n in('brain','screen'):
    s=rd(n+'.js')
    for a,b in ins.items(): s=s.replace(a,b)
    assert '@@' not in s,n
    open(os.path.join(OUT,f'cowboy_{n}.js'),'w',encoding='utf8').write(s)
CTL=['TWISTER','XONE K','LAUNCH XL','LAUNCH XL3','MIDIMIX','X-TOUCH MINI','BEATSTEP','NANOKONTROL2']
APP={"major":8,"minor":6,"revision":5,"architecture":"x64","modernui":1}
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
P=Patch(); obj,msg,con,box=P.obj,P.msg,P.con,P.box; params={}
def menu(name,enum,init,x,y):
    v=dict(parameter_longname=name,parameter_shortname=name,parameter_modmode=0,parameter_initial_enable=1,parameter_type=2,parameter_enum=enum,parameter_mmax=len(enum)-1,parameter_initial=[init],parameter_invisible=1)
    i=box('live.menu',1,3,[x,y,90,18],None,['','','float'],parameter_enable=1,varname=name,saved_attribute_attributes={'valueof':v}); params[i]=[name,name,0]; return i
js=obj('js cowboy_brain.js',1,7,20,300,200,['']*7,saved_object_attributes={'filename':'cowboy_brain.js','parameter_enable':0})
scr=box('jsui',1,1,[20,400,360,85],[0,0,W,H],filename='cowboy_screen.js',parameter_enable=0,ignoreclick=0,border=0,varname='screen')
con(js,0,scr,0); con(scr,0,js,0)
# stored with the set
own={'controller':menu('Controller',CTL,0,20,60),'surface':menu('Port',['AUTO']+[str(i) for i in range(1,7)],0,130,60),'lock':menu('Lock',['OFF','ON'],0,240,60),'showing':menu('Show',['OFF','ON'],1,1100,60),'turnch':menu('Turn channel',['AUTO']+[str(i) for i in range(1,17)],0,880,60),'pressch':menu('Press channel',['AUTO']+[str(i) for i in range(1,17)],0,990,60)}
back=obj('route '+' '.join(own),len(own)+1,len(own)+1,20,340,200); con(js,1,back,0)
for j,(k,i) in enumerate(own.items()):
    a=obj('prepend '+('setlock' if k=='lock' else k),1,1,20+110*j,90); con(i,0,a,0); con(a,0,js,0); con(back,j,i,0)
pt=obj('pattr ownmap',1,3,380,60,100,['','',''],saved_object_attributes={'parameter_enable':1,'parameter_mappable':0},saved_attribute_attributes={'valueof':dict(parameter_longname='Own map',parameter_shortname='Own map',parameter_type=3,parameter_invisible=1,parameter_modmode=0)},varname='ownmap')
params[pt]=['Own map','Own map',0]; a=obj('prepend memory',1,1,380,90); con(pt,0,a,0); con(a,0,js,0); con(js,5,pt,0)
# Live
td=obj('live.thisdevice',1,3,20,140,None,['bang','int','int']); dl=obj('deferlow',1,1,20,165); im=msg('init',20,190); con(td,0,dl,0); con(dl,0,im,0); con(im,0,js,0)
for path,m,x_ in(('live_set view selected_track view selected_device','device',160),('live_set view selected_parameter','selected',520)):
    p=obj('live.path '+path,1,3,x_,140); d=obj('deferlow',1,1,x_,165); q=obj('prepend '+m,1,1,x_,190); con(p,1,d,0); con(d,0,q,0); con(q,0,js,0)
df=obj('deferlow',1,1,300,340); con(js,6,df,0); con(df,0,js,0)
tp=obj('thispatcher',1,2,400,340,None,['','']); con(js,2,tp,0)
# MIDI of the track passes through untouched
mi=obj('midiin',1,1,700,20,None,['int']); mo=obj('midiout',1,0,700,50); con(mi,0,mo,0)
# floating window
F=Patch(); i1=F.box('inlet',0,1,[20,10,25,25],ot=[''],index=1,comment=''); i2=F.box('inlet',0,1,[120,10,25,25],ot=[''],index=2,comment=''); i3=F.box('inlet',0,1,[220,10,25,25],ot=[''],index=3,comment='')
fs=F.box('jsui',1,1,[20,60,420,300],[0,0,420,300],filename='cowboy_screen.js',jsarguments=['float'],parameter_enable=0,ignoreclick=0,border=0); ft=F.obj('thispatcher',1,2,220,40,None,['','']); fo=F.box('outlet',1,0,[20,380,25,25],index=1,comment='')
F.con(i2,0,fs,0); F.con(i3,0,ft,0); F.con(fs,0,fo,0); F.check()
sub={'fileversion':1,'appversion':APP,'classnamespace':'box','rect':[200.0,200.0,420.0,300.0],'bglocked':0,'openinpresentation':1,'default_fontsize':12.0,'default_fontface':0,'default_fontname':'Arial','gridonopen':1,'gridsize':[15.0,15.0],'gridsnaponopen':1,'objectsnaponopen':1,'statusbarvisible':0,'toolbarvisible':0,'enablehscroll':0,'enablevscroll':0,'boxes':F.boxes,'lines':F.lines,'title':'COW-BOY'}
fl=obj('p COW-BOY',3,1,20,440,80,[''],patcher=sub,saved_object_attributes={'description':'','digest':'','globalpatchername':'','tags':''})
pc=obj('pcontrol',1,1,140,370,None,['']); con(js,3,pc,0); con(pc,0,fl,0); con(js,0,fl,1); con(js,4,fl,2); con(fl,0,js,0)
# pictures
box('fpic',1,1,[420,400,360,85],[0,0,W,H],['jit_matrix'],pic='cowboy_case.png',autofit=1,forceaspect=0,background=1,ignoreclick=1,varname='case')
box('fpic',1,1,[800,400,60,60],G['lockbox'],['jit_matrix'],pic='cowboy_lock.png',autofit=1,forceaspect=0,background=1,ignoreclick=1,varname='lock_on',hidden=1)
P.check()
order={'jsui':0,'fpic':2}; P.boxes.sort(key=lambda b:order.get(b['box']['maxclass'],1)+(0.5 if b['box'].get('varname')=='case' else 0))
params['parameterbanks']={'0':{'index':0,'name':'','parameters':['-']*8,'buttons':['-']*8}}; params['inherited_shortname']=1
files=[('cowboy_brain.js','TEXT'),('cowboy_screen.js','TEXT'),('cowboy_case.png','PNG '),('cowboy_lock.png','PNG ')]
now=1798675200+2082844800
D={'patcher':{'fileversion':1,'appversion':APP,'classnamespace':'box','rect':[60,100,1100,620],'openrect':[0.0,0.0,float(W),169.0],'bglocked':0,'openinpresentation':1,'default_fontsize':10.0,'default_fontface':0,'default_fontname':'Arial Bold','gridonopen':1,'gridsize':[8,8],'gridsnaponopen':1,'objectsnaponopen':1,'statusbarvisible':2,'toolbarvisible':1,'boxanimatetime':500,'enablehscroll':1,'enablevscroll':1,'devicewidth':float(W),'description':'Rounds up every knob','digest':'','tags':'','style':'','boxes':P.boxes,'lines':P.lines,'parameters':params,
 'dependency_cache':[{'name':f,'bootpath':'.','patcherrelativepath':'.','type':t,'implicit':1} for f,t in files],'latency':0,'is_mpe':0,'minimum_live_version':'','minimum_max_version':'','platform_compatibility':0,
 'project':{'version':1,'creationdate':now,'modificationdate':now,'viewrect':[25,106,300,500],'autoorganize':1,'hideprojectwindow':1,'showdependencies':1,'autolocalize':0,'contents':{'patchers':{},'media':{f:{'kind':'imagefile','local':1} for f,t in files if t=='PNG '},'code':{f:{'kind':'javascript','local':1} for f,t in files if t=='TEXT'}},'layout':{},'searchpath':{},'detailsvisible':0,'amxdtype':1835887981,'readonly':0,'devpathtype':0,'devpath':'.','sortmode':0,'viewmode':0},'autosave':0}}
main=json.dumps(D,indent=1).encode()+b'\n\0'
def fld(t,d): return t+struct.pack('>I',8+len(d))+d
def cstr(s): s=s.encode()+b'\0'; return s+b'\0'*(-len(s)%4)
I=lambda v:struct.pack('>I',v&0xffffffff); data=b'';ent=b''
for f,t,flg,c in [(NAME+'.amxd','JSON',0x11,main)]+[(f,t,0,open(os.path.join(OUT if t=='TEXT' else os.path.join(ROOT,'Resources'),f),'rb').read()) for f,t in files]:
    ent+=fld(b'dire',fld(b'type',t.encode())+fld(b'fnam',cstr(f))+fld(b'sz32',I(len(c)))+fld(b'of32',I(16+len(data)))+fld(b'vers',I(0))+fld(b'flag',I(flg))+fld(b'mdat',I(now))); data+=c
pt_=b'mx@c'+struct.pack('>III',16,0,16+len(data))+data+fld(b'dlst',ent)
open(os.path.join(OUT,NAME+'.amxd'),'wb').write(b'ampf'+struct.pack('<I',4)+b'mmmm'+b'meta'+struct.pack('<II',4,7)+b'ptch'+struct.pack('<I',len(pt_))+pt_)
print(NAME,VERSION,len(P.boxes),'Objekte',len(pt_),'Bytes',W,'breit')
