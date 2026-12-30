# Aufruf: python3 render_device.py layout.json a|b ausgabe.png 100 48 [holz|fell]   (a = aus, b = an/gedrueckt)
# Braucht: pip install bpy
# Gehaeuse: "paint" = Lack, "wood" = Holz (Name aus WOODS). Holz bzw. Kuhfell ("fur", Name aus FUR) wird gerendert, wenn hinten "holz" bzw. "fell" steht.
# "minis": [x, y, Radius, Z] = kleine Taster auf dem Gehaeuse. Z: 0 = schwarz, 1 = rot, "metall"/"holz"/"fell" = rot nur in diesem Look
# "patches": [[x, y, Breite, Hoehe], ...] = Lederstuecke mit Naht, nur bei "fell"
# "badge": [x, y, Breite, Hoehe] = Metallplakette ohne Schrauben oben rechts
import bpy, math, json, sys, random
from mathutils import Matrix
cfg=json.load(open(sys.argv[1])); state=sys.argv[2]; out=sys.argv[3]; pct=int(sys.argv[4]); spp=int(sys.argv[5])
LOOK=sys.argv[6] if len(sys.argv)>6 else 'metall'
if LOOK!='holz': cfg.pop('wood',None)
bpy.ops.wm.read_factory_settings(use_empty=True)
S=bpy.context.scene; W,H=cfg['w'],cfg['h']; ON=state=='b'
X=lambda x:(x-W/2)/100; Y=lambda y:(H/2-y)/100
def mat(name,build):
    m=bpy.data.materials.new(name); m.use_nodes=True; nt=m.node_tree; p=next(n for n in nt.nodes if n.type=='BSDF_PRINCIPLED'); build(nt,p); return m
def sv(p,**k):
    for a,b in k.items(): p.inputs[a.replace('_',' ')].default_value=b
def N(nt,t,**k):
    n=nt.nodes.new(t)
    for a,b in k.items():
        if a in n.inputs: n.inputs[a].default_value=b
        else: setattr(n,a,b)
    return n
def noise(nt,scale,mapscale=(1,1,1),rot=0,detail=4,coord='Object'):
    c=N(nt,'ShaderNodeTexCoord'); m=N(nt,'ShaderNodeMapping'); m.inputs['Scale'].default_value=mapscale; m.inputs['Rotation'].default_value=(0,0,rot)
    n=N(nt,'ShaderNodeTexNoise'); n.inputs['Scale'].default_value=scale; n.inputs['Detail'].default_value=detail
    nt.links.new(c.outputs[coord],m.inputs[0]); nt.links.new(m.outputs[0],n.inputs['Vector']); return n.outputs[0]
def rng(nt,s,a,b,c,d):
    r=N(nt,'ShaderNodeMapRange'); nt.links.new(s,r.inputs[0])
    for i,v in enumerate((a,b,c,d)): r.inputs[i+1].default_value=v
    return r.outputs[0]
def mth(nt,op,a,b):
    m=N(nt,'ShaderNodeMath',operation=op)
    for i,v in enumerate((a,b)):
        if isinstance(v,(int,float)): m.inputs[i].default_value=v
        else: nt.links.new(v,m.inputs[i])
    return m.outputs[0]
def mixc(nt,f,a,b):
    m=N(nt,'ShaderNodeMix',data_type='RGBA'); nt.links.new(f,m.inputs[0])
    for i,v in ((6,a),(7,b)):
        if isinstance(v,tuple): m.inputs[i].default_value=v
        else: nt.links.new(v,m.inputs[i])
    return m.outputs[2]
def bump(nt,h,p,s,d,prev=None):
    b=N(nt,'ShaderNodeBump'); b.inputs['Strength'].default_value=s; b.inputs['Distance'].default_value=d; nt.links.new(h,b.inputs['Height'])
    if prev: nt.links.new(prev,b.inputs['Normal'])
    nt.links.new(b.outputs[0],p.inputs['Normal']); return b.outputs[0]
