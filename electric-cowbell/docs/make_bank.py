# Writes docs/presets.txt: the first 60 sounds are hand-made and stay as they are, the other 360 come from the recipes below.
# A recipe is one kind of sound; its names each get their own spot in the recipe's range, so no two are alike. Seeded: always the same result.
import sys
CATS=["Classic Syncussion","Classic Kicks","Electro Toms","Deep Percussion","Snares and Claps","Hats and Cymbals","Laser","Sci-Fi","FM Percussion","Metallic","Barnyard","Industrial","Bass and Keys","Shaken","Experimental"]
EXT="osc1_wave osc2_wave osc_mix osc2_detune fm phase noise attack hold curve gate release penv_amt penv_time flt_type flt_cut flt_res flt_drive flt_env lfo2_wave lfo2_rate lfo2_depth lfo2_dest lfo2_sync sh_mode sh_amt drift sat clip spread".split()
SH="SINE,TRIANGLE,SAWUP,SAWDOWN,SQUARE,RANDOM,WANDER,FOLLOW,HIT,DICE".split(','); TG="TUNE1,DECAY1,WIDTH1,SWEEP1,PUNCH1,NOISE1,CUTOFF1,PAN1,TUNE2,DECAY2,WIDTH2,SWEEP2,PUNCH2,NOISE2,CUTOFF2,PAN2,NEXTRATE,NEXTDEPTH".split(',')
CELL="Tune1,Decay1,Width1,Sweep1,Punch1,Noise1,Cutoff1,Pan1,Tune2,Decay2,Width2,Sweep2,Punch2,Noise2,Cutoff2,Pan2,NextRate,NextDepth".split(',')
NOTE="8b,4b,2b,1/1,1/2D,1/2,1/4D,1/2T,1/4,1/8D,1/4T,1/8,1/8T,1/16,1/16T,1/32".split(',')
import math
def halton(i,b):
    f,r=1.0,0.0
    while i: f/=b; r+=f*(i%b); i//=b
    return r
class R: # the place of one sound inside its recipe
    P=(3,5,7,11,13,17,19,23,29,31,37,41,43)
    def __init__(s,i,n,seed): s.t=i/max(1,n-1); s.i=i; s.k=seed*37+i+1; s.n=0
    def __call__(s,a,b,d=2): s.n+=1; return round(a+(b-a)*halton(s.k,s.P[(s.n-1)%13]),d)
    def go(s,a,b,d=2): return round(a+(b-a)*s.t,d) # along the list of names
    def pick(s,*o): return o[s.i%len(o)]
def ch(mode,tune,decay,width,**k):
    o=['mode='+mode,'tune=%g'%round(tune,3),'decay=%g'%decay,'width=%g'%width]; q=dict(down='Down',up='Up')
    for d in q:
        if d in k: a=k.pop(d); o+=['sweep_dir='+q[d],'sweep_range=%g'%a[0],'sweep_speed=%g'%a[1]]
    if 'lfo' in k: a=k.pop('lfo'); o+=['lfo_wave='+a[0],'lfo_speed=%g'%a[1],'lfo_depth=%g'%a[2]]
    if 'flt' in k: a=k.pop('flt'); o+=['flt_type='+{'L':'Low-pass','H':'High-pass','B':'Band-pass'}[a[0]],'flt_cut=%g'%round(a[1]),'flt_res=%g'%a[2]]
    if 'lfo2' in k: a=k.pop('lfo2'); o+=['lfo2_wave='+{'Saw Up':'2','Saw Down':'3'}.get(a[0],a[0]),'lfo2_rate=%g'%a[1],'lfo2_depth=%g'%a[2],'lfo2_dest='+a[3]]
    if 'punch' in k: a=k.pop('punch'); o+=['penv_amt=%g'%a[0],'penv_time=%g'%a[1]]
    if 'w' in k: a=k.pop('w'); o+=['osc1_wave='+a[0]]+(['osc2_wave='+a[1]] if len(a)>1 else [])
    return ' '.join(o+['%s=%s'%(a,('%g'%b if not isinstance(b,str) else b)) for a,b in k.items()])
def mod(n,shape,rate,target,depth,**more): # rate: a note, or a number in Hz
    s=isinstance(rate,str); r=NOTE.index(rate)/15 if s else math.log(rate/.02)/math.log(2000)
    o=f'mod{n}Shape={SH.index(shape)} mod{n}Rate={r:.4f} mod{n}Depth={depth:g} mod{n}Target={TG.index(target)} mod{n}Sync={int(s)}'
    for a,b in more.items(): o+=f' mod{n}To{CELL[TG.index(a)]}={b:g}'
    return o
OUT={c:[] for c in CATS}; seed=[0]
def recipe(cat,names,fn):
    seed[0]+=1; names=[x.strip() for x in names.split(',')]
    for i,n in enumerate(names):
        r=R(i,len(names),seed[0]); a=fn(r); OUT[cat].append((n,a[0],a[1],' '.join(a[2:])))
C=lambda octave: (math.log2(32.7032*2**octave/30)/6)*10 # TUNE for the note C, octave 0 = 32.7 Hz
OCT=10/6

