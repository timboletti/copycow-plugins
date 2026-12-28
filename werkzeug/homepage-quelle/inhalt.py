LAGER='https://github.com/timboletti/copycow-plugins/releases/download/downloads/'   # eine Veröffentlichung namens downloads, darin alle Installer
W='#ffffff'; S='#111111'
G=[
dict(id='pitch-fork',name='PITCH-FORK',zusatz='PITCH HAPPENS',art='Rhythmic pitch bender',bpm=112,
 kurz='Draw a curve and it bends the pitch in time. From a slight wobble to a full tape stop.',
 lang='Draw a curve and PITCH-FORK bends the pitch exactly that way, in time with your song. CLEAN keeps the timing, TAPE drags speed and pitch along together like an old tape machine. Comes with many presets.',
 lack='#1c7f7c',tinte=[W,W,S],regler=[['RANGE',.55],['RATE',.6],['SMOOTH',.5],['MIX',.9]],taster=[['RANDOM','zufall'],['ON','on']],schalter='SYNC'),
dict(id='pump-house',name='PUMP-HOUSE',zusatz='UDDERLY RHYTHMIC',art='Tempo-synced ducker',bpm=122,
 kurz='Ducks in time with no sidechain cable in sight. Pick a curve, set the rate, let it pump.',
 lang='The classic pumping effect without the detour through a kick track. PUMP-HOUSE follows the beat of your song and pulls the volume along a curve you pick or draw yourself.',
 lack='#565c64',tinte=[W,S,S],regler=[['AMOUNT',.85],['RATE',.3],['SHAPE',.35],['OFFSET',0]],taster=[['RANDOM','zufall'],['ON','on']],schalter='SYNC'),
dict(id='mouhve-over',name='MOUHVE-OVER',zusatz='STOP FIGHTING START MIXING',art='Spectral sidechain ducker',bpm=122,
 kurz='Makes room only where two tracks are really fighting.',
 lang='Kick and bass both want the bottom, voice and synth both want the middle. MOUHVE-OVER listens to one track and turns down only the frequencies that are in its way on the other. Everything else stays put.',
 lack='#1f55a8',tinte=[W,W,S],regler=[['AMOUNT',.85],['ATTACK',.12],['RELEASE',.4],['MIX',1]],taster=[['LISTEN','halt'],['ON','on']],schalter='WIDE'),
dict(id='mouh-saic',name='MOUH-SAIC',zusatz='HARVESTS SOUND INTO GRAINS',art='Granular effect and delay',bpm=100,
 kurz='Harvests your sound, chops it into grains and blows them out as a cloud.',
 lang='MOUH-SAIC takes whatever comes in, chops it into grains and puts it back together: dense or full of holes, in line or scattered, in slow motion or frozen. Watch the harvester in the display do the work. RANDOM rolls the dice and gives the result a name.',
 lack='#c0416f',tinte=[W,W,S],regler=[['SIZE',.42],['DENSITY',.7],['SHAPE',.4],['TIME',.35]],taster=[['RANDOM','zufall'],['ON','on']],schalter='FREEZE'),
dict(id='electric-cowbell',name='ELECTRIC-COWBELL',zusatz='ZAPPEL BEEPLE BLUB BLUB BOINK',art='Percussion synth',bpm=118,
 kurz='Two channels, modelled on a 1979 classic. It zaps, blubs and boinks.',
 lang='Two channels running side by side and one big red button that rolls everything again. No samples, every sound is made live. Comes with many presets.',
 lack='#c98a22',tinte=[S,S,S],regler=[['TUNE',.42],['SWEEP',.6],['DECAY',.45],['WIDTH',.35]],taster=[['HIT 1','hit0'],['HIT 2','hit1']],schalter='LOOP'),
dict(id='filter-farm',name='FILTER-FARM',zusatz='CULTIVATE YOUR GROOVE',art='16-step filter sequencer',bpm=120,
 kurz='Every step gets its own filter setting. Sixteen milk bottles show how far each one is open.',
 lang='Sixteen steps, each with its own filter setting. Skip the muted ones and you get odd bar lengths. And if it all sounds too tidy, there is DRUNK.',
 lack='#4b7d25',tinte=[W,W,S],regler=[['CUTOFF',.4],['RESO',.65],['RATE',.5],['MIX',1]],taster=[['RANDOM','zufall'],['ON','on']],schalter='DRUNK'),
dict(id='mooseq',name='MOOSEQ',zusatz='FEED THE PATTERN',art='Generative arpeggiator',bpm=116,
 kurz='It has a mind of its own. You feed it notes, it makes patterns.',
 lang='Hold a chord and MOOSEQ plays it as a pattern. If you want order, it walks step by step. If you want surprises, let the marbles roll: MARBLES adds chance, but only with notes you allow.',
 lack='#c4bca6',tinte=[S,S,S],regler=[['RATE',.5],['GATE',.4],['CHANCE',.85],['SWING',.15]],taster=[['MARBLES','b0'],['HOLD','on']],schalter='SYNC'),
dict(id='nose-ring',name='NOSE-RING',zusatz='RING MY BULL',art='Resonator',bpm=108,
 kurz='Turns whatever you send in into strings, tubes and bells. Also comes as a synth.',
 lang='One knock is enough and NOSE-RING sounds like something that does not exist: half string, half tin can. As an effect it makes your tracks ring, as a synth you play it directly.',
 lack='#734dab',tinte=[W,W,S],regler=[['STRUCTURE',.3],['BRIGHT',.55],['DAMPING',.35],['POSITION',.4]],taster=[['RANDOM','zufall'],['ON','on']],schalter='DRUNK'),
dict(id='graze',name='GRAZE',zusatz='LET THE BEAT WANDER',art='Drum pattern generator',bpm=120,
 kurz='A cow walks across the meadow and the beat walks with it.',
 lang='Six grooves lie on the meadow, from techno to cumbia. The beat is a blend of whatever is near the cow. Drag it around or let it wander. GRAZE plays its own sounds or sends MIDI to your Drum Rack.',
 lack='#4f9cc0',tinte=[S,S,S],regler=[['KICK',.7],['SNARE',.6],['HATS',.55],['PERC',.4],['BELL',.35],['CHAOS',.12],['SWING',.15],['DRUNK',.3],['STEPS',1],['HUMAN',.2],['RANGE',.55],['SPEED',.45],['LOOP',0]],taster=[],schalter='EUCLID'),
]
G+=[
dict(id='fat-cow',name='FAT-COW',zusatz='FULL FAT DISTORTION',art='Distortion',bpm=140,
 kurz='Made for bass music. One huge FAT knob, and a calf, a cow or a bull behind it.',
 lang='Turn up FAT and it gets fat. Behind that one knob sit five kinds of distortion and three animals: CALF is soft, COW is strong, BULL is brutal. The sub stays clean underneath. Comes with many presets.',
 lack='#c76933',tinte=[S,S,S],regler=[['FAT',.6],['TILT',.5],['TONE',.6],['MIX',1]],taster=[['RANDOM','zufall'],['ON','on']],schalter='BULL'),
dict(id='mad-cow',name='MAD-COW',zusatz='UDDER DESTRUCTION',art='Multi-effect pedal board',bpm=140,
 kurz='Six pedals in a row for wrecking bass sounds. Swap them, stack them, go mad.',
 lang='A pedal board for bad ideas: ring modulator, smear, bit crusher, vowel filter and a tuned comb, on six slots in any order you like. MAD turns all of them up at once. Comes with many presets.',
 lack='#aeb24c',tinte=[S,S,S],regler=[['RING',.35],['CRUSH',.3],['MOO',.6],['ZAP',.25]],taster=[['RANDOM','zufall'],['ON','on']],schalter='MAD'),
dict(id='ochs',name='OCHS',zusatz='EIGHT STOMACHS NO SYNC',art='LFO bank',bpm=110,
 kurz='Eight LFOs that never quite line up. Click MAP, click any knob in Live, and it moves.',
 lang='Eight linked LFOs, each slower than the one before. LFO 8 runs about 76 times slower than LFO 1. Hook them up to any knob in Ableton Live and your set starts chewing on its own.',
 lack='#6ea1b4',tinte=[S,S,S],regler=[['RATE',.45],['DRIFT',.65],['DEPTH',.75],['BASE',.45]],taster=[['RANDOM','zufall'],['ON','on']],schalter='HOLD'),
]
HINWEIS={'electric-cowbell':'PRESS HIT 1','mooseq':'PRESS HOLD FOR SOUND'}
VER={'pitch-fork': '1.10.1', 'electric-cowbell': '2.2.1', 'mouh-saic': '1.7.2', 'mad-cow': '1.2.4', 'fat-cow': '1.1.3', 'graze': '2.0.0', 'filter-farm': '1.8.0', 'mooseq': '1.1.0', 'nose-ring': '1.10.1', 'pump-house': '0.7.1', 'mouhve-over': '0.7.3', 'tri-moo': '1.2.0', 'hay-wire': '1.0.1'}
# Google Drive, Ordner COPYCOW PLUGINS. Die Kennung bleibt gleich, solange die Datei dort nur überschrieben wird.
DRIVE={'electric-cowbell':'13i0m3ZpNFGloKoBd0Nhm8jU30K_wwQpK','fat-cow':'1tfBPWYyrzQqk8PQQ8JGg1I6oAgJO-lhu','filter-farm':'15F0wlImYOj6CPhRg1xrbxSD6fzsrRSB4','graze':'1IJAF8YE7xo_UVfaNG2Hv3U7puKTaOyZY','hay-wire':'1YF8O3ho5IJuBlhlAAelFcmO8tkUuehIR','mad-cow':'15m4dsq6TuSZ6eSy_GWwgKDs3_2KEjBg1','mooseq':'1DLdjhsNnvVfaBNv8qUHdGN-9uX64LhX5','mouh-saic':'1p7WavWMk_rCLMwkwg9Lyh27TE9gFHvvh','mouhve-over':'1h3ZBL49_NovLhqVOySzqSUfkhLE8GwZ2','nose-ring':'1GAim0q6OMUTBJ9CXJWUkofqdfprinto9','pitch-fork':'13cZxbUEjmR3JWYSl-Ooh8KvhJE76ihhd','pump-house':'194vS9pJqzHKOhIA40590x6J2jiJIkcHu','tri-moo':'1tLeFhajfFpcRwQo1F-dYw9jM8FRNEOxO','ochs':'1aTfabA1DAVOfo_ElvmAJIpwjjODdL5Ll'}
VER['ochs']='1.2.0'; VER['milk-bar']='1.0.0'; VER.update({'cow-lapse':'1.0.0','cow-rus':'1.0.0','deja-moo':'1.0.0','herd-again':'1.1.0','electric-cowbell':'2.3.0','fat-cow':'1.3.0','filter-farm':'1.9.0','graze':'2.1.0','mad-cow':'1.3.0','pitch-fork':'1.11.0'}); DRIVE.update({'cow-lapse':'1kwV5otU_TH2abNY3dKpT1NzRAUM5Tist','cow-rus':'1UnEz_2mzhvqy55KqBKMbjJwOeGcT8VcQ','deja-moo':'1Gqa44E3stDXvLCx4l7dR4sqIkROA-avR','herd-again':'1oGZM2lp9VBCJCQ1qVYAoGpI3YygIRCne'}); VER['milky-way']='1.0.1'; VER['rumi-nate']='1.1.0'; DRIVE['milky-way']='1nysih6e_r7Mw_m4ORbUn5JRve71MYlHT'; DRIVE['rumi-nate']='1xQH-t6PRGskD40k7TXnH1uxxe7g9Ndws'; DRIVE['milk-bar']='1xcYN0ckvtb7av8FJaeYr0l1L0w2fwpuE'
DL={k:(VER[k],'https://drive.google.com/uc?export=download&id='+v) for k,v in DRIVE.items()}
FORMAT={'cow-lapse':'VST3','cow-rus':'VST3','deja-moo':'VST3','herd-again':'VST3','milky-way':'VST3','rumi-nate':'VST3','milk-bar':'Ableton Live with Max for Live','tri-moo':'VST3','mooseq':'VST3','nose-ring':'VST3','fat-cow':'VST3','mad-cow':'VST3','ochs':'Ableton Live with Max for Live'}
P420='Many presets'; MS='MILK-SHAKE with eight modulators'
MEHR={
'pitch-fork':['40 controls instead of a handful','Many presets','CLEAN and TAPE engines','Formant, drive, stereo and its own LFO',MS],
'pump-house':['Curves you can draw and bend yourself','Many presets','LOW CUT and HIGH CUT, so only the bass pumps if you like','A pump and a milk can that show the level','No latency'],
'mouhve-over':['Listens to a real sidechain track','32 bands, shown as fence posts','PROTECT keeps a range untouched','AUTO GAIN evens out the level','Many presets'],
'mouh-saic':['FREAK SHOW: flip, hop, hiccup, drool, wander, moo','A delay and beat slicer mode','Pitch scales and four kinds of MILK','Many presets',MS],
'electric-cowbell':['Two full channels, each with its own screen and knobs','Many presets','A randomizer that keeps what you like, with 200 undo steps','An oscillator mixer with five waveforms, FM and noise',MS],
'filter-farm':['Resonance, drive, chance, gate and type for every step','Two patterns, A and B, and a MORPH knob','SKIP MUTED for odd bar lengths','Sixteen milk bottles that show the cutoff','Many presets and '+MS],
'mooseq':['Velocity, length and chance for every step','Eleven ways to play your chord','MARBLE mode with MEMORY','KEEP turns the round you just heard into a pattern',MS],
'nose-ring':['An effect and a playable synth in one','Six modes from bells to strings to FM','Up to four notes at once','A bull whose nose ring is the resonator','Many presets and '+MS],
'graze':['Many presets','Sends MIDI to your own drum sounds','Drag four bars out as a MIDI clip','Shift, lock or mute single lanes and steps',MS],
'fat-cow':['Five kinds: FOLD, DIODE, TAPE, OCTAVE, GLUE','Three bands, each with its own FAT','SUB KEEP leaves the low end clean','AUTO GAIN, so louder does not fool you','Many presets and '+MS],
'mad-cow':['Six slots, five effects, any order','SMEAR and DIRT on top','Locks that protect a pedal from RANDOM','SUB KEEP leaves the low end alone','Many presets and '+MS],
'ochs':['Eight slots, each hooked up to any knob in Live','24 sources: LFOs, mixes, triggers, random','DEPTH and BASE for every slot','A small and a full view'],
}
MSM=('MILK-SHAKE',[('MOD','Opens the drawer with eight modulators'),('MAP, then a knob','Hooks the modulator up to that knob. Hold Shift to add more'),('SHAPE and TIMING','Click them in the display to change them'),('DEPTH','Middle does nothing, left runs backwards'),('GRID','One modulator, many targets')])
A={
'pitch-fork':dict(start=['Drop PITCH-FORK on a track as an effect. Something with a clear pitch works best: bass, vocals, chords.','Click the preset name in the display and pick one of the many presets.','Turn up RANGE, then drag the curve in the display.'],
 teile=[('THE CURVE',[('Double-click','Adds or removes a point'),('Drag a line','Bends the curve'),('Right-click','Step, flip, mirror'),('Hold Alt','Ignores the grid'),('DRAW and STEPS','Draw freely or paint steps'),('FIELDS','The landscape behind the curve: OFF, CALM or LIVELY')]),
 ('KNOBS',[('RANGE','How far the curve reaches, up to 48 semitones up or down'),('DEPTH','Strength of the curve. Negative turns it upside down'),('RATE','Length of one pass. Note values with SYNC, hertz without'),('MUTATE','Warps timing, intensity, steps and direction bit by bit'),('FORMANT','Makes the voice bigger or smaller, the note stays'),('DRIVE','Tube saturation on the bent signal only'),('SCALE SNAP','Snaps to intervals, counted from the original note'),('FREEZE','Holds the curve right where it is')]),
 ('QUALITY',[('Low Latency, 12 ms','For playing live and single notes'),('Balanced, 26 ms','The default for drums, bass and vocals'),('High Quality, 242 ms','For chords and full mixes, mixing only')]),MSM],
 tipp='Tape stop: choose TAPE and set RANGE to 36 or more. The tape slows down from minus 24 semitones and stands still at minus 36.'),
'pump-house':dict(start=['Drop PUMP-HOUSE on any track.','Press play. That is it, no sidechain needed.','Pick a shape in the display or press RANDOM.'],
 teile=[('KNOBS',[('AMOUNT','How far the volume drops. 50 % is 12 dB, 100 % is silence'),('SKEW','Pushes the curve to the start or the end'),('RATE','Four bars to 1/32, or free in hertz'),('PHASE','Shifts the curve. 50 % ducks on the off-beats'),('SMOOTH','Rounds hard edges. Turn it up if it clicks'),('LOW CUT, HIGH CUT','Only what lies between them gets ducked'),('OUTPUT','Output level')]),
 ('DISPLAY',[('Drag a point','Changes the curve. Hold Shift to ignore the grid'),('Double-click','Adds or removes a point'),('The milk can','Full means unchanged, empty means silence'),('PUMP / CUTS','Switches between the pump and the spectrum')]),
 ('SWITCHES',[('SYNC / FREE','Follow the song or run at its own speed'),('RANDOM','Rolls a new rhythm and gives it a name')])],
 tipp='Set HIGH CUT to 160 Hz and only the bass pumps.'),
'mouhve-over':dict(start=['Drop MOUHVE-OVER on the track that should make room, for example the bass.','Open the little triangle on the left of the device and switch on Sidechain.','Choose the track that needs the room, for example the kick.'],
 teile=[('KNOBS',[('AMOUNT','How deep it ducks, up to 30 dB'),('ATTACK','How fast it steps aside'),('RELEASE','How fast it comes back'),('LOW CUT, HIGH CUT','Nothing below or above gets ducked'),('MIX','Ducked against untouched signal'),('OUTPUT','Output level')]),
 ('DISPLAY',[('Bright line','The sidechain'),('The fence','32 posts. They sink and turn pink where it ducks'),('Yellow handles','LOW CUT and HIGH CUT, drag them'),('Pink handles','The PROTECT range')]),
 ('SWITCHES',[('PROTECT','Keeps one frequency range out of it'),('AUTO GAIN','Slowly makes up for the lost level, 6 dB at most')])],
 tipp='It is made for mixing: 43 ms of latency, and Ableton makes up for it.'),
'mouh-saic':dict(start=['Drop MOUH-SAIC on an audio track and press play.','Pick one of the many presets at the top left of the display.','Press RANDOM until you like something. SAVE keeps it.'],
 teile=[('GRAINS',[('DENSITY','Left a steady stream, right a random cloud, silence in the middle'),('SIZE','Length of the grains. In the left third they play backwards'),('TIME','Where the grains come from: left just now, right long ago'),('SHAPE','Hard, plucked, soft or swelling'),('PITCH and SCALE','Up to two octaves up or down, snapped to a scale if you like'),('TRIGGER','Free, in sync, or on every hit in the input'),('FREEZE','Stops recording and keeps chewing on what is there'),('MILK','Fresh, Condensed, Tape or Sour: from clean to 8 bit')]),
 ('FREAK SHOW',[('FREAK','Master for the whole section'),('FLIP','Grains play backwards'),('HOP','Jumps by octaves, fifths or fourths'),('HICCUP','Grains get stuck and repeat'),('DROOL','Every grain slides in pitch'),('WANDER','Everything slowly drifts around'),('MOO','A vowel filter that opens and closes like a cow')]),
 ('RANDOMIZER',[('SUBTLE, FULL, FREAKY','A little, all new, no mercy'),('KEEP THESE AS THEY ARE','Protects single parts from RANDOM'),('UNDO','Takes back the last roll')]),MSM],
 tipp='Flip the MODE lever up and the grains turn into an echo and beat slicer.'),
'electric-cowbell':dict(start=['Drop ELECTRIC-COWBELL on a MIDI track. It is an instrument.','Play a key or click HIT.','Press RANDOM. If you hate it, UNDO goes back up to 200 steps.'],
 teile=[('PLAYING',[('HIT','Triggers the channel by hand'),('Small red buttons','Which channels the keys play. One always stays lit'),('CH 1 and CH 2','Switches a channel on or off'),('KEYS','Set to DRUMS + KEYS, C1 plays channel 1, D1 channel 2 and C#1 both')]),
 ('SOUND PER CHANNEL',[('OSC MODE','Six circuits, A to F'),('TUNE, DECAY, WIDTH','Pitch, tail and filter'),('SWEEP','Pitch rushes up or down, set with SPEED and RANGE'),('LFO and S/H','Makes the sound wobble or jump'),('MIXER','Waveform, balance, detune, FM and noise'),('The cowbells','One per channel. They swing when the channel is hit')]),
 ('ROLLING THE DICE',[('RANDOM','Rolls a new sound and makes up a name'),('1, 1+2, 2','Which channels get rolled'),('RANDOM TYPE','Any sound, or a kind such as kick, tom or laser'),('AMOUNT','Left for small changes, right for a new sound, far right for chaos'),('KEEP','What is lit stays as it is'),('SAVE','Saves the result under its made-up name')]),MSM],
 tipp='Hold Shift to turn a knob more finely. Double-click a knob to type a value.'),
'filter-farm':dict(start=['Drop FILTER-FARM on an audio track or behind an instrument.','Press play.','Click the preset name and pick one.'],
 teile=[('THE 16 STEPS',[('Click a number','Switches the step on or mutes it'),('Drag','Changes a value, sideways paints across steps'),('CUTOFF, RESONANCE, DRIVE','The filter sound of each step'),('PROBAB. and GATE','How often it plays and how long it stays open'),('TYPE','Lowpass, highpass, bandpass, notch or ladder')]),
 ('PATTERN',[('RANDOMIZE','Rolls a new pattern and a name'),('AMOUNT','100 % is all new, less only changes it a bit'),('SKIP MUTED','Muted steps do not count. 16 steps with 3 muted run as 13'),('MORPH','Fades from pattern A to pattern B')]),
 ('CLOCK',[('DIRECTION','Forward, reverse, ping pong, random or drunk'),('HOST SYNC','Follow the song or run free'),('SWING and LENGTH','Shuffle and number of steps'),('GLIDE TIME','How slowly one step turns into the next')]),MSM],
 tipp='Look at the bottles: the milk level is the cutoff, RESONANCE makes bubbles and DRIVE turns it into strawberry milk. A muted step is an empty bottle.'),
'mooseq':dict(start=['Load MOOSEQ on MIDI track A. It makes no sound itself, it sends notes.','Put your synth on MIDI track B. Under “MIDI From” choose track A, then CC MOOSEQ below it.','Set Monitor on track B to In, press play and hold a chord on track A.'],
 teile=[('DISPLAY',[('NOTE','Click to set or remove a note, drag to paint. The rows are the notes of your chord'),('VELOCITY, LENGTH, CHANCE','One bar per step'),('Click a number','Locks the step against marbles and RANDOM'),('HOLD','The chord keeps going until you play a new one')]),
 ('KNOBS',[('ARP','The order of the notes: DRAWN, UP, DOWN, OUT IN, THUMB, DICE and more'),('RATE and GATE','Speed and length of the notes'),('SWING','Delays every second step'),('WILD','How many steps the marbles take over'),('MEMORY','How much of the last round comes back')]),
 ('BUTTONS',[('FIX / MARBLE','Play your pattern or let the marbles roll'),('SKIP MUTED','Empty steps are skipped instead of played as a rest'),('KEEP','Turns the round you just heard into a new pattern'),('RANDOM','New pattern, new name')]),MSM],
 tipp='The marbles only pick notes from your chord, so it never sounds wrong.'),
'nose-ring':dict(start=['As an effect, drop CC NOSE-RING on a drum track and press play.','As a synth, drop CC NOSE-RING SYNTH on a MIDI track and play.','Or just click the bull’s nose ring.'],
 teile=[('MODES',[('MODAL','Bells, bars, wood, metal'),('SYMPATHY','Strings that ring along, like on a sitar'),('STRING','A single string'),('FM','A digital FM voice'),('CHORDS','Strings tuned to chords'),('STRING+VERB','A string with reverb')]),
 ('KNOBS',[('TUNE','The root note'),('STRUCTURE','The character of the body, different in every mode'),('BRIGHT','Dull or open'),('DAMPING','Left short and dry, right very long'),('POSITION','Where it gets struck'),('AUTO','Plucks by itself, in time'),('DRUNK','Every hit sounds a bit different'),('STONED','Notes sink while they ring, darker and longer'),('SPACED OUT','Echoes in time that swap sides and climb by octaves')]),
 ('SWITCHES',[('SOURCE','INPUT: the sound itself excites the ring. PLUCK: every hit triggers one clean pluck'),('PLUCK','Plucks once by hand'),('MIDI','In the display. HIT: notes tune the ring and strike it. TUNE: notes only tune it'),('AUTO GAIN','In the display of the effect, next to SAVE. Keeps it about as loud as your dry signal'),('BULL','In the display. Off: you see the overtones instead of the bull')]),MSM],
 tipp='Keep an eye on the bull. Every knob changes something about him.'),
'graze':dict(start=['Drop GRAZE on a MIDI track and press play. SOUND in the display is already on.','Drag the cow across the meadow. The beat is a blend of whatever is close.','Press WANDER and listen to it walk on its own.'],
 teile=[('PLAYING YOUR OWN DRUM RACK',[('Track A','GRAZE. Click SOUND in the display until it says MIDI'),('Track B','Your Drum Rack. Under “MIDI From” choose track A, then CC GRAZE below it'),('Monitor on track B','Set it to In, then press play'),('Notes','Kick C1, snare D1, hats F#1, perc C#1, bell D#2')]),
 ('KNOBS AND BUTTONS',[('KICK to BELL','How busy each lane is'),('LED next to the knob','Lane on or off'),('FILL','More of everything while you hold it'),('RANGE, SPEED, DRUNK','How far, how fast and how wobbly the cow walks'),('LOOP','Back home after this many bars'),('EUCLID','Spreads the hits evenly instead of using the grooves')]),
 ('TAKING IT FURTHER',[('Click a step','Always on, always off, back to automatic'),('Drag a lane sideways','SHIFT: moves the pattern of that lane'),('DRAG MIDI','Drag it into a clip slot to get four bars')]),MSM],
 tipp='Double-click resets a knob. Hold Shift to turn it more finely.'),
'fat-cow':dict(start=['Drop FAT-COW on a bass or drum track.','Turn up FAT.','Choose CALF, COW or BULL.'],
 teile=[('THE SOUND',[('FAT','The one big knob'),('FOLD, DIODE, TAPE, OCTAVE, GLUE','The kind of distortion, in the display'),('CALF, COW, BULL','Soft, strong, brutal'),('TILT','What gets distorted: lows on the left, highs on the right'),('BIAS','Lopsided distortion, good for growls'),('TONE','Makes the distorted sound darker or brighter')]),
 ('KEEPING CONTROL',[('SUB KEEP','Everything below this frequency stays clean'),('AUTO GAIN','Keeps the loudness the same'),('MIX and OUT','Amount and level'),('RANDOM','Rolls a new sound, the sub stays protected')]),
 ('3 BANDS',[('LOW, MID, HIGH','Each gets its own FAT, kind and animal'),('Click a band','Then turn the knobs for it'),('Drag the numbers','Moves the borders between the bands')]),MSM],
 tipp='Double-click resets a knob. Hold Shift to turn it more finely.'),
'mad-cow':dict(start=['Drop MAD-COW on a bass or drum track.','Click the preset name and pick one, or press RANDOM.','Turn up MAD.'],
 teile=[('THE PEDALS',[('RING','Ring modulator: wobbles, clangs, rings like a bell'),('SMEAR','Blurs the attacks, from soft to laser'),('CRUSH','Less resolution, strange overtones'),('MOO','Vowel filter from OO to EE'),('ZAP','A tuned comb, from metal to string')]),
 ('ON EVERY PEDAL',[('AMOUNT','At 0 the sound passes through untouched'),('The smaller knob','Sets the character'),('Lit button','Pedal on or off')]),
 ('IN THE DISPLAY',[('Drag a wave sideways','Moves the pedal to another slot'),('Click a name','Swaps the effect. You can use one more than once'),('The lock','RANDOM leaves this pedal alone')]),
 ('THE BOTTOM ROW',[('MAD','Turns all pedals up or down together'),('DIRT','Distortion at the end of the chain'),('SUB KEEP','Everything below this frequency stays untouched'),('MIX and OUT','For the whole thing')]),MSM],
 tipp='Same pedals, new order, different monster. Swapping is half the fun.'),
'ochs':dict(start=['Drag COPYCOW OCHS.amxd onto a MIDI track in Ableton Live, in front of the instrument.','Press MAP in one of the slots.','Click any knob in Live. It moves now.'],
 teile=[('FOR EVERYTHING',[('RATE','Speed of LFO 1. The other seven follow, each one slower'),('DRIFT','One LFO speeds all eight up and slows them down'),('BY','Which LFO does the drifting'),('HOLD','Stops all LFOs until you press it again'),('RANDOM','Rolls speed, drift and sources. Your mappings stay')]),
 ('IN EVERY SLOT',[('Click the curve name','Chooses one of 24 sources'),('DEPTH','How far the knob moves. Negative flips the curve'),('BASE','The point it swings around'),('MAP','Connects and disconnects')]),
 ('THE SOURCES',[('LFO 1 to 8','Triangles that swing around BASE'),('RECT','Only moves in one direction'),('MAX and MIN','The higher or lower of two LFOs'),('TRIG','A short pulse when an LFO starts again'),('RND','Random steps from four LFOs')])],
 tipp='You need Ableton Live Suite, or Live Standard with Max for Live. There is no installer, just drag the file in.'),
}
# Geräte ohne Online-Demo: statt des spielbaren Geräts steht dort das echte Bild
G+=[
dict(id='tri-moo',name='TRI-MOO',zusatz='THREE IS A HERD',art='Three-voice synth',bpm=120,ohne=1,
 kurz='A bull, a cow and a calf. Three voices with 24 sounds each, played from your keys.',
 lang='The bull takes the low notes, the cow the middle and the calf the high ones. Play them all at once, each on its own keys, or one after the other. Comes with many presets.',
 lack='#4f9b7c',tinte=[S,W,S],regler=[],taster=[],schalter=''),
dict(id='hay-wire',name='HAY-WIRE',zusatz='HOP TILL YOU DROP',art='Melody sequencer',bpm=120,ohne=1,
 kurz='A cow hops across eight haystacks. The height is the note, the hops are the repeats.',
 lang='HAY-WIRE makes up melodies and bass lines. How high a stack is sets the note, how often the cow hops on it sets how many times it repeats. Odd, groovy lengths come almost by themselves. It has a sound of its own, or plays your synth over MIDI.',
 lack='#6b3f2f',tinte=[W,S,S],regler=[],taster=[],schalter='')]