def paint(nt,p):
    L=nt.links.new; col=tuple(cfg.get('paint',[.5,.5,.5]))+(1,)
    at=N(nt,'ShaderNodeAttribute',attribute_name='edge')
    n1=noise(nt,3.2,detail=9); n2=noise(nt,14,detail=6)
    e=mth(nt,'MULTIPLY',at.outputs['Fac'],.70)
    w=mth(nt,'ADD',mth(nt,'MULTIPLY',e,.62),mth(nt,'ADD',mth(nt,'MULTIPLY',n1,.5),mth(nt,'MULTIPLY',n2,.22)))
    chip=rng(nt,w,.835,.85,0,1)
    s1=rng(nt,noise(nt,5,(.5,42,1),.55,2),.735,.76,0,1); s2=rng(nt,noise(nt,5,(.4,50,1),-1.05,2),.75,.775,0,1)
    area=rng(nt,noise(nt,.9,detail=1),.45,.62,0,1)
    scr=mth(nt,'MULTIPLY',mth(nt,'MAXIMUM',s1,s2),area)
    shade=mixc(nt,rng(nt,noise(nt,1.1,detail=5),.35,.7,0,1),col,tuple(c*.8 for c in col[:3])+(1,))
    c1=mixc(nt,mth(nt,'MULTIPLY',scr,.55),shade,(.75,.75,.72,1))
    L(mixc(nt,chip,c1,(.62,.61,.59,1)),p.inputs['Base Color'])
    L(rng(nt,chip,0,1,cfg.get('metal',.55),1),p.inputs['Metallic'])
    sm=rng(nt,noise(nt,2.3,detail=8),.3,.72,.24,.36); L(sm,p.inputs['Roughness'])
    L(rng(nt,chip,0,1,.7,0),p.inputs['Coat Weight']); sv(p,Coat_Roughness=.12)
    f=N(nt,'ShaderNodeTexVoronoi'); f.inputs['Scale'].default_value=70; c=N(nt,'ShaderNodeTexCoord'); L(c.outputs['Object'],f.inputs['Vector'])
    g=N(nt,'ShaderNodeSeparateColor'); L(f.outputs['Color'],g.inputs[0])
    b=bump(nt,g.outputs[0],p,.10,.01); bump(nt,mth(nt,'SUBTRACT',1,mth(nt,'MAXIMUM',chip,mth(nt,'MULTIPLY',scr,.4))),p,.8,.018,b)
# hell, dunkel, Poren (linear), Ringdichte, Porenstaerke, Rauheit
WOODS={'nussbaum':((.225,.095,.036),(.052,.017,.006),(.012,.005,.002),1.0,.75,.36),
 'eiche':((.50,.275,.10),(.30,.135,.040),(.10,.040,.012),1.15,.95,.42),
 'raeuchereiche':((.085,.052,.034),(.026,.015,.010),(.006,.004,.003),1.2,.9,.40),
 'mahagoni':((.30,.070,.026),(.115,.020,.008),(.030,.006,.003),.8,.55,.32),
 'kirsche':((.47,.185,.066),(.27,.080,.024),(.12,.032,.010),.85,.35,.34),
 'teak':((.33,.160,.046),(.120,.046,.011),(.030,.012,.004),1.5,.7,.42),
 'ahorn':((.70,.475,.255),(.52,.300,.130),(.30,.150,.060),.7,.28,.34),
 'palisander':((.150,.042,.022),(.018,.006,.005),(.006,.003,.002),1.7,.6,.30)}
def wood(nt,p):
    L=nt.links.new; hi,lo,po,dens,ps,ro=WOODS[cfg['wood']]; sd=cfg.get('woodseed',0)*3.7
    c=N(nt,'ShaderNodeTexCoord'); m=N(nt,'ShaderNodeMapping'); m.inputs['Location'].default_value=(sd,sd*.61,sd*.3); L(c.outputs['Object'],m.inputs[0])
    def ns(sc,ms,det=4,ro_=.5,vec=None):
        a=N(nt,'ShaderNodeMapping'); a.inputs['Scale'].default_value=ms; L(vec or m.outputs[0],a.inputs[0])
        n=N(nt,'ShaderNodeTexNoise'); n.inputs['Scale'].default_value=sc; n.inputs['Detail'].default_value=det; n.inputs['Roughness'].default_value=ro_; L(a.outputs[0],n.inputs['Vector']); return n.outputs[0]
    # Fladerung: Hoehenlinien eines langgezogenen Feldes
    fld=mth(nt,'ADD',ns(1,(.10,.42,1),2,.4),mth(nt,'MULTIPLY',ns(1,(.5,3.2,1),4,.55),.10))
    t=mth(nt,'MULTIPLY',fld,26*dens); fr=mth(nt,'FRACT',t,0)
    ring=mth(nt,'MULTIPLY',rng(nt,fr,0,.80,0,1),rng(nt,fr,.86,1,1,0))   # langsam dunkler, dann harte Kante
    fib=ns(5,(.22,26,1),6,.65); broad=ns(1,(.16,1.1,1),3,.5)
    f=mth(nt,'ADD',mth(nt,'MULTIPLY',ring,.50),mth(nt,'ADD',mth(nt,'MULTIPLY',rng(nt,fib,.32,.68,0,1),.30),mth(nt,'MULTIPLY',rng(nt,broad,.3,.7,0,1),.30)))
    base=mixc(nt,rng(nt,f,.12,.98,0,1),hi+(1,),lo+(1,))
    pore=mth(nt,'MULTIPLY',rng(nt,ns(9,(.30,17,1),3,.6),.60,.70,0,1),rng(nt,fr,.25,.85,.35,1))
    pore=mth(nt,'MULTIPLY',pore,ps)
    at=N(nt,'ShaderNodeAttribute',attribute_name='edge')
    wear=rng(nt,mth(nt,'ADD',mth(nt,'MULTIPLY',at.outputs['Fac'],.42),mth(nt,'MULTIPLY',noise(nt,2.6,detail=7),.6)),.62,.86,0,.55)
    col=mixc(nt,pore,base,po+(1,))
    L(mixc(nt,wear,col,tuple(min(1,v*1.45) for v in hi)+(1,)),p.inputs['Base Color'])
    L(rng(nt,noise(nt,2.1,detail=7),.3,.7,ro-.05,ro+.09),p.inputs['Roughness'])
    sv(p,Coat_Weight=.22,Coat_Roughness=.28,Specular_IOR_Level=.4)
    b=bump(nt,fib,p,.10,.010); dents=ns(1.3,(1,1.6,1),2,.3)
    b=bump(nt,mth(nt,'SUBTRACT',1,pore),p,.42,.012,b); bump(nt,dents,p,.10,.05,b)