# ---------------------------------------------------------------- Classic Syncussion: only what the 1979 panel can do
c='Classic Syncussion'
recipe(c,'Handbag Disco,Strobe Shoes,Sequin Rain,Roller Rink,Afro Pick',lambda r:(ch('A',r.go(6,9.2),r(6.2,7.8),r(4,6),down=(r(4,8.5),r(3.8,5.4))),ch(r.pick('A','C'),r.go(4.8,7.6),r(6.4,8),r(4,6),down=(r(3,7),r(3.6,5)))))
recipe(c,'Studio B 1979,Session Player,Tape Machine Tom,Union Rate',lambda r:(ch('A',r.go(5.6,3.2),r(6,7.4),r(2,3.4),down=(r(1.4,2.6),r(4.6,5.8))),ch('C',r.go(4.4,2.2),r(6.4,7.6),r(2,3),down=(r(1,2.2),r(4.6,5.6)))))
recipe(c,'Taxi on Hold,Wrong Number,Phone Booth',lambda r:(ch('A',r.go(5.4,7.4),r(8,9.2),r(3,5),lfo=('Square',r(5,7),r(2.6,4.6))),ch('A',r.go(6.4,5),r(8,9.2),r(3,5),lfo=(r.pick('Triangle','Square','Triangle'),r(4.6,6.8),r(2.4,5)))))
recipe(c,'Random Voltage,Lottery Night,Bingo Caller',lambda r:(ch(r.pick('A','C','B'),r.go(5,7),r(5,6.4),r(3,5),sh='On',lfo_speed=r(4,6.6)),ch('A',r.go(6.4,4.4),r(5,6.6),r(3,5),sh='On',lfo_speed=r(4,7))))
recipe(c,'Two Drummers,Left Hand Right Hand,Sitar Shop',lambda r:(ch('B',r.go(4.2,6.6),r(6,7.8),r(2.4,4),up=(r(.4,1.4),r(4.8,6.4))),ch(r.pick('A','E','B'),r.go(5.4,7.4),r(5.6,7.4),r(2.4,4),up=(r(.4,1.6),r(5,6.6)))))

# ---------------------------------------------------------------- Classic Kicks
c='Classic Kicks'
recipe(c,'Eight Oh Moo,Sub Pasture,Long Goodbye,Basement Tenant,Slow Elevator,Low Rent',lambda r:(ch('A',r.go(1.0,2.7),r(8.2,9.4),r(1,2.2),phase='Reset',punch=(r(8,22),r(12,40)),sat=r(.1,.45)),ch('A',r.go(2.6,4.2),r(4.2,5.6),r(2,3),phase='Reset',punch=(r(10,30),r(8,18)))))
recipe(c,'Nine Oh Hoof,Four to the Barn,Warehouse Pass,Peak Time,Guest List,Fog Machine,Strobe Permit',lambda r:(ch('A',r.go(1.9,3.1),r(6.6,7.6),r(2,4),phase='Reset',down=(r(2,3.4),r(7.4,8.6)),punch=(r(18,36),r(8,20)),sat=r(.25,.55),clip=r(.1,.4)),ch('F',r.go(6,8),r(2.4,3.6),r(5,7),flt=('H',r(2400,5200),.2))))
recipe(c,'Cardboard Kick,Shoebox,Pillow Fight,Felt Slipper,Sofa Jump',lambda r:(ch('A',r.go(2.6,3.9),r(4.8,6),r(1,2),down=(r(1.2,2.4),r(6.4,7.8)),attack=r(0,3,1)),ch('F',r.go(2.4,4),r(3,4.2),r(1.6,3),flt_drive=r(.5,.9),sat=r(.5,.8),clip=r(.2,.5),flt=('L',r(350,900),.2))))
recipe(c,'Knuckle Kick,Doorstep,Stiletto,Tap Dancer',lambda r:(ch('A',r.go(2.8,3.8),r(5.6,6.6),r(3,5),phase='Reset',punch=(r(30,46),r(4,10)),curve=r(-.4,0)),ch('A',r.go(6.6,8.6),r(2.2,3.4),r(6,8),phase='Reset',punch=(r(12,30),r(3,8)))))

# ---------------------------------------------------------------- Electro Toms
c='Electro Toms'
recipe(c,'Shoulder Pads,Synth Drum Hero,Hairspray,Music Video,Fast Car Fill,Neon Gym',lambda r:(ch('A',r.go(3.2,5.6),r(6.4,7.4),r(3.4,5),down=(r(1.8,3.2),r(4.8,6)),noise=r(.12,.32),w=(r.pick('Original','Sine'),),sat=r(.1,.35),spread=r(.2,.5)),ch('A',r.go(2.2,4.6),r(6.8,7.8),r(3.4,5),down=(r(1.8,3),r(4.6,5.8)),noise=r(.12,.3),sat=r(.1,.35),spread=r(.2,.5))))
recipe(c,'Paper Tom,Lunchbox,Rubber Boot,Beach Ball,Balloon Animal',lambda r:(ch('C',r.go(3.8,6.4),r(4.6,5.8),r(1.6,3),down=(r(.5,1.5),r(6,7.4)),osc2_detune=r(-11,-4)),ch('C',r.go(4.8,7.2),r(4.4,5.6),r(1.6,3),down=(r(.5,1.4),r(6,7.4)),osc2_detune=r(-11,-4))))
recipe(c,'Long Drop Tom,Stairwell,Down the Well,Skydiver,Bungee Cow',lambda r:(ch('A',r.go(5,7.4),r(8,9),r(3,5),down=(r(4,6.4),r(2.8,4)),spread=r(.2,.6),drift=r(0,.3)),ch('A',r.go(4,6),r(8.2,9.2),r(3,5),down=(r(3.4,6),r(2.6,3.8)),spread=r(.2,.6))))
recipe(c,'Gate Crasher,Stadium Tom,Air Drummer,Encore,Big Hall Billy',lambda r:(ch('A',r.go(2.8,4.8),r(5,6),r(4,6),down=(r(1.2,2.2),r(5,6.4)),hold=r(80,190,0),curve=r(.4,.8),noise=r(.18,.4),spread=r(.5,.9),sat=r(.1,.4)),ch('A',r.go(3.8,5.8),r(5,6),r(4,6),down=(r(1.2,2.2),r(5,6.4)),hold=r(80,190,0),curve=r(.4,.8),noise=r(.18,.4),spread=r(.5,.9))))