MEHR['tri-moo']=['24 sounds for each voice','Keys in the display that show who plays what','STACK, SPLIT or PASS: how the three play together','Loads your own DX7 banks','Many presets and '+MS]
MEHR['hay-wire']=['Many presets','DRUNK, STONED and SPACED OUT, to be mixed freely','Four sounds of its own: PLUCK, BASS, KEYS and BELL','A clean view without cows, just the notes','Same spot in the song, same melody, every time','Drag it into a clip as MIDI','Ten steps of the scale on every stack']
A['tri-moo']=dict(start=['Drop CC TRI-MOO on a MIDI track and play. Low keys are the bull, the middle is the cow, from C4 up it is the calf.','Click the preset name and pick one, or press RANDOM.','Try STACK, SPLIT and PASS. They decide which animal plays your keys.'],
 teile=[('EACH ANIMAL',[('SOUND','One of 24 sounds. You can also click the sound in the display'),('HARMO, TIMBRE, MORPH','The three sound knobs. They do something else with every sound'),('ATTACK','Fades each note in, for pads and soft starts. Fully left is off'),('DECAY','Length. Fully right, the note holds as long as the key'),('TUNE','Pitch in semitones'),('BLEND','Fades to a second version of the sound, a different one for each'),('LEVEL and PAN','How loud and where'),('ON','Wakes the animal up or sends it to sleep'),('LOCK','In the display. Protects this animal from RANDOM'),('COWS','The slider in the display. Shows or hides the animals')]),
 ('TOGETHER',[('STACK','Every key wakes all three, an octave apart'),('SPLIT','Low keys are the bull, the middle is the cow, high keys are the calf. Chords are spread across them'),('PASS','They take turns, one note each'),('FILTER, DRIVE, WIDE','For the whole herd. The lows stay in the middle'),('CHASE','Every hit of the bull ducks the cow and the calf, with a knob for each'),('MASTER','Overall volume. Double-click is 0 dB, fully right is 6 dB more. The meter shows left and right. If it hits red, turn it down')]),
 ('DX7 BANKS',[('FM6 BASS, KEYS and BELL','32 sounds each, on HARMO'),('Your own bank','Drop a .syx file with 32 sounds on the display')]),MSM],
 tipp='Presets and RANDOM leave STACK, SPLIT, PASS and MASTER alone, so you can try sounds while you play.')