# Fell, Grundfarbe und Flecken (linear)
FUR={'schwarzbunt':((1.0,.95,.86),(.012,.010,.009)),'rotbunt':((1.0,.93,.82),(.185,.036,.012)),'fleckvieh':((1.0,.93,.80),(.43,.17,.045)),
 'blauschimmel':((.95,.95,.92),(.075,.092,.118)),'hereford':((.20,.040,.014),(1.0,.92,.80)),'galloway':((.020,.016,.014),(1.0,.95,.86)),
 'charolais':((1.0,.90,.70),(.52,.31,.14)),'braunvieh':((.95,.86,.72),(.055,.026,.014))}
def fell(nt,p):
    L=nt.links.new; hi,lo=FUR[cfg.get('fur','schwarzbunt')]; sd=cfg.get('furseed',0)*2.3
    c=N(nt,'ShaderNodeTexCoord'); m=N(nt,'ShaderNodeMapping'); m.inputs['Location'].default_value=(sd,sd*.7,0); L(c.outputs['Object'],m.inputs[0])
    def ns(sc,ms,det,ro=.5,rot=0,co=None):
        a=N(nt,'ShaderNodeMapping'); a.inputs['Scale'].default_value=ms; a.inputs['Rotation'].default_value=(0,0,rot); L(co or m.outputs[0],a.inputs[0])
        n=N(nt,'ShaderNodeTexNoise'); n.inputs['Scale'].default_value=sc; n.inputs['Detail'].default_value=det; n.inputs['Roughness'].default_value=ro; L(a.outputs[0],n.inputs['Vector']); return n.outputs[0]
    big=ns(.62,(1,1.25,1),1.5,.4); flow=ns(.5,(1,1,1),1)
    # Haarstrich: feine Straehnen, leicht verwirbelt
    vm=N(nt,'ShaderNodeCombineXYZ'); sx=N(nt,'ShaderNodeSeparateXYZ'); L(m.outputs[0],sx.inputs[0])
    L(sx.outputs[0],vm.inputs[0]); L(mth(nt,'ADD',sx.outputs[1],mth(nt,'MULTIPLY',flow,1.5)),vm.inputs[1])
    h1=ns(7,(.55,9,1),4,.65,.10,vm.outputs[0]); h2=ns(16,(.5,7,1),3,.6,-.12,vm.outputs[0]); h=mth(nt,'ADD',mth(nt,'MULTIPLY',h1,.6),mth(nt,'MULTIPLY',h2,.4))
    f=mth(nt,'ADD',big,mth(nt,'MULTIPLY',mth(nt,'SUBTRACT',h,.5),.16))
    o=N(nt,'ShaderNodeSeparateXYZ'); L(c.outputs['Object'],o.inputs[0])
    for x,y,w,hh in cfg.get('hell',[]):  # Ruhezonen hinter Schrift ohne Flecken
        dx=mth(nt,'SUBTRACT',mth(nt,'ABSOLUTE',mth(nt,'SUBTRACT',o.outputs[0],X(x+w/2)),0),w/200); dy=mth(nt,'SUBTRACT',mth(nt,'ABSOLUTE',mth(nt,'SUBTRACT',o.outputs[1],Y(y+hh/2)),0),hh/200)
        f=mth(nt,'SUBTRACT',f,rng(nt,mth(nt,'MAXIMUM',dx,dy),0,.45,.5,0))
    pt=rng(nt,f,.488,.512,0,1)
    hl=rng(nt,h,.3,.7,.62,1.12)
    a=mixc(nt,rng(nt,h,.32,.68,0,1),*[tuple(v*q for v in hi)+(1,) for q in ((.62,1) if max(hi)>.3 else (.75,1.6) if max(hi)>.05 else (1,3.2))]); b=mixc(nt,rng(nt,h,.32,.68,0,1),*[tuple(v*q for v in lo)+(1,) for q in ((.62,1) if max(lo)>.3 else (.75,1.9) if max(lo)>.05 else (1,4.5))])
    L(mixc(nt,pt,a,b),p.inputs['Base Color']); sv(p,Roughness=.62,Specular_IOR_Level=.3,Sheen_Weight=.25,Sheen_Roughness=.4)
    b1=bump(nt,h,p,.75,.035); bump(nt,ns(1.6,(1,1.4,1),2),p,.25,.10,b1)