# ---------------------------------------------------------------- Deep Percussion
c='Deep Percussion'
recipe(c,'Hollow Log,Coconut Phone,Wooden Spoon,Tree House,Woodpecker,Canoe',lambda r:(ch('C',r.go(3.6,6.4),r(3.8,5),r(.8,2),w=('Sine','Sine'),osc2_detune=r(-8,6)),ch('A',r.go(5,7.4),r(3.4,4.8),r(1,2.4),punch=(r(4,12),r(4,14)))))
recipe(c,'Mud Drum,Peat Bog,Wet Clay,Rain Barrel,Cave Painting,Moss',lambda r:(ch('A',r.go(1.4,3.4),r(7,8.2),r(1,2.2),up=(r(.3,1),r(4.4,6)),drift=r(.1,.4),flt=('L',r(260,640),r(.3,.65))),ch('F',r.go(2,4.4),r(4,5.6),r(2,3.4),flt_drive=r(.5,.9),sat=r(.5,.8),clip=r(.2,.5),flt=('B',r(260,900),r(.4,.75)),spread=r(.3,.6))))
recipe(c,'Heartbeat Hotel,Slow Breather,Night Bus,Distant Rave,Next Door Party',lambda r:(ch('A',r.go(1,2.4),r(7.4,8.6),r(1,2),phase='Reset',punch=(r(4,14),r(20,60)),flt=('L',r(120,360),r(.2,.6))),ch('A',r.go(1.6,3),r(6.6,7.8),r(1,2),flt=('L',r(160,420),r(.2,.6)),attack=r(4,16,1))))
recipe(c,'Finger Tabla,Desert Hand Drum,Palm Reader,Elbow Drum,Oil Drum Prayer',lambda r:(ch('B',r.go(2.2,4),r(5.6,6.8),r(1,2.4),up=(r(.6,1.6),r(4.8,6.4)),fm=r(0,.25)),ch('A',r.go(5,6.8),r(4.6,5.8),r(1.6,3),up=(r(.3,1),r(5.8,7)),noise=r(0,.12))))

# ---------------------------------------------------------------- Snares and Claps
c='Snares and Claps'
recipe(c,'Milk Crate Snare,Cheap Snare,Snare Dealer,Loose Wires,Tight Lid,Tax Return,School Band,Job Market',lambda r:(ch('A',r.go(3.6,5.4),r(4.2,5.2),r(3,5),down=(r(1,2.2),r(6.6,8)),punch=(r(6,18),r(6,16)),phase='Reset',sat=r(.1,.4)),ch('F',r.go(6,8.6),r(5,6.2),r(5,7.4),flt=('H',r(700,2400),r(.1,.35)),spread=r(.1,.5))))
recipe(c,'Snappy Lunch,Paper Bag,Bubble Wrap,Twig,Crisp Packet,Egg Shell',lambda r:(ch('F',r.go(5,8.8),r(4,5.2),r(5,8),flt_drive=r(.5,.9),sat=r(.5,.8),clip=r(.2,.5),flt=('B',r(1400,4600),r(.2,.5)),curve=r(-.4,.2)),ch('A',r.go(5,6.8),r(3,4.2),r(3,5),down=(r(1,2.6),r(7,8.4)))))
recipe(c,'Applause Sign,Polite Clap,Clap Trap,Golf Audience,High Five,Wet Handshake,One Hand Clap',lambda r:(ch('F',r.go(5.6,7.8),r(5.2,6.4),r(6,8),lfo2=('Saw Down',r(34,95),r(.75,1),'Level'),flt_drive=r(.5,.9),sat=r(.5,.8),clip=r(.2,.5),flt=('B',r(900,2100),r(.35,.6)),hold=r(8,30,0),spread=r(.3,.8)),ch('F',r.go(5,7),r(4.8,6.2),r(5,8),flt_drive=r(.5,.9),sat=r(.5,.8),clip=r(.2,.5),flt=('B',r(1000,2400),r(.3,.55)),attack=r(6,16,1),spread=r(.4,.9))))
recipe(c,'Electric Rimshot,Table Tennis,Domino,Woodblock Party',lambda r:(ch('C',r.go(6.6,8.4),r(2.8,3.8),r(3,5),osc2_detune=r(-7,5),phase='Reset'),ch('B',r.go(7,8.8),r(2.6,3.6),r(4,6),phase='Reset',fm=r(.1,.4))))
recipe(c,'Reverse Snare Cow,Late for Work,Sneeze Reversed',lambda r:(ch('F',r.go(5.4,7.4),r(4,4.8),r(5,7),attack=r(90,200,0),curve=r(.6,.95),flt=('B',r(1200,2800),r(.2,.5)),flt_env=r(.5,1.8),spread=r(.4,.8)),ch('A',r.go(3.6,5),r(4,5),r(3,5),attack=r(80,190,0),curve=r(.6,.95),noise=r(.2,.5))))

# ---------------------------------------------------------------- Hats and Cymbals
c='Hats and Cymbals'
recipe(c,'Tin Foil Hat,Bottle Cap,Paper Clip,Zipper,Staple,Tiny Cymbal,Mosquito Hat,Top Hat',lambda r:(ch('E',r.go(7.4,10),r(2.6,3.8),r(7,9),noise=r(.2,.5),flt=('H',r(4800,9000),r(.1,.45))),ch('F',r.go(8,10),r(2.4,3.6),r(8,10),flt=('H',r(5200,9500),r(.1,.4)))))
recipe(c,'Open House Hat,Sunday Hat,Lawn Sprinkler,Steam Iron,Radiator,Leaky Tyre,Soda Siphon',lambda r:(ch('F',r.go(8,10),r(6.6,8),r(7,10),flt=('H',r(4200,8200),r(.1,.45)),spread=r(.2,.6)),ch('E',r.go(8,10),r(6.4,7.6),r(7,9),noise=r(.2,.5),flt=('H',r(3800,7600),r(.1,.4)),spread=r(.2,.6))))
recipe(c,'Ride the Tram,Bell of a Ride,Hubcap,Cutlery Drawer,Pan Lid,Trophy Cabinet,Bicycle Bell',lambda r:(ch('C',r.go(8,9.8),r(8,9.2),r(6,9),w=('Square','Square'),osc2_detune=r(-10.5,6.5),flt=('H',r(2200,5200),r(.1,.4)),spread=r(.2,.6)),ch('B',r.go(8.2,10),r(7.6,9),r(6,9),fm=r(.3,.8),osc2_detune=r(-9,8),flt=('H',r(2600,5800),r(.1,.4)),spread=r(.2,.6))))
recipe(c,'Shaker of Seeds,Maraca Tax,Cat Litter,Rice Cooker,Sandpaper,Broom Closet',lambda r:(ch('F',r.go(7,9.6),r(4,5.2),r(6,9),attack=r(6,34,1),curve=r(0,.6),flt=('B',r(4200,9200),r(.2,.5))),ch('F',r.go(6.4,9),r(3.6,5),r(6,9),attack=r(2,18,1),flt=('B',r(5200,10500),r(.2,.5)),spread=r(.2,.6))))