A['hay-wire']=dict(start=['Drop CC HAY-WIRE on a MIDI track and press play. It has sounds of its own, click the one in the display to try the others.','Drag the haystacks up and down, or drag across them to paint a melody.','Press RANDOM. Then turn up HAYWIRE.'],
 teile=[('PLAYING YOUR OWN SYNTH',[('Track A','HAY-WIRE. Click the sound in the display until it says MIDI'),('Track B','Your synth. Under “MIDI From” choose track A, then CC HAY-WIRE below it'),('Monitor on track B','Set it to In, then press play'),('DRAG MIDI','Or drag the melody straight into a clip slot'),('Notes on track A','Move the whole melody. C3 leaves it as it is')]),
 ('THE HAYSTACKS',[('NOTE','The note of the stack, or drag it in the display'),('HOPS','How often the cow hops there, 1 to 8'),('Hoofprints','Click one: normal, loud or silent'),('HOLD','Joins the hops into one long note'),('SKIP','The cow leaves this stack out')]),
 ('PATH and TIME',[('ROUTE', 'The order the stacks are played in: onward, backward, there and back, zigzag or every third'),('HOME', 'Starts the melody over every 1, 2, 4 or 8 bars. Fully left it never does'),('SPEED', 'How long one hop lasts. Left is slow, right is fast'),('LENGTH', 'How long each note rings'),('SWING', 'Pushes every second hop later. Fully left is straight')]),
 ('MOOD, PLAY and OUT',[('DRUNK','Stumbles around the beat and hits a wrong neighbour now and then'),('STONED','Hangs behind the beat and forgets hops'),('SPACED OUT','Sends three quieter notes after each one, up to two octaves higher'),('HAYWIRE','Sends the cow to other stacks and makes all three moods stronger. Your melody stays as it is'),('RUN', 'Down it plays along with the song, up it stays silent'),('RANDOM', 'Rolls a new melody with new hops, moods and chance. The sound stays as it is'),('MASTER','How loud the built-in sound is. Your MIDI notes stay as they are')]),
 ('THE DISPLAY',[('Sound', 'PLUCK, BASS, KEYS or BELL. Presets bring their own. MIDI is silent and only plays your synth'),('Cow or blocks', 'The two icons at the top right switch between the cow and plain notes. The sound never changes'),('Hover', 'Rest the mouse on anything and it tells you what you will hear')])],
 tipp='Switch on all three moods, turn HAYWIRE up and drag the best four bars out as MIDI.')