def leder(nt,p,hell=1):
    L=nt.links.new; at=N(nt,'ShaderNodeAttribute',attribute_name='edge'); hi=[v*hell for v in cfg.get('leder',[.40,.165,.052])]
    n=noise(nt,1.5,(1,1.3,1),0,7); f=noise(nt,9,detail=5)
    c1=mixc(nt,rng(nt,mth(nt,'ADD',mth(nt,'MULTIPLY',n,.7),mth(nt,'MULTIPLY',f,.3)),.34,.66,0,1),tuple(v*.66 for v in hi)+(1,),tuple(min(1,v*1.12) for v in hi)+(1,))
    L(mixc(nt,mth(nt,'MULTIPLY',at.outputs['Fac'],.8),c1,(.11,.040,.014,1)),p.inputs['Base Color'])
    L(rng(nt,n,.3,.7,.55,.72),p.inputs['Roughness']); sv(p,Specular_IOR_Level=.4)
    c=N(nt,'ShaderNodeTexCoord'); v=N(nt,'ShaderNodeTexVoronoi',feature='DISTANCE_TO_EDGE'); v.inputs['Scale'].default_value=17; L(c.outputs['Object'],v.inputs['Vector'])
    b=bump(nt,rng(nt,v.outputs[0],0,.12,0,1),p,.32,.010); bump(nt,noise(nt,3,detail=6),p,.22,.03,b)
def brushed(nt,p):
    h=noise(nt,4,(.35,60,1),0,6); sv(p,Metallic=1.0,Anisotropic=.7)
    nt.links.new(mixc(nt,rng(nt,h,.3,.7,0,1),(.60,.60,.59,1),(.86,.85,.83,1)),p.inputs['Base Color'])
    nt.links.new(rng(nt,noise(nt,1.7,detail=8),.3,.7,.27,.46),p.inputs['Roughness']); bump(nt,h,p,.18,.01)
def spun(col,r):
    def f(nt,p):
        t=N(nt,'ShaderNodeTangent',direction_type='RADIAL',axis='Z'); nt.links.new(t.outputs[0],p.inputs['Tangent']); sv(p,Base_Color=col,Metallic=1.0,Roughness=r,Anisotropic=.93)
    return f
P=lambda **k:(lambda nt,p:sv(p,**k))
red=(.62,.006,.008,1)
def glow(s): return P(Base_Color=(.8,.02,.012,1),Roughness=.12,Coat_Weight=1.0,Emission_Color=(1,.012,.006,1),Emission_Strength=s)
M={'paint':mat('paint',fell if LOOK=='fell' else wood if cfg.get('wood') else paint),'alu':mat('alu',brushed),'leder':mat('leder',leder),'leder2':mat('leder2',lambda nt,p:leder(nt,p,1.9)),'garn':mat('garn',P(Base_Color=(.86,.74,.52,1),Roughness=.75)),'plak':mat('plak',lambda nt,p:(brushed(nt,p),sv(p,Anisotropic=0.0))),'spun':mat('spun',spun((.15,.15,.165,1),.17)),'silver':mat('silver',spun((.82,.81,.79,1),.2)),
 'black':mat('black',P(Base_Color=(.018,.018,.02,1),Metallic=.3,Roughness=.38)),'chrome':mat('chrome',P(Base_Color=(.86,.86,.87,1),Metallic=1.0,Roughness=.09)),
 'steel':mat('steel',P(Base_Color=(.5,.5,.5,1),Metallic=1.0,Roughness=.28)),'dark':mat('dark',P(Base_Color=(.004,.004,.004,1),Roughness=.7)),
 'glass':mat('glass',P(Base_Color=(.003,.003,.006,1),Roughness=.1,Specular_IOR_Level=.18)),
 'red':mat('red',P(Base_Color=red,Roughness=.14,Coat_Weight=1.0)),'redon':mat('redon',glow(.22)),
 'led':mat('led',P(Base_Color=(.16,.004,.004,1),Roughness=.12,Coat_Weight=1.0)),'ledon':mat('ledon',glow(.42)),
 'line':mat('line',P(Base_Color=(.9,.86,.74,1),Roughness=.5))}