# ---------------------------------------------------------------- Laser
c='Laser'
recipe(c,'Pew Diligence,Space Marshal,Water Pistol,Ray Gun Rental,Warp Pistol,Tiny Phaser,Cosmic Hiccup',lambda r:(ch('A',r.go(10,7.4),r(5.4,7.4),r(5,8),down=(r(6,10),r(4.2,6.4))),ch(r.pick('A','C'),r.go(8.6,6.4),r(5.6,7.4),r(5,8),down=(r(5,9.5),r(4,6.2)))))
recipe(c,'Dark Moon Diner,Mothership Down,Slow Laser,Falling Satellite,Meteor Snack',lambda r:(ch('A',r.go(9.6,7.6),r(8.6,9.6),r(5,8),down=(r(8,10),r(1.8,3)),spread=r(.2,.6),drift=r(0,.3)),ch('C',r.go(8.8,6.8),r(8.4,9.4),r(5,8),down=(r(7,10),r(1.8,3)),osc2_detune=r(-7,7),spread=r(.2,.6))))
recipe(c,'Charging Cable,Tractor Beam,Photon Kettle,Lift Off Latte',lambda r:(ch('A',r.go(2.4,5),r(8,9),r(6,8),up=(r(6,9.5),r(2.6,3.8)),w=(r.pick('Original','Saw','Square'),)),ch('B',r.go(3,5.6),r(7.8,9),r(5,8),up=(r(5,8),r(2.4,3.6)),fm=r(0,.4))))
recipe(c,'Machine Gun Moo,Woodpecker Ray,Sewing Machine,Staple Gun Laser',lambda r:(ch('A',r.go(9.4,7),r(7.4,8.6),r(5,8),down=(r(4,8),r(3.2,4.4)),lfo2=('Saw Down',r(11,34),r(.6,1),'Level')),ch('A',r.go(8,6),r(7.4,8.6),r(5,8),down=(r(4,8),r(3,4.2)),lfo2=('Square',r(9,28),r(.4,.9),'Level'))))
recipe(c,'Acid Zap,Squelch Ray',lambda r:(ch('A',r.go(6.4,4.6),r(7,8),8,down=(r(3,5),r(4.6,5.6)),w=('Saw',),flt=('L',r(500,900),r(.7,.85)),flt_env=r(2.4,3.6),flt_drive=r(.2,.5)),ch('A',r.go(7.4,5.4),r(6.4,7.6),8,down=(r(3,5),r(4.4,5.4)),w=('Square',),flt=('L',r(600,1200),r(.65,.8)),flt_env=r(2,3.2))))

# ---------------------------------------------------------------- Sci-Fi
c='Sci-Fi'
recipe(c,'Theremin Uncle,Crop Circle,Abducted Again,Roswell Dairy,Flying Saucer Tea,Green Neighbours',lambda r:(ch(r.pick('A','C','B'),r.go(5,8),r(9,9.8),r(3.4,5.4),lfo=('Triangle',r(4.8,7.6),r(3,7.4)),spread=r(.2,.6)),ch('A',r.go(6.6,4.6),r(9,9.8),r(3.4,5.4),lfo=('Triangle',r(4.2,7),r(3,7)),drift=r(.1,.4),spread=r(.2,.6))))
recipe(c,'Bleep Therapy,Robot Small Talk,Modem Memories,Fax From Mars,Calculator Love,Password Expired',lambda r:(ch(r.pick('A','B'),r.go(5.4,7.6),r(7.4,8.8),r(4,7),sh='On',sh_mode='LFO',sh_amt=r(.7,2),lfo_speed=r(6.4,8.6),w=(r.pick('Original','Square','Sine'),)),ch('A',r.go(7,5),r(7.4,8.8),r(4,7),sh='On',sh_mode='LFO',sh_amt=r(.7,2),lfo_speed=r(6,8.4),spread=r(.2,.6))))
recipe(c,'Space Station Door,Cryo Fridge,Escape Pod,Jet Pack Jammed,Zero Gravity Fart',lambda r:(ch('F',r.go(5,8.6),r(7.8,9),r(4,7),down=(r(3,7),r(2.4,3.8)),flt_drive=r(.5,.9),sat=r(.5,.8),clip=r(.2,.5),flt=('B',r(500,2600),r(.6,.85)),flt_env=r(-3,3),spread=r(.5,.9),attack=r(4,40,0)),ch('A',r.go(1.6,4),r(7.6,8.8),r(2,4),down=(r(1,3),r(2.6,4)),sat=r(.1,.5))))
recipe(c,'Nebula Doorbell,Moon Elevator,Astronaut Ice,Alien Lullaby,Comet Wipe,Dark Matter Soup',lambda r:(ch('C',r.go(6,8.4),r(8.8,9.8),r(3,5),osc2_detune=r(-5,7),lfo2=('Sine',r(.6,6),r(.3,.8),r.pick('Pan','Cutoff','Level')),flt=('L',r(1400,4800),r(.3,.7)),spread=r(.4,.9),drift=r(.1,.4)),ch('B',r.go(5,7.4),r(8.8,9.6),r(3,5),fm=r(0,.3),lfo2=('Triangle',r(.6,7),r(.2,.6),'Pan'),spread=r(.4,.9),attack=r(0,30,0))))