G+=[dict(id='milk-bar',name='MILK-BAR',zusatz='SERVES THE WHOLE HERD',art='Eight modulators',bpm=120,ohne=1,
 kurz='MILK-SHAKE as a device of its own. It moves any knob in Ableton Live.',
 lang='You know MILK-SHAKE, the drawer in our plugins? This is the same idea for all of Ableton Live. Eight modulators, ten shapes, and every knob in your set can be a target. Press MAP, click a knob, and it starts to move.',
 lack='#b5667c',tinte=[S,S,S],regler=[],taster=[],schalter='')]
MEHR['milk-bar']=['Up to twelve knobs at the same time','Ten shapes, in time with the song or free','HIT, VELO and DICE react to the notes you play','GRID shows all modulators and targets in one table','A small and a full view']
A['milk-bar']=dict(start=['Drag CC MILK-BAR.amxd onto a MIDI track in Ableton Live, in front of the instrument.','Press MAP on one of the modulators. CLICK A KNOB blinks in the display.','Click any knob in Live. It moves now.'],
 teile=[('ON EVERY MODULATOR',[('The curve','Click it to choose a shape'),('SYNC','Click it to switch between song time and FREE'),('MAP','Picks the main target'),('+','Adds one more target'),('Name of the target','Choose another one or let go of the knob. Drag it to move BASE, the point it rests at'),('RATE and DEPTH','Speed and strength. Negative turns the shape upside down')]),
 ('THE SHAPES',[('SINE to SQUARE','Steady movements'),('RANDOM and WANDER','Jump to new values or glide between them'),('HIT','Jumps up on every note and fades'),('VELO','Like HIT, but as strong as you play'),('DICE','A new value on every note')]),
 ('FOR EVERYTHING',[('SHAKE','Strength of all modulators together, up to 200 %'),('HIT','Triggers HIT, VELO and DICE by hand'),('RANDOM','New shapes, speeds and strengths. Your mappings stay'),('CLEAR','Sets all strengths to 0'),('NEXT RATE, NEXT DEPTH','Let one modulator move the next one')])],
 tipp='Live allows only one device for each knob, so OCHS and MILK-BAR cannot move the same one. A mapped knob cannot be turned by hand.')