def mesh(name,v,f,m,loc=(0,0,0),attr=None,ang=32):
    me=bpy.data.meshes.new(name); me.from_pydata(v,[],f); me.validate(); me.update(calc_edges=True)
    for q in me.polygons: q.use_smooth=True
    me.set_sharp_from_angle(angle=math.radians(ang)); me.materials.append(M[m])
    if attr: a=me.attributes.new('edge','FLOAT','POINT'); a.data.foreach_set('value',attr)
    o=bpy.data.objects.new(name,me); o.location=loc; S.collection.objects.link(o); return o
def strips(rings,n,cap=True,capin=None):
    f=[]
    for k in range(len(rings)-1):
        a,b=k*n,(k+1)*n
        for i in range(n): j=(i+1)%n; f.append((a+i,a+j,b+j,b+i))
    if cap: a=(len(rings)-1)*n; f.append(tuple(range(a,a+n)))
    return f
def rr(x0,y0,x1,y1,r,ins,seg=10):
    x0,y0,x1,y1=x0+ins,y0+ins,x1-ins,y1-ins; r=max(.004,r-ins); o=[]
    for cx,cy,a0 in ((x1-r,y1-r,0),(x0+r,y1-r,90),(x0+r,y0+r,180),(x1-r,y0+r,270)):
        for i in range(seg+1): a=math.radians(a0+90*i/seg); o.append((cx+r*math.cos(a),cy+r*math.sin(a)))
    return o
def rect(x,y,w,h,r,prof,m,cap=True,edge=None):
    x0,x1,y0,y1=X(x),X(x+w),Y(y+h),Y(y); v=[];rings=[];at=[]
    for k,(ins,z) in enumerate(prof):
        L=rr(x0,y0,x1,y1,r/100,ins); v+=[(a,b,z) for a,b in L]; rings.append(1); at+=[(edge[k] if edge else 0)]*len(L)
    return mesh('r',v,strips(rings,44,cap),m,attr=at)
arc=lambda i0,z0,b,n=5:[(i0+b*(1-math.cos(math.pi/2*i/n)),z0+b*math.sin(math.pi/2*i/n)) for i in range(n+1)]
def lathe(x,y,prof,m,n=96,z=0,knurl=None,ang=32):
    v=[]
    for r,h in prof:
        for i in range(n):
            a=2*math.pi*i/n; q=r
            if knurl and knurl[0]<=h<=knurl[1]: q=r*(1-knurl[3]*(abs(((i/n*knurl[2])%1)-.5)*2)**2)
            v.append((q*math.cos(a),q*math.sin(a),h))
    return mesh('l',v,strips(prof,n,prof[-1][0]<.02),m,(X(x),Y(y),z),ang=ang)
T=.12 # Hoehe der Frontplatte
# Gehaeuse
pr=arc(0,-.2,.0,1)[:1]+arc(.0,-.0,.10,7); ed=[1.0]+[1.0]*len(pr[1:])
pr+=[(.16,.10),(.26,.10),(.5,.10)]; ed+=[.72,.36,0]
if cfg.get('wood') or LOOK=='fell': # Holz: weicher gerundete Kante
    pr=[(0,-.2)]+arc(0,-.05,.15,9)+[(.24,.10),(.5,.10)]; ed=[1.0]*11+[.3,0]
if ('paint' in cfg or cfg.get('wood') or LOOK=='fell') and cfg.get('r') is not None: rect(0,0,W,H,cfg['r'],pr,'paint',edge=ed)
z0=.10
for s in cfg.get('screens') or ([cfg['screen']] if cfg.get('screen') else []):
  rect(s[0]-16,s[1]-16,s[2]+32,s[3]+32,14,[(0,z0-.01)]+arc(0,z0+.07,.05)+[(.115,z0+.12)]+[(.15,z0+.085),(.17,z0-.02)],'black',cap=False)
  rect(s[0]-2,s[1]-2,s[2]+4,s[3]+4,4,[(0,z0+.004),(.001,z0+.005)],'glass')
pl=cfg.get('plate')
for pl in ([pl] if pl else [])+cfg.get("plates",[]): rect(pl[0],pl[1],pl[2],pl[3],7,[(0,z0-.01)]+arc(0,z0+.02,.022),"alu")
for s in cfg.get('lcds',[]): # kleines Display auf einer Platte
  rect(s[0]-7,s[1]-7,s[2]+14,s[3]+14,7,[(0,z0+.02)]+arc(0,z0+.055,.03)+[(.052,z0+.085),(.066,z0+.07),(.075,z0+.03)],'black',cap=False)
  rect(s[0]-2,s[1]-2,s[2]+4,s[3]+4,2,[(0,z0+.046),(.001,z0+.047)],'glass')