# ---------------------------------------------------------------- FM Percussion
c='FM Percussion'
recipe(c,'Glass Knee,Ice Cube Tray,Crystal Cow,Chandelier,Wine O Clock,Frozen Pea',lambda r:(ch('B',r.go(6.4,9),r(6,7.6),r(4,7),w=('Sine','Sine'),osc2_detune=r(-4,12),fm=r(.1,.4),phase='Reset',spread=r(.2,.5)),ch('B',r.go(7.4,5.6),r(6,7.8),r(4,7),w=('Sine','Sine'),osc2_detune=r(-6,11),fm=r(.05,.35),phase='Reset',spread=r(.2,.5))))
recipe(c,'Clonk,Plonk,Donk,Bonk,Honk Lite,Zonk',lambda r:(ch('B',r.go(3.4,6.8),r(4.4,5.6),r(4,6),fm=r(.2,.6),punch=(r(6,24),r(6,22)),phase='Reset'),ch('B',r.go(4.6,7.6),r(4,5.2),r(4,6),fm=r(.2,.6),punch=(r(6,20),r(6,18)),phase='Reset')))
recipe(c,'Gravel Tom,Angry Tuba,Burp Drum,Throat Singer,Didgeri Don\'t,Bear Yawn',lambda r:(ch('B',r.go(1.4,3.6),r(6.8,8.2),r(4,6),fm=r(.4,.9),down=(r(.5,1.8),r(4.4,6)),sat=r(.2,.5)),ch('B',r.go(2.4,4.4),r(6.4,7.8),r(3,5),fm=r(.3,.8),lfo2=(r.pick('Sine','Saw Down'),r(7,32),r(.3,.8),'FM'))))
recipe(c,'Algorithm Method,Operator Error,Ratio Active,Sideband Reunion,DX for Cows',lambda r:(ch('B',r.go(4,7),r(6.4,8),r(5,8),w=(r.pick('Sine','Fold','Sine'),'Sine'),fm=r(.4,.9),osc2_detune=r(-12,12),curve=r(-.5,.2)),ch('B',r.go(5.6,8),r(6,7.6),r(5,8),w=('Sine',r.pick('Sine','Square')),fm=r(.3,.8),osc2_detune=r(-12,12),spread=r(.2,.6))))

# ---------------------------------------------------------------- Metallic
c='Metallic'
recipe(c,'Alpine Cowbell,Goat Bell,Church Mouse Bell,Bell End of Town,Dinner Is Ready,More of It',lambda r:(ch('C',r.go(5.6,8),r(6.2,7.6),r(3,4.6),w=('Square','Square'),osc2_detune=r(-11,-3),flt=('B',r(1200,3400),r(.3,.6)),curve=r(-.4,.1)),ch('C',r.go(6.6,8.8),r(5.6,7),r(3,4.6),w=('Square','Square'),osc2_detune=r(-11,-3),flt=('B',r(1600,4200),r(.3,.6)))))
recipe(c,'Scaffold,Radiator Tap,Spanner Drop,Bucket Kick,Toolbox,Garage Sale',lambda r:(ch('E',r.go(3.4,6.6),r(5,6.6),r(3,6),fm=r(0,.4),sat=r(0,.4)),ch(r.pick('E','C','B'),r.go(4.8,7.6),r(4.6,6.2),r(3,6),osc2_detune=r(-8,8),spread=r(.1,.5))))
recipe(c,'Wind Chime Bill,Fork on Glass,Music Box Repair,Tuning Fork,Silver Spoon',lambda r:(ch('C',r.go(8,9.8),r(8,9.2),r(3,6),w=('Sine','Sine'),osc2_detune=r(-9,9),spread=r(.4,.8)),ch('B',r.go(7.4,9.4),r(8,9),r(3,6),w=('Sine','Sine'),osc2_detune=r(-7,11),fm=r(0,.2),spread=r(.4,.8))))
recipe(c,'Gong Show,Manhole Cover,Submarine Door,Bank Vault,Anvil Express,Rail Yard',lambda r:(ch('B',r.go(2,4.6),r(8.6,9.6),r(4,7),fm=r(.3,.7),osc2_detune=r(-8,8),lfo2=('Sine',r(38,170),r(.3,.8),'Level'),spread=r(.4,.8)),ch('E',r.go(3.4,5.8),r(8.2,9.4),r(3,6),fm=r(.1,.5),osc2_detune=r(-8,8),spread=r(.4,.8))))