G+=[
dict(id='milky-way',name='MILKY-WAY',zusatz='PADS FROM OUTER GRASS',art='Pad synth',bpm=100,ohne=1,
 kurz='Hold a chord and a herd of cows drifts through space. Eight voices, bowed, blown and struck.',
 lang='A synth for wide, slow sounds. Pick what rings: a tone, a string, a whole chord or something dark. Then bow it, blow it or hit it, all three at once if you like. Every note you hold is one more cow in the sky. And yes, the pad can moo.',
 lack='#7d95a5',tinte=[S,S,S],regler=[],taster=[],schalter=''),
dict(id='rumi-nate',name='RUMI-NATE',zusatz='FOUR STOMACHS NO HURRY',art='Reverb',bpm=100,ohne=1,
 kurz='A reverb that is digested. Four stomachs, four rooms, from deep space to spring.',
 lang='Your sound goes in at the front and passes through one of four stomachs: deep space, spring, plate or 70s digital. HOLD IT IN freezes the tail while you keep playing on top. If you leave the cow alone for a while, she lies down.',
 lack='#5e2a48',tinte=[W,W,S],regler=[],taster=[],schalter='')]
MEHR['milky-way']=['Eight voices, each one a copy of the cow','Bow, blow and strike, mixed freely','Four sounds: TONE, STRING, CHORD, DARK','MOO slowly opens and closes the mouth of the sound','Many presets and '+MS]
MEHR['rumi-nate']=['Four rooms, each with its own character','HOLD IT IN freezes the tail for as long as you like','Seven extras, from CHEW to NIGHT, one knob each','Click the cow and she falls over, and the reverb winds down','Many presets and '+MS]
A['milky-way']=dict(start=['Drop CC MILKY-WAY on a MIDI track and hold a chord.','No keyboard at hand? Click the sky in the display.','Click the preset name and pick one, or press RANDOM.'],
 teile=[('PICK A SOUND FIRST',[('TONE','SHAPE goes from drum to glass, metal and gong'),('STRING','One string. SHAPE makes it stiff and crooked'),('CHORD','Five strings on every key. SHAPE picks the chord'),('DARK','A dark FM voice. SHAPE is the type of filter here'),('BRIGHT and MUTE','Dark or bright, and how fast it dies away'),('COLOR','Where it is bowed and picked up')]),
 ('HOW YOU PLAY IT',[('BOW, AIR, HIT','Bowed, blown or struck. All three run at once'),('TEXTURE','Changes AIR and HIT, from mallets and plucks to rain'),('ATTACK','How slowly BOW and AIR come in. HIT is always instant'),('RELEASE','How long a note stays after you let go')]),
 ('THE COW',[('MOO','The sound moos, slowly, and the notes bend'),('DRIFT','Every cow wanders off a little on her own'),('WIDE','Two slightly detuned copies of each note, left and right'),('SUB','A low note underneath'),('REVERB','From dry to outer space'),('AUTO GAIN','Keeps the loudness steady when you change the sound or roll RANDOM'),('MASTER','Overall volume. The red light means it is too loud'),('SAY MOO','One moo, even without a key'),('HOLD','Notes keep going. Press the same key again to end one')]),MSM],
 tipp='The modulation wheel turns up MOO. Sustain pedal, pitch bend and velocity work, too.')