bd=cfg.get('badge')
if bd: rect(bd[0],bd[1],bd[2],bd[3],9,[(0,z0-.01)]+arc(0,z0+.03,.03)+[(.052,z0+.060),(.066,z0+.046),(.08,z0+.046)],'plak')
zp=z0+.042
random.seed(5)
def screw(x,y,z,r=.105):
    k=r/.105; o=lathe(x,y,[(.125*k,0),(.125*k,.012),(.105*k,.014),(.104*k,.04),(.085*k,.062),(.05*k,.072),(.02*k,.074)],'steel',48,z)
    a=random.random()*3
    for t in (0,math.pi/2):
        c=bpy.data.objects.new('c',None); w,l=.013*k,.062*k
        q=mesh('x',[(sx*l,sy*w,h) for h in (.0,.0755) for sx,sy in ((-1,-1),(1,-1),(1,1),(-1,1))],[(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)],'dark',(X(x),Y(y),z)); q.rotation_euler=(0,0,a+t)
for x,y,on in cfg.get('screws',[]): screw(x,y,zp if on else z0,cfg.get('sr',.105))
for x,y,r in cfg.get('knobs',[]):
    k=r/46
    R=lambda L:[(a*k,b*k) for a,b in L]
    lathe(x,y,R([(.47,.0),(.47,.03),(.46,.045),(.43,.05)]),'black',96,zp)
    lathe(x,y,R([(.425,.05),(.425,.08),(.418,.09),(.40,.36),(.392,.39),(.385,.40)]),'black',720,zp,knurl=(.085*k,.365*k,60,.045),ang=60)
    lathe(x,y,R([(.386,.398),(.383,.408),(.345,.432),(.338,.433)]),'chrome',128,zp)
    lathe(x,y,R([(.339,.431),(.335,.428),(.32,.420),(.22,.412),(.1,.408),(.004,.407)]),'spun',128,zp,ang=80)
for x,y,r,*q in cfg.get('buttons',[]):
    ON=q[0] if q else state=='b'
    k=r/40; R=lambda L:[(a*k,b*k) for a,b in L]; d=-.05*k if ON else 0
    lathe(x,y,R([(.45,0),(.45,.025),(.44,.035),(.40,.035)]),'steel',96,zp)
    lathe(x,y,R([(.40,.03),(.40,.10),(.385,.125),(.36,.135),(.335,.125),(.325,.10),(.322,.0)]),'chrome',128,zp)
    lathe(x,y,[(a,b+(d if b>.05 else 0)) for a,b in R([(.312,0),(.312,.14),(.305,.172),(.285,.198),(.24,.222),(.17,.240),(.09,.250),(.004,.253)])],'redon' if ON else 'red',128,zp,ang=80)
zl=z0
if LOOK=='fell' and cfg.get('patches'):   # Lederflicken mit Naht
    zl=z0+.034
    def bean(v,f,x,y,a,l,w,z):
        n0=len(v); nu,nv=10,6
        for j in range(nv+1):
            t=math.pi*j/nv
            for i in range(nu):
                q=2*math.pi*i/nu; px,py,pz=l*math.cos(t),w*math.sin(t)*math.cos(q),w*.8*math.sin(t)*math.sin(q); v.append((x+px*math.cos(a)-py*math.sin(a),y+px*math.sin(a)+py*math.cos(a),z+pz))
        for j in range(nv):
            for i in range(nu): k=(i+1)%nu; f.append((n0+j*nu+i,n0+j*nu+k,n0+(j+1)*nu+k,n0+(j+1)*nu+i))
    for x,y,w,h in cfg['patches']:
        rad=9 if h>50 else 7; rect(x,y,w,h,rad,[(0,z0-.03),(0,z0+.012),(.004,z0+.024),(.014,z0+.033),(.03,zl),(.05,zl),(.065,zl-.004),(.09,zl)],'leder' if y<200 and x<300 else 'leder2',edge=[1,1,.9,.55,.2,.12,.3,0])
        ins=5.5 if h>50 else 4.6; pts=rr(X(x),Y(y+h),X(x+w),Y(y),rad/100,ins/100); pts.append(pts[0])
        d=[0]
        for (a,b),(c,e) in zip(pts,pts[1:]): d.append(d[-1]+math.hypot(c-a,e-b))
        n=int(d[-1]/(.098 if h>50 else .078)); v=[];f=[];j=0
        for i in range(n):
            t=(i+.5)*d[-1]/n
            while d[j+1]<t: j+=1
            (a,b),(c,e)=pts[j],pts[j+1]; q=(t-d[j])/(d[j+1]-d[j]); bean(v,f,a+(c-a)*q,b+(e-b)*q,math.atan2(e-b,c-a)+.12,.033 if h>50 else .026,.0095 if h>50 else .008,zl)
        mesh('garn',v,f,'garn')