# ---------------------------------------------------------------- Barnyard: animals and other cartoon characters
c='Barnyard'
recipe(c,'Moo,Big Moo,Small Moo,Sad Moo,Moo With Attitude,Morning Moo',lambda r:(ch('A',r.pick(3.1,2.2,4.2,3.4,2.8,3.7),r(8.8,9.4),r(4,6),w=('Saw',),attack=r(60,150,0),hold=r(150,400,0),curve=r(.3,.7),up=(r(.5,1.1),r(2.8,3.8)),flt=('B',r(330,620),r(.5,.7)),flt_env=r(.6,1.6),drift=r(.1,.4)),ch('A',r.pick(4.77,3.87,5.87,5.07,4.47,5.37),r(8.6,9.2),r(3,5),w=('Saw',),attack=r(80,170,0),hold=r(100,340,0),curve=r(.3,.7),down=(r(.3,1.2),r(2.4,3.4)),flt=('B',r(700,1300),r(.5,.7)),spread=r(.2,.5))))
recipe(c,'Chick,Duckling,Canary Union,Rubber Duck,Sparrow Meeting,Penguin Queue',lambda r:(ch('A',r.go(9.8,7),r(5,6.4),r(5,8),up=(r(1.2,4),r(6,7.6)),lfo2=(r.pick('Sine','Saw Up'),r(9,26),r(.2,.6),'Pitch')),ch(r.pick('A','C'),r.go(9,6.4),r(4.6,6),r(5,8),down=(r(1.4,4),r(5.6,7.4)),lfo=('Triangle',r(7,9),r(2,4)))))
recipe(c,'Frog Chorus,Toad Hall,Pig in Mud,Bullfrog Bass,Oink Oink',lambda r:(ch('B',r.go(2,4.4),r(6.8,7.8),r(4,6),fm=r(.2,.5),lfo2=(r.pick('Saw Down','Square'),r(16,46),r(.6,1),'Level'),up=(r(.4,1.4),r(4.6,6))),ch('A',r.go(3.6,5.6),r(6,7.2),r(3,5),w=('Saw',),lfo2=('Saw Down',r(18,52),r(.5,1),'Level'),flt=('B',r(500,1400),r(.5,.75)))))
recipe(c,'Bee Inspector,Fly in the Soup,Wasp at Lunch,Cricket Match',lambda r:(ch('A',r.go(4.4,7.6),r(9,9.7),r(5,8),w=('Saw',),lfo2=('Random',r(6,18),r(.1,.3),'Pitch'),lfo=('Triangle',r(1.6,4),r(1.4,2.6)),flt=('B',r(1400,3600),r(.3,.6)),attack=r(20,80,0),spread=r(.3,.7)),ch('A',r.go(4.6,8.2),r(9,9.7),r(5,8),w=('Square',),lfo2=('Sine',r(20,60),r(.3,.8),'Level'),flt=('H',r(900,2600),r(.2,.4)),attack=r(20,80,0),spread=r(.3,.7))))
recipe(c,'Slide Whistle Down,Slide Whistle Up,Banana Skin,Boing,Spring Mattress,Cartoon Exit,Clown Car',lambda r:(ch('A',r.pick(8.6,5.6,8,5,4.4,7.4,6),r(7.8,8.8),r(3,5),**{r.pick('down','up'):(r(2.4,5),r(3,4.4))},w=('Sine',),lfo2=('Sine',r(6,17),r(.1,.45),'Pitch')),ch(r.pick('A','C'),r.pick(7.8,6.4,7,6,5.4,6.4,7),r(6.4,7.8),r(3,5),**{r.pick('down','up'):(r(2,4.6),r(3.4,5))},lfo2=('Triangle',r(9,24),r(.2,.6),'Pitch'))))

# ---------------------------------------------------------------- Industrial
c='Industrial'
recipe(c,'Forklift Kick,Steel Toe,Night Shift,Overtime,Union Break,Blast Furnace',lambda r:(ch('A',r.go(1.6,3),r(6.6,7.8),r(5,8),w=(r.pick('Fold','Original','Square'),),phase='Reset',punch=(r(20,42),r(10,30)),sat=r(.6,1),clip=r(.5,.9),flt=('L',r(1600,4200),r(.2,.5)),flt_drive=r(.4,.9)),ch('F',r.go(3,6),r(4.4,5.8),r(6,9),sat=r(.5,.9),clip=r(.3,.7),flt=('B',r(700,2400),r(.4,.7)))))
recipe(c,'Hydraulic Cow,Pile Driver,Crane Operator,Conveyor Belt,Robot Arm,Assembly Line',lambda r:(ch('B',r.go(2,4.8),r(7,8.2),r(5,8),fm=r(.4,.9),down=(r(1,4),r(3.6,5.2)),lfo2=('Square',r(8,30),r(.5,1),'Level'),sat=r(.4,.8)),ch('F',r.go(4,7),r(6.4,7.8),r(5,8),flt=('B',r(600,2800),r(.6,.85)),flt_env=r(-2.4,2.4),sat=r(.3,.7),spread=r(.2,.6))))
recipe(c,'Angle Grinder,Chainsaw Choir,Drill Sergeant,Dentist,Leaf Blower War',lambda r:(ch('B',r.go(4,7),r(8,9),r(6,9),w=('Saw','Square'),fm=r(.5,1),lfo2=('Saw Up',r(28,130),r(.5,1),'Level'),sat=r(.5,.9),clip=r(.3,.7),attack=r(5,30,0)),ch('E',r.go(4.6,7.4),r(7.6,8.8),r(5,8),fm=r(.3,.8),lfo2=('Square',r(20,90),r(.4,.9),'FM'),sat=r(.4,.8),spread=r(.3,.7))))
recipe(c,'Short Circuit,Fuse Box,Loose Cable,Electric Fence,Bad Wiring,Power Cut',lambda r:(ch('F',r.go(4.6,8.4),r(5.4,7),r(7,10),lfo2=('Random',r(20,90),r(.7,1),'Level'),sat=r(.5,.9),flt=('B',r(900,4200),r(.5,.8))),ch('B',r.go(2.6,6),r(5.6,7.2),r(6,9),w=('Square','Square'),fm=r(.4,.9),lfo2=('Random',r(14,70),r(.4,.9),r.pick('Pitch','FM')),sat=r(.4,.8),clip=r(.2,.6))))