A['rumi-nate']=dict(start=['Drop CC RUMI-NATE on a track. On a return track, turn DRY/WET all the way to WET.','Pick a stomach with the rotary switch, or click it in the cow.','Play something, then press HOLD IT IN.'],
 teile=[('THE FOUR STOMACHS',[('RUMEN','Deep space, huge and soft'),('RETICULUM','A spring that rattles with every hit'),('OMASUM','A plate, dense and smooth'),('ABOMASUM','Digital reverb from the 70s, grainy and warm')]),
 ('THE MAIN KNOBS',[('DRY/WET','Left is only your signal, right is only reverb'),('BELLY','Size of the room'),('DIGEST','Length of the tail'),('GAS','Density and movement'),('MOOD','Dark to bright'),('LOW CUT and HIGH CUT','Take the lows or the highs out of the reverb only. Both are off by default'),('LEVEL','Volume of everything that comes out. The middle is 0 dB, presets leave it alone'),('HOLD IT IN','Freezes the reverb. What you play next stays dry on top'),('COWS','A small switch in the display. Lets the cows move or stand still')]),
 ('THE EXTRAS',[('CHEW','The reverb comes up once more, in time, quieter and darker'),('BURP','When it gets quiet, the reverb swells up and drops'),('MOO','A vowel filter'),('TAIL FLICK','Swishes the reverb away in time, on the offbeats'),('HICCUP','The reverb gets stuck now and then'),('HERD','Several detuned reverbs, spread wide'),('NIGHT','Reverse reverb that breathes in towards the next beat')]),MSM],
 tipp='TIP THE COW has its own button. It can be automated, so she falls over right before the drop.')
G+=[
dict(id='cow-rus',name='COW-RUS',zusatz='SAY NO TO MONO',art='Stereo widener',bpm=100,ohne=1,
 kurz='A widener that stretches a cow. The wider the sound, the longer she gets.',
 lang='Put it on a synth, press I and turn up WIDTH. A chorus after the Juno-60 and a pair of detuned twins make the sound wide, while MONO SUB keeps the bass in the middle. Hold BOING to squeeze everything to mono, let go and it springs open.',
 lack='#8a78b8',tinte=[S,S,S],regler=[],taster=[],schalter=''),
dict(id='herd-again',name='HERD-AGAIN',zusatz='YOU HERD IT TWICE',art='Dual looping delay',bpm=100,ohne=1,
 kurz='Two delays that loop, bounce and drift away in pitch. With balloons, ping-pong, a moon and a UFO.',
 lang='Four modes, each with a scene of its own, and every echo flies through the picture right when you hear it. PITCH bends the echoes up or down, further with every repeat. Both sides can loop, run backwards or at half speed.',
 lack='#c8b07a',tinte=[S,S,S],regler=[],taster=[],schalter=''),
dict(id='deja-moo',name='DEJA-MOO',zusatz='HEARD THIS BULL BEFORE',art='Digital delay',bpm=100,ohne=1,
 kurz='Every echo is a marble. It decides when it comes, how high it sounds and where it sits.',
 lang='Let it roll new echoes until you hear something you like, then press KEEP IT. The pattern repeats, or plays the same marbles in a different order. Each echo plays the whole hit like a sampler, so pitched echoes stay clean.',
 lack='#93a51e',tinte=[S,S,S],regler=[],taster=[],schalter='')]
G+=[dict(id='cow-lapse',name='COW-LAPSE',zusatz='CONTROLLED BREAKDOWN',art='Loop chopper and glitch effect',bpm=120,ohne=1,
 kurz='Chops up your loop, and the cow with it. What you see falling apart is what you hear.',
 lang='Put it on drums or vocals. It cuts the last bars into up to 32 chops, mixes up their order and bends every single one. Turn it up until it falls apart, then press CATCH to keep what you just heard.',
 lack='#2b2b2e',tinte=[W,W,W],regler=[],taster=[],schalter='')]
MEHR['cow-lapse']=['Seven effects for each chop, and you can stack them','CUT on a grid, on the hits or free by hand','CATCH saves the loop with your project','DRAG OUT pulls it onto a track as audio','Many presets and '+MS]
A['cow-lapse']=dict(start=['Drop CC COW-LAPSE on a drum or vocal track and press play. Reversed and shuffled chops start with the second round.','Turn up SHUFFLE and TWINS, or press RANDOM.','Heard something good? Press CATCH.'],
 teile=[('THE KNOBS',[('STRIPES','2 to 32 chops'),('SHIFT','Slides all cuts, until they sit on the syllables'),('FADE','Softens every cut. Fully left it clicks on purpose'),('SHUFFLE','Mixes up the order'),('TWINS','Chops come twice or more often'),('MUTATE','Changes the loop every round'),('MIX','New order against the old one. The effects stay')]),
 ('THE EFFECTS',[('REPEAT','Stutters. SIZE sets how fine'),('REVERSE','Runs backwards, in one go or in CHUNKS'),('HALF','Half speed. STRETCH sets how long it gets pulled'),('PITCH','TUNE goes 12 semitones up or down'),('STOP','Brakes like a tape. CURVE sets early or late'),('CRUSH','Breaks it. GRIT sets how coarse'),('MUTE','Leaves a gap, or many of them with HOLES')]),
 ('BUTTONS',[('CATCH','Holds the loop. Press again to go back to live'),('RANDOM and BACK','Rolls everything new, or goes one step back'),('FX ON','Takes all effects out or in, the order keeps going'),('DICE and WIPE','Rolls new effects, or removes them all')]),
 ('IN THE DISPLAY',[('The cow','Drag a chop to move it, click it to add the effect'),('The rows','One for each effect. Click or paint'),('The waveform','Pull the edges to loop only a part'),('CUT','GRID is even, HITS follows the sound, FREE is by hand'),('KEEP THE ONE','The first chop stays clean and in its place'),('SORT','Puts all chops back in order'),('DRAG OUT','Pulls the caught loop onto a track')]),MSM],
 tipp='Presets never change a loop you have caught, so you can click through them while it runs.')