for x,y,r,on in cfg.get('minis',[]):   # kleine schwarze Taster auf dem Gehaeuse, gewaehlter leuchtet rot
    on=on==1 or on==LOOK
    k=r/40; R=lambda L:[(a*k,b*k) for a,b in L]; d=-.05*k if on else 0
    lathe(x,y,R([(.46,0),(.46,.05),(.44,.075),(.40,.08),(.375,.06),(.37,0)]),'chrome',96,zl)
    lathe(x,y,[(a,b+(d if b>.05*k else 0)) for a,b in R([(.355,0),(.355,.15),(.345,.19),(.31,.215),(.2,.235),(.004,.24)])],'redon' if on else 'black',96,zl,ang=80)
for x,y,r,*q in cfg.get('leds',[]):
    ON=q[0] if q else state=='b'
    k=r/10; R=lambda L:[(a*k,b*k) for a,b in L]
    lathe(x,y,R([(.135,0),(.135,.03),(.125,.045),(.108,.045),(.10,.02)]),'chrome',64,z0 if cfg.get('ledz') else zp)
    lathe(x,y,R([(.098,0),(.098,.05),(.088,.09),(.066,.12),(.035,.136),(.003,.141)]),'ledon' if ON else 'led',64,z0 if cfg.get('ledz') else zp,ang=80)
NOSES=[]
for nx,ny,nr in cfg.get('noses',[cfg['nose']] if cfg.get('nose') else []):   # Drehschalter mit Nase, jeder Winkel wird einzeln gerendert
    k=nr/50; R=lambda L:[(a*k,b*k) for a,b in L]
    lathe(nx,ny,R([(.53,0),(.53,.03),(.52,.045),(.49,.05)]),'steel',128,zp)
    lathe(nx,ny,R([(.485,.045),(.485,.085),(.475,.10),(.44,.112),(.30,.115),(.004,.115)]),'black',128,zp)
    n=160; pts=[]
    for i in range(n):
        t=2*math.pi*i/n; c,s_=math.cos(t),math.sin(t)     # y zeigt zur Nase
        if c>0: y=.60*c; w=.235*(1-c**1.7)**.85
        else: y=.42*c; w=.235*(1-(-c)**2.4)**.62
        pts.append(((1 if s_>=0 else -1)*w,y))
    v=[]; lv=[(0,.10),(0,.13),(.05,.36),(.09,.42),(.17,.462),(.30,.488),(.50,.50)]
    for q,z in lv:
        for a,b in pts: v.append((a*(1-q)*k,(b*(1-q*.42)+.02*q)*k,z*k))
    nose=mesh('nose',v,strips([0]*len(lv),n),'black',(X(nx),Y(ny),zp),ang=50)
    st=[(.02,.512),(.40,.512),(.47,.492),(.53,.44),(.565,.36)]; vv=[]; ff=[]
    for b,z in st: vv+=[(-.021*k,b*k,z*k),(.021*k,b*k,z*k),(.021*k,(b-.02)*k,(z-.08)*k),(-.021*k,(b-.02)*k,(z-.08)*k)]
    for q in range(len(st)-1):
        a=q*4; ff+=[(a,a+1,a+5,a+4),(a+1,a+2,a+6,a+5),(a+3,a,a+4,a+7)]
    lm=mesh('strich',vv,ff+[(3,2,1,0)],'line',(X(nx),Y(ny),zp))
    NOSES+=[nose,lm]
ON=state=='b'
for x,y,k,*q in cfg.get('toggles',[]): # x, y, size; optional: lever fixed (-1 up, 0 middle, 1 down), 1 = on the casing
    a=34*q[0] if q and q[0] is not None else {'a':-34,'b':34,'c':0}[state]; zt=zl if q and q[1] else zp
    R=lambda L:[(a_*k,b_*k) for a_,b_ in L]
    lathe(x,y,R([(.31,0),(.31,.02),(.30,.028),(.2,.028)]),'steel',96,zt)
    lathe(x,y,R([(.265,.02),(.265,.10),(.235,.125),(.16,.125)]),'chrome',6,zt,ang=20)
    lathe(x,y,R([(.165,.1),(.165,.19),(.15,.205),(.115,.205),(.105,.12),(.004,.11)]),'chrome',96,zt)
    o=lathe(x,y,R([(.05,.05),(.06,.2),(.085,.5),(.092,.58),(.085,.64),(.06,.675),(.03,.69),(.003,.694)]),'chrome',64,zt+.02*k,ang=80); o.rotation_euler=(math.radians(a),0,0) if not(len(q)>2 and q[2]) else (0,math.radians(a),0) # third value: lies across, left = off