# ---------------------------------------------------------------- Bass and Keys: tuned to C, made for playing on the keyboard, both channels fit together
c='Bass and Keys'
recipe(c,'Sub Tractor,Rubber Bass,Barn Bass,Cream Cheese Bass,Fat Free Bass,Moo Bass,Acid Reflux,Wobbly Fence',lambda r:(ch('A',C(1),r(8,9.2),r(5,8),phase='Reset',w=(r.pick('Sine','Saw','Square'),),flt=('L',r(240,900),r(.2,.8)),flt_env=r(.8,3),flt_drive=r(0,.5),sat=r(.1,.4)),ch('A',C(r.pick(1,2)),r(7.6,9),r(5,8),phase='Reset',w=(r.pick('Saw','Square','Sine'),),flt=('L',r(300,1100),r(.2,.7)),flt_env=r(.6,2.6),drift=r(.05,.2),spread=r(.2,.5))))
recipe(c,'Pluck of the Irish,Harp Dealer,Banjo Lawyer,String Budget,Toy Guitar',lambda r:(ch('A',C(2),r(7,8.2),r(6,9),w=('Saw',),flt=('L',r(500,1400),r(.2,.5)),flt_env=r(1.6,3.4),curve=r(-.5,-.1)),ch(r.pick('A','C'),C(r.pick(3,2)),r(6.8,8),r(6,9),w=(r.pick('Square','Saw'),'Sine'),flt=('L',r(700,2000),r(.1,.4)),flt_env=r(1,3),spread=r(.3,.6),osc2_detune=-5.58)))
recipe(c,'E Piano E Cow,Rhodes to Nowhere,Marimba Mia,Glocken Spiel,Kalimba Karl,Vibes Only',lambda r:(ch('B',C(r.pick(2,2,3,4,3,3)),r(8,9),r(3,6),w=('Sine','Sine'),osc2_detune=-6.72,fm=r(.02,.2),phase='Reset',curve=r(-.4,0)),ch('A',C(r.pick(3,2,3,4,4,3)),r(8,9),r(2.4,5),w=('Sine',),spread=r(.3,.7),lfo2=('Sine',r(3.6,6.4),r(.1,.45),r.pick('Pan','Level')))))
recipe(c,'Lead Balloon,Lead Zeppelcow,Square Dance,Cheesy Solo,Pocket Game Farmer',lambda r:(ch('A',C(3),r(9.2,9.8),r(7,10),w=(r.pick('Square','Saw'),),gate='On',release=r(40,200,0),hold=r(300,500,0),lfo2=('Sine',r(4.6,6.4),r(.02,.06),'Pitch'),flt=('L',r(1800,5200),r(.1,.4))),ch('A',C(r.pick(3,2,4)),r(9.2,9.8),r(7,10),w=(r.pick('Saw','Square'),),gate='On',release=r(40,200,0),hold=r(300,500,0),drift=r(.1,.25),spread=r(.4,.8),flt=('L',r(1600,5600),r(.1,.4)))))
recipe(c,'Church Organ Cow,Pad Thai,Slow Strings Farm,Fog Over Essen',lambda r:(ch('A',C(2),10,r(5,8),w=(r.pick('Sine','Saw','Saw','Sine'),),gate='On',release=r(300,900,0),attack=r(20,180,0),hold=500,curve=r(.4,.8),drift=r(.1,.3),flt=('L',r(700,2600),r(.1,.3)),spread=r(.5,.9)),ch('A',C(3),10,r(5,8),w=(r.pick('Sine','Saw','Square','Sine'),),gate='On',release=r(300,900,0),attack=r(20,190,0),hold=500,curve=r(.4,.8),drift=r(.15,.35),flt=('L',r(800,3000),r(.1,.3)),spread=r(.5,.9))))

# ---------------------------------------------------------------- Shaken: moved by MILKSHAKE
c='Shaken'
N8=('1/8','1/16','1/8T','1/8D','1/4','1/16T')
recipe(c,'Vanilla Shake,Strawberry Filter,Chocolate Gate,Banana Split Brain,Extra Straw,Brain Freeze',lambda r:(ch('A',r.go(2,4.6),r(8.8,9.6),r(6,9),w=(r.pick('Saw','Square'),),flt=('L',r(500,1400),r(.4,.75)),sat=r(.1,.4)),ch('C',r.go(3.4,6),r(8.6,9.4),r(5,8),osc2_detune=r(-7,7),flt=('B',r(700,2000),r(.4,.7)),spread=r(.3,.6)),mod(1,r.pick('SINE','SQUARE','SAWDOWN'),r.pick(*N8),'CUTOFF1',r(.3,.7)),mod(2,r.pick('RANDOM','TRIANGLE'),r.pick('1/16','1/8'),'CUTOFF2',r(.3,.6)),mod(3,'TRIANGLE','1/2','PAN2',r(.3,.8),PAN1=-r(.2,.6))))
recipe(c,'Arpeggio Cow,Sequence Sister,Step Aside,Random Walkies,Melody Lottery,Dice Milk',lambda r:(ch('A',C(r.pick(2,3)),r(9,9.6),r(4,7),phase='Reset',w=(r.pick('Square','Original','Sine'),)),ch('A',C(r.pick(3,2)),r(8.8,9.6),r(4,7),w=(r.pick('Sine','Square'),),spread=r(.3,.6)),mod(1,'RANDOM',r.pick('1/16','1/8','1/16T'),'TUNE1',r(.2,.5)),mod(2,r.pick('SQUARE','RANDOM'),r.pick('1/8','1/8D'),'TUNE2',r(.15,.5)),mod(3,'SQUARE',r.pick('1/16','1/8'),'WIDTH1',r(.2,.5))))
recipe(c,'Never Twice,Every Hit Differs,Human Error,Drunk Drummer,Mood Swings',lambda r:(ch(r.pick('A','C','B'),r.go(3,6.4),r(6,7.6),r(3,6),down=(r(1.4,4),r(4.6,6.4))),ch(r.pick('F','E'),r.go(5,7.6),r(4.6,6.2),r(5,8),flt=('B',r(900,3000),r(.3,.6)),spread=r(.2,.5)),mod(1,'DICE','1/4','TUNE1',r(.12,.4),SWEEP1=r(.2,.6)),mod(2,'DICE','1/4','CUTOFF2',r(.3,.8),DECAY2=r(.1,.3)),mod(3,'DICE','1/4','PAN1',r(.3,.9),PAN2=-r(.3,.9))))
recipe(c,'Whipped Noise,Frothy,Milk Foam,Butter Churn,Curdled',lambda r:(ch(r.pick('A','C'),r.go(2.6,5),r(8.4,9.4),r(5,8),noise=r(.1,.3),flt=('L',r(900,3400),r(.3,.6))),ch('F',r.go(5,8),r(8,9.2),r(5,8),flt_drive=r(.5,.9),sat=r(.5,.8),clip=r(.2,.5),flt=('B',r(900,3600),r(.5,.75)),spread=r(.4,.8)),mod(1,r.pick('SAWUP','SINE','WANDER'),r.pick(*N8),'NOISE1',r(.3,.8)),mod(2,'SAWDOWN',r.pick('1/16','1/8','1/8T'),'WIDTH2',r(.3,.8)),mod(3,'WANDER',r(.4,3),'CUTOFF2',r(.3,.7),PAN2=r(.3,.7))))
recipe(c,'Ducking Cow,Heavy Breather,Follow the Herd,Bouncing Udder,Wobble Permit,Tidal Cream',lambda r:(ch('A',r.go(1.6,4),r(8.8,9.6),r(5,8),w=(r.pick('Saw','Fold','Square'),),flt=('L',r(400,1200),r(.4,.75)),sat=r(.1,.4)),ch('B',r.go(3,5.4),r(8.6,9.4),r(4,7),fm=r(0,.4),spread=r(.3,.6)),mod(1,r.pick('HIT','FOLLOW','SINE'),r.pick('1/4','1/2','1/8'),'CUTOFF1',r(.4,.9)),mod(2,'SINE',r(.3,6),'TUNE2',r(.03,.12),PAN2=r(.3,.8)),mod(3,'SAWUP','1/1','NEXTRATE',r(.3,.8)),mod(4,'TRIANGLE','1/8','WIDTH2',r(.3,.7))))