MEHR['cow-rus']=['Chorus after the Juno-60, two speeds','TWINS: one copy tuned up on the left, one down on the right','MONO SUB, SAFE and a mono meter against thin mixes','PUNCH leaves drum hits dry and in the middle','Many presets and '+MS]
MEHR['herd-again']=['Four modes: SKY, PONG, MOON and UFO','LOOP, REVERSE and HALF for each side, plus OVERDUB','Tape that follows in pitch, or clean DIGI','Pull the picture to change time, pitch and width','Many presets and '+MS]
MEHR['deja-moo']=['Patterns from 1 to 16 marbles','Pitches that snap to scales, chords and octaves, and glide from one to the next','Click a marble to roll only that one','No latency','Many presets and '+MS]
A['cow-rus']=dict(start=['Drop CC COW-RUS on a synth track.','Press I and turn up WIDTH. The wider, the longer the cow.','Hold BOING for a moment and let go.'],
 teile=[('THE RED BUTTONS',[('I','Slow chorus after the Juno-60'),('II','Faster chorus. Both together shimmer fast'),('TWINS','Two copies, one a little higher on the left, one lower on the right'),('MONO','Lets you listen in mono. Remember to switch it off again')]),
 ('THE KNOBS',[('WIDTH','Width. 100 % leaves it as it is, 0 % is mono. You can also pull the cow'),('DEPTH and RATE','Depth and speed of the chorus'),('DETUNE and DELAY','How far the twins are detuned and how far they lag behind'),('MIX','How much chorus and twins'),('MONO SUB','Everything below this frequency goes to the middle'),('PUNCH','Hits stay dry in the middle, only what follows gets wide'),('DRUNK and DUST','Wobble, noise and worn out tape')]),
 ('IN THE DISPLAY',[('BOING','Hold for mono, let go and it springs open'),('SAFE','Narrows the sound before it gets thin in mono. Yellow means it is working'),('HQ','Best sound, needs more CPU'),('IN MONO','How well the sound survives in mono')]),MSM],
 tipp='BOING can be automated in Ableton. It works well right before a drop.')
A['herd-again']=dict(start=['Drop CC HERD-AGAIN on a track. On a return track, turn MIX all the way up.','Turn MODE and play something.','Turn PITCH away from the middle and listen to the echoes drift off.'],
 teile=[('THE FOUR MODES',[('SKY','Two delays, A on the left, B on the right'),('PONG','The echo bounces from side to side'),('MOON','A runs into B and leaves a long trail'),('UFO','A and B keep swapping, and PITCH is at its strongest')]),
 ('THE KNOBS',[('TIME A and B','Time of each side'),('REPEATS','How many echoes'),('PITCH','Bends the echoes up or down, the later the further'),('SPEED','Left they get faster and faster, right slower and slower'),('DIRT','Worn tape, or bitcrush with DIGI'),('SMEAR','Blurs the later echoes into a pad'),('DUCK','Echoes make room while you play'),('MIX','All the way right is only echoes, nothing dry')]),
 ('BUTTONS AND SWITCHES',[('LOOP','Holds both sides as a loop'),('TAPE STOP','Slows the tape down and starts it again'),('DRUNK, STONED, SPACED OUT','Staggering, darker and later, or backwards and an octave up'),('DIGI','Clean and exact instead of tape')]),
 ('IN THE DISPLAY',[('Drag a side','Outwards for time, up and down for pitch'),('Drag the middle','Outwards for width, up and down for repeats'),('COWS','Off shows only the echoes: one ring each, lit while it sounds'),('LOOP, REVERSE, HALF','For each side on its own'),('OVERDUB','Plays new layers into the loop'),('LAST NOTE','Only the last note before a pause gets echoes'),('SCALE','PITCH snaps to the notes of a scale')]),MSM],
 tipp='Double-click a side of the picture to set PITCH back to steady.')
A['deja-moo']=dict(start=['Drop CC DEJA-MOO on a track. On a return track, turn MIX all the way up.','Turn DEJA MOO to the left and play. Every echo is new.','Heard something good? Press KEEP IT.'],
 teile=[('THE MAIN KNOBS',[('DEJA MOO','Left rolls new echoes, the middle repeats the pattern, right shuffles it'),('TIME','Distance between the echoes'),('SPREAD','How far the pitches scatter. Fully left they stay on the original'),('NOTES','Which notes are allowed: any, scale, chord or octaves'),('KEEP IT','Holds the pattern you just heard. Press again to let go')]),
 ('THE SMALL KNOBS',[('LENGTH','1 to 16 marbles. Odd lengths run against the beat'),('JITTER','From right on the grid to stumbling'),('BIAS','Rather low or rather high echoes'),('GLIDE','Slides from note to note, with any setting of NOTES'),('REPEATS','1 to 14 echoes for each hit'),('TONE','Crystal clear on the left, fewer and fewer bits to the right')]),
 ('IN THE DISPLAY',[('Click a marble','Rolls only this one'),('Click an empty spot','Makes the pattern longer'),('ROLL ALL','Rolls them all'),('SYNC and SCALE','In time with the song, and which scale')]),MSM],
 tipp='Point at any knob and the display tells you what it does.')
HQ=lambda t:('HQ',[('HQ','Button in the display. '+t),('Presets and RANDOM','Leave HQ as it is')])
A['fat-cow']['teile'].append(HQ('Finer sound, with DIODE as a modelled circuit and TAPE as a modelled tape. Needs more CPU'))
A['mad-cow']['teile'].append(HQ('Cleaner DIRT and ZAP. Needs more CPU'))
A['filter-farm']['teile'].append(HQ('Finer sound, and Clean, Warm, Acid and Grit differ much more. Needs more CPU'))
def neu(id,**a): next(g for g in G if g['id']==id).update(a)
neu('graze',lang='The meadow has 64 patches, and each one is a pattern of its own. You choose the four genres in the corners, out of 16. Drag the cow around or let her wander, and the beat goes where she goes. GRAZE plays its own 808 and 909 sounds or sends MIDI to your Drum Rack or a TR-8S.')
MEHR['graze']=['16 genres, four of them on the meadow at a time','Eleven lanes, from kick to ride','808 or 909 sounds, for all lanes or each on its own','A level for every sound, for the MIDI notes too','Sends MIDI to a Drum Rack or a TR-8S','Many presets and '+MS]
A['graze']=dict(start=['Drop CC GRAZE on a MIDI track and press play. SOUND in the display is already on.','Drag the cow across the meadow. The beat changes on the next hit.','Press WANDER and listen to her walk on her own.'],
 teile=[('PLAYING YOUR OWN DRUMS',[('Track A','GRAZE. Click SOUND in the display until it says MIDI'),('Track B','Your Drum Rack. Under “MIDI From” choose track A, then CC GRAZE below it'),('Monitor on track B','Set it to In, then press play'),('TR-8S','Click on until the display says TR-8S. Then send track B to it on channel 10')]),
 ('THE MEADOW',[('A patch','One pattern. Sparse at the top, full at the bottom'),('A genre in the corner','Click it to choose one of 16'),('The darker patches','Border country, where every lane brings its own genre'),('RANGE, SPEED, DRUNK','How far, how fast and how wobbly she walks'),('LOOP','Back home after this many bars'),('Cow or haystacks','The small symbols below the meadow. The second one has no cow, just haystacks. The higher the stack, the more is played there')]),
 ('THE LANES',[('HITS, KICK to RIDE','How busy each lane is. The LED switches it on or off'),('LEVEL','How loud each lane is, MIDI notes too. The middle is normal, far left is off'),('Click a step','Always on, always off, back to automatic'),('Drag a lane sideways','Moves its pattern'),('Right-click a lane','Note, sound, solo and more'),('808/909','Changes the sounds'),('CHAOS, HUMAN, STEPS','Changes every round, small mistakes, shorter patterns'),('EUCLID','Spreads the hits evenly instead of using the grooves'),('FILL','More of everything while you hold it'),('DRAG MIDI','Drag it into a clip slot to get four bars')]),MSM],
 tipp='Some grooves are counted from the Groove MIDI Dataset by Google LLC (CC BY 4.0, edited), others checked against the WaivOps datasets by Patchbanks (CC BY 4.0).')