if cfg.get('sprite'):
    zs=z0 if bd or cfg.get('minis') else zp
    q=mesh('sc',[(-9,-9,zs),(9,-9,zs),(9,9,zs),(-9,9,zs)],[(0,1,2,3)],'alu'); q.is_shadow_catcher=True
# Licht: Softbox-Decke mit Streifen + Hauptlicht von links oben
me=bpy.data.meshes.new('sky'); me.from_pydata([(-16,-16,0),(16,-16,0),(16,16,0),(-16,16,0)],[],[(3,2,1,0)]); o=bpy.data.objects.new('sky',me); o.location=(0,0,7); S.collection.objects.link(o); o.visible_camera=False; o.visible_shadow=False
m=bpy.data.materials.new('sky'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); e=N(nt,'ShaderNodeEmission'); u=N(nt,'ShaderNodeOutputMaterial'); nt.links.new(e.outputs[0],u.inputs[0])
c=N(nt,'ShaderNodeTexCoord'); mp=N(nt,'ShaderNodeMapping'); mp.inputs['Rotation'].default_value=(0,0,math.radians(28)); mp.inputs['Location'].default_value=(cfg.get('sky',0),0,0); mp.inputs['Scale'].default_value=(cfg.get('skys',1),)*3; sp=N(nt,'ShaderNodeSeparateXYZ'); nt.links.new(c.outputs['Object'],mp.inputs[0]); nt.links.new(mp.outputs[0],sp.inputs[0])
r=N(nt,'ShaderNodeValToRGB'); nt.links.new(rng(nt,sp.outputs[0],-8,8,0,1),r.inputs[0]); cr=r.color_ramp; cr.interpolation='EASE'
pts=[(0,.10),(.24,.12),(.36,.95),(.46,.9),(.54,.16),(.66,.10),(.74,.5),(.80,.45),(.9,.08)]
while len(cr.elements)<len(pts): cr.elements.new(.5)
for el,(a,b) in zip(cr.elements,pts): el.position=a; el.color=(b,b,b,1)
nt.links.new(r.outputs[0],e.inputs[0]); e.inputs[1].default_value=cfg.get('skye',.85); me.materials.append(m)
li=bpy.data.lights.new('k','AREA'); li.energy=cfg.get('key',620); li.size=1.6; o=bpy.data.objects.new('k',li); o.location=(-4.5,5.5,6.5); S.collection.objects.link(o); o.rotation_euler=(-o.location).to_track_quat('-Z','Y').to_euler()
wd=bpy.data.worlds.new('w'); S.world=wd; wd.use_nodes=True; bg=next(n for n in wd.node_tree.nodes if n.type=='BACKGROUND'); bg.inputs[0].default_value=(.35,.4,.5,1); bg.inputs[1].default_value=.25
cam=bpy.data.cameras.new('c'); cam.type='ORTHO'; cam.ortho_scale=max(W,H)/100; o=bpy.data.objects.new('c',cam); o.location=(0,0,6); S.collection.objects.link(o); S.camera=o
R=S.render; R.engine='CYCLES'; S.cycles.device='CPU'; S.cycles.samples=spp; S.cycles.use_denoising=True; S.cycles.max_bounces=5; S.cycles.sample_clamp_indirect=4
R.resolution_x=W*cfg.get('scale',2); R.resolution_y=H*cfg.get('scale',2); R.resolution_percentage=pct; R.film_transparent=True
S.view_settings.view_transform='AgX'
try: S.view_settings.look='AgX - Medium High Contrast'
except Exception as ex: print('look',ex)
S.view_settings.exposure=cfg.get('exp',.3)

def turn(f):
    for o in NOSES: o.rotation_euler=(0,0,math.radians(105-210*f/48))
turn(0)
R.image_settings.file_format='PNG'; R.image_settings.color_mode='RGBA'
P_=cfg.get('parts_'+state+{'metall':'','holz':'_holz','fell':'_fell'}[LOOK])
if cfg.get('nosecrop'): # the first nose in all 49 positions, only its own patch
    a,b,c,d=cfg['nosecrop']; R.use_border=True; R.use_crop_to_border=True; R.border_min_x=a/W; R.border_max_x=(a+c)/W; R.border_min_y=1-(b+d)/H; R.border_max_y=1-b/H
    for f in range(49): turn(f); R.filepath=out%f; bpy.ops.render.render(write_still=True)
elif P_ is None: R.filepath=out; bpy.ops.render.render(write_still=True)
else: # only these rectangles; one file each, full size
    R.use_border=True; R.use_crop_to_border=False
    for n,q in enumerate(P_):
        R.border_min_x=q[0]/W; R.border_max_x=q[2]/W; R.border_min_y=1-q[3]/H; R.border_max_y=1-q[1]/H; R.filepath=out.replace('.png',f'_{n}.png'); bpy.ops.render.render(write_still=True)