# ---------------------------------------------------------------- Experimental
c='Experimental'
recipe(c,'Wrong Speed,Tape Salad,Melted Record,Seasick Sailor,Cough Syrup,Jet Lag',lambda r:(ch(r.pick('C','B','A'),r.go(3,6.6),r(8.6,9.6),r(4,7),w=(r.pick('Fold','Saw','Original'),),lfo2=(r.pick('Sine','Random','Triangle'),r(.8,5),r(.3,.8),'Pitch'),drift=r(.5,1),spread=r(.4,.9),flt=('L',r(900,3800),r(.2,.6))),ch('C',r.go(5.4,3),r(8.6,9.6),r(4,7),osc2_detune=r(-13,13),lfo2=('Triangle',r(.5,4),r(.3,.8),'Pitch'),drift=r(.5,1),spread=r(.4,.9))))
recipe(c,'Ghost Milker,Haunted Udder,Backwards Bill,Uninvited Guest,Attic Noise,Seance',lambda r:(ch('B',r.go(3,6.4),r(6.4,8),r(5,8),attack=r(110,200,0),hold=r(0,120,0),curve=r(.3,.9),up=(r(1,5),r(3,4.4)),fm=r(.1,.6),spread=r(.4,.9)),ch('F',r.go(4,7),r(6.4,7.8),r(5,8),attack=r(120,200,0),curve=r(.4,.9),flt_drive=r(.5,.9),sat=r(.5,.8),clip=r(.2,.5),flt=('B',r(500,2800),r(.6,.88)),flt_env=r(-2.6,3),spread=r(.5,.9))))
recipe(c,'Broken Toy,Glitch in Aisle 5,Error 404,Buffering,Corrupt File,Segmentation Goat',lambda r:(ch(r.pick('A','B','D'),r.go(4,7.4),r(6.8,8.4),r(6,9),sh='On',sh_mode='LFO',sh_amt=r(1.4,3),lfo_speed=r(8,9.8),w=(r.pick('Square','Fold','Saw'),),lfo2=('Random',r(14,60),r(.5,1),'Level')),ch('E',r.go(5,7.6),r(6.4,8),r(5,8),lfo2=('Random',r(10,50),r(.4,1),'FM'),fm=r(.3,.8),spread=r(.3,.8))))
recipe(c,'Fifth Stomach,Methane Leak,Swamp Opera,Digestion,Deep Sea Cow',lambda r:(ch('D',r.go(1.4,3.6),r(8.4,9.4),r(4,7),fm=r(.3,.8),flt=('B',r(260,1100),r(.7,.9)),flt_env=r(-2,2.6),lfo2=('Triangle',r(2,15),r(.4,.9),'Cutoff'),spread=r(.3,.7)),ch('F',r.go(2.4,5),r(8,9.2),r(3,6),flt_drive=r(.5,.9),sat=r(.5,.8),clip=r(.2,.5),flt=('B',r(200,900),r(.75,.92)),lfo2=('Random',r(4,18),r(.4,.9),'Cutoff'),spread=r(.4,.8))))

# ---------------------------------------------------------------- write
src,old=sys.argv[1:3]
have={c:[] for c in CATS}; names=set()
for l in open(old):
    if l.startswith('#') or not l.strip(): continue
    p=l.rstrip('\n').split('|'); have[p[1]].append(l.rstrip('\n')); names.add(p[0])
assert len(names)==60
rows=['# name|category|uses extras|channel 1|channel 2|MILKSHAKE      (values in panel units; written by docs/make_bank.py, the first ones of each old category are from docs/presets_first60.txt)']
for c in CATS:
    rows+=have[c]
    for n,a,b,m in OUT[c]:
        assert n not in names,n; names.add(n); assert len(n)<=20,(n,len(n)); e=int(bool(m) or any((' '+x+'=') in ' '+s for x in EXT for s in (a,b))); rows.append('|'.join([n,c,str(e),a,b]+([m] if m else [])))
    print(c,len(have[c])+len(OUT[c]))
open(src,'w').write('\n'.join(rows)+'\n'); print(len(names))