neu('mooseq',kurz='A herd that sings your chord. You put the food on the belt, and the food decides how.',lang='Every key you hold brings a cow to the fence. On the belt in front of her lies the food: an apple is an octave up, chili is three quick bites, a turnip is one long note. What comes out only ever uses notes from your chord. If it gets too tidy, there is WILD.')
MEHR['mooseq']=['Up to six cows, one for each key','Eight kinds of food, to be mixed on every step','DRUNK, STONED and SPACED OUT','KEEP holds the round you just heard, UNDO goes back','Its own sound or MIDI for your synth','Many presets and '+MS]
A['mooseq']=dict(start=['Drop CC MOOSEQ on a MIDI track and press play. The herd sings a chord of its own until you play a key.','Hold a chord. Every key is a cow, low notes are bulls, high notes are calves.','Pick some food and click it onto the belt.'],
 teile=[('PLAYING YOUR OWN SYNTH',[('Track A','MOOSEQ. Click SOUND in the display until it says MIDI'),('Track B','Your synth. Under “MIDI From” choose track A, then CC MOOSEQ below it'),('Monitor on track B','Set it to In'),('DRAG MIDI','Or drag four bars straight into a clip slot')]),
 ('THE FOOD',[('HAY','A normal note'),('APPLE and PUMPKIN','An octave up, an octave down'),('TURNIP','A long note'),('CHILI','Three quick repeats'),('SALT','Loud'),('MARBLE','A surprise from your chord'),('TROUGH','All cows sing at once'),('Drag food onto a cow','She gets it for two bars on top')]),
 ('THE HERD',[('Drag a cow','Changes the order'),('Click a cow','She falls asleep. Click again to wake her'),('ARP','The way through the herd'),('CLIMB','How many octaves it climbs'),('RATE, GATE, SWING','Speed, length and shuffle'),('SKIP MUTED','Empty places are skipped instead of played as a rest'),('RESTART','Every round begins with the first cow')]),
 ('THE MADNESS',[('WILD','Swaps food on the way and makes the moods stronger'),('MARBLES','Knocks notes to other places in your chord'),('MEMORY','How much of that comes back in the next round'),('DRUNK, STONED, SPACED OUT','Stumbling, forgetful, or with echoes in other octaves'),('KEEP','Holds the round you just heard, nonsense included')]),MSM],
 tipp='The same spot in the song always sounds the same, even with everything turned to WILD. Only food you hand to a cow is live.')
G.append(dict(id='buck-it',name='BUCK-IT',ohne=1,bpm=126,regler=[],taster=[],schalter='',**{'zusatz': 'LOW END TO DIE FOR', 'art': 'Kick drum synth', 'lack': '#24406b', 'tinte': ['#ffffff', '#ffffff', '#111111'], 'kurz': 'One cow, one hoof, eight kick drums. From dry drum skin to a long 808.', 'lang': 'BUCK-IT does one thing: kicks. Turn the big wheel to choose the circuit, from a real drum skin to 909 and 808, then set how hard the cow stomps. The clean ones stay clean, the dirty ones do not. When it fits, drag the finished kick into your project as a WAV.'}))
MEHR['buck-it']=['Eight circuits on one wheel: SKIN, PUNCH, HARD, METAL, RUBBER, DUST, MOO, HOOF', 'RANDOM with its own wheel, from CLEAN to ODD, or SIMILAR to what you have', 'DRAG WAV puts the kick straight into your project', 'KEYS turns it into an 808 bass, overlapping notes glide', 'No latency and up to 16 times oversampling', 'Many presets, most of them clean and tight']
A['buck-it']={'start': ['Drop CC BUCK-IT on a MIDI track. Every note is a kick.', 'Turn the big wheel, or click the preset name and pick one.', 'No clip yet? Click the cow and she stomps.'], 'teile': [('THE CIRCUIT', [('SKIN', 'A real drum, short and dry'), ('PUNCH', 'The tight knock of the 909'), ('HARD', 'Folded and clipped'), ('METAL', 'From dry thud to clang'), ('RUBBER', 'The pitch snaps back and wobbles'), ('DUST', 'Soft start, a bit of tape and crackle'), ('MOO', 'The ringing 808, long and round'), ('HOOF', 'Drier and harder than MOO')]), ('THE KICK ITSELF', [('TUNE', 'The note of the kick. Shift for fine tuning'), ('SWEEP and SNAP', 'How far the pitch falls, and how fast'), ('DECAY and HOLD', 'How long it rings, and how long it stays at full level'), ('CLICK', 'The beater, for small speakers'), ('ATTACK', 'Softens the first hit or makes it harder'), ('SHAPE', 'The character of the circuit, something else in each one')]), ('MAKING IT FAT', [('DRIVE', 'Two transistor stages, from warm to broken'), ('BOOM', 'A resonance on the note of the kick, always in phase'), ('COMP', 'Squeezes a copy and adds it. More is denser and louder'), ('RUMBLE', 'Techno rumble between the kicks. It ducks out of the way'), ('VARY', 'Every hit a little different')]), ('IN THE DISPLAY', [('The two points', 'Left one: SNAP and SWEEP. Right one: DECAY and TUNE'), ('LOW, MID, HIGH', 'A small equalizer. Double click resets a point'), ('KEYS', 'Your notes set the pitch'), ('DRAG WAV', 'Drag it onto a track. The files stay in Music, COPYCOW, BUCK-IT'), ('HQ', '16 times oversampling instead of 8. WAV files always get 16'), ('COW', 'Sends her out if you have no sense of humour')]), ('RANDOM', [('The small wheel', 'What may come up: ANY, CLEAN, TIGHT, DEEP, DRUM, DIRTY, ODD'), ('SIMILAR', 'A variation of the kick you have'), ('The red button', 'Rolls')])], 'tipp': 'Point at any knob and it tells you what you will hear.'}
VER['buck-it']='1.0.0'; DRIVE['buck-it']='1npBH9KHquf56gNmB5Gqn8m-6ChaDMwxG'; DL['buck-it']=(VER['buck-it'],'https://drive.google.com/uc?export=download&id='+DRIVE['buck-it']); FORMAT['buck-it']='VST3'
# Zusammengehörige Geräte. Bestimmt die Reihenfolge in der Liste, in der Herde und beim Blättern.
GRUPPEN=[['electric-cowbell','buck-it','nose-ring','tri-moo','milky-way'],     # Synths
['graze','mooseq','hay-wire'],                           # Muster
['ochs','milk-bar'],                                     # Modulation für Ableton Live
['pitch-fork','filter-farm','cow-lapse','mouh-saic','nose-ring','cow-rus'],
['herd-again','deja-moo','rumi-nate'],                   # Raum und Echo                # Klang verbiegen
['pump-house','mouhve-over'],                            # Platz machen
['fat-cow','mad-cow']]                                   # Dreck
KAT=['SYNTHS','SEQUENCERS','MAX FOR LIVE','EFFECTS','DELAYS AND REVERB','DUCKERS','DISTORTION']   # Überschrift je Gruppe
assert len(KAT)==len(GRUPPEN)
# Freier Platz für ein angekündigtes Gerät: Gruppe -> (Name, Art, Text)
BALD={}
G=[next(g for g in G if g['id']==i) for i in dict.fromkeys(i for r in GRUPPEN for i in r)]
# Ein Gerät darf in zwei Gruppen stehen, dann mit eigenem Text: (Gruppe, Gerät) -> (Art, Text)
KARTE={(0,'nose-ring'):('Resonator synth','Strings, tubes and bells, played from your keyboard. Also comes as an effect.'),(3,'nose-ring'):('Resonator','Turns whatever you send in into strings, tubes and bells. Also comes as a synth.')}
