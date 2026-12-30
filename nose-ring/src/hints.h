// Hover hints: after 0.7 s on a control a short line says what you hear. Included at the end of editor.cpp.
// Look as in the design kit: dark display colour, turquoise frame and text, VT323.
static const char* knobHint(int id,bool syn,int mode){ switch(id){
  case pTune: return syn?"TUNE. Moves all notes up or down in semitones. At C2 they sound as played. Shift for fine tuning.":"TUNE. The note it rings at, in semitones. Shift for fine tuning. MIDI notes move it, too.";
  case pStructure: return mode==1?"STRUCTURE. Picks the interval of the strings that ring along.":mode==3?"STRUCTURE. The ratio of the two FM oscillators, from clean to clangy.":mode==4?"STRUCTURE. Picks one of eleven chords.":mode==0?"STRUCTURE. The shape of the body: from wood and string over bell to crooked metal.":"STRUCTURE. From a clean string to a detuned, wiry one.";
  case pBright: return "BRIGHT. Left is dull, right is open and full of overtones.";
  case pDamping: return "DAMPING. How long it rings. Left is short and dry, right is very long.";
  case pPosition: return mode==5?"POSITION. Where the string is struck, which changes the overtones and the room.":"POSITION. Where the body is struck. Thins out some overtones and lifts others.";
  case pAuto: return "AUTO. Plucks by itself in time with the song, from whole notes to 1/32.";
  case pMode: return "MODE. The kind of body: bells, sitar strings, one string, FM, chords, or a string with reverb.";
  case pPoly: return "POLY. How many notes may ring on at the same time, 1 to 4.";
  case pDrunk: return "DRUNK. Every hit sounds a bit different. AUTO stumbles, skips and sometimes lands on another note.";
  case pStoned: return "STONED. Notes sink while they ring, darker and longer. AUTO comes late and forgets hits.";
  case pSpaced: return "SPACED OUT. Echoes in time with the song that swap sides and climb by octaves.";
  case pDrive: return "DRIVE. Distorts the ringing. With SOURCE on INPUT it also hits the body harder.";
  case pMix: return syn?"MIX. How loud the ringing is. Leave it fully right.":"MIX. Left is only your sound, right is only the ringing.";
  case pLevel: return "LEVEL. The output volume, up to +12 dB. Fully left is silent. Presets leave it alone.";
  case pSource: return syn?"SOURCE. Up: a soft burst of noise strikes the body. Down: a clean, short pluck.":"SOURCE. Up: your sound itself makes it ring. Down: each hit in your sound only triggers a clean pluck.";
  case pPluck: return "PLUCK. Strikes it once by hand.";
  case pBypass: return syn?"ON. Turns the sound off and on.":"ON. Off lets your sound pass untouched.";
  case 1000: return "RANDOM. Rolls a new sound and gives it a name. TUNE, MIX, AUTO, DRIVE and the modulation stay.";
  case 1001: return "RANDOM. Rolls new modulation. Clears the old one first.";
  case 1002: return "CLEAR. Takes all modulation out. The sound stands still."; }
  if(id>=pRange&&id<pRange+kMods) return "RANGE. How far this modulator reaches: 100, 200, 300 or 400 %.";
  if(id>=pMod&&id<pCell) return modWhat(id)==mRate?"RATE. How fast this modulator moves, in note values or in Hertz.":"DEPTH. How strongly it moves its target. Left of the middle moves the other way.";
  return ""; }
string Editor::modHint(float x,float y){ x-=layers[LS].x; y-=layers[LS].y; const int w=layers[LS].w; if(pick_>=0) return y<GH?"":pick_%3==1?"Pick what this modulator moves.":pick_%3==2?"Pick how long one round takes. T is a triplet.":"Pick how this modulator moves.";
  if(grid_) return y<GH?(x<GG-4?"BACK. Returns to the curves.":"Click a number to pick the shape of this modulator."):x>=GG?"Drag up or down: how much this modulator moves this target. A click starts at +40 %, a double-click clears it.":"";
  if(y<GH) return x>=w-60?"GRID. All modulators and targets in one table. One modulator can move several targets.":""; const int s=(int)((y-GH)/MRY); if(s>=kMods) return ""; const float q=y-GH-s*MRY; const char* sh="SHAPE. How it moves: waves, random steps, the loudness of the input, or once per hit.";
  if(q>=KY) return x<OBX+OBW+2?"ON. Switches this modulator on or off.":x<MBX+MBW+3?"MAP. Click it, then click the knob it should move. Shift adds more targets.":x<XBX+XBW+2&&anyMod(s)?"Clears this modulator only: DEPTH, all its targets and the range.":x<w-62?"TARGET. The knob this modulator moves.":sh;
  if(x<CX1+6) return "The dim curve is the whole shape, the bright one is what reaches the target. Click to pick another shape."; if(q<20) return "How strongly it moves its target. Click for the table."; if(stepOf(modId(s,mShape),h_->get(modId(s,mShape)))==sDice) return "DICE rolls a new value with every hit."; return q<37?"SYNC follows the song, FREE runs in Hertz.":"TIME. Click for the list of note values."; }
string Editor::hintAt(float x,float y){ if(map_>=0) return ""; if(onBadge(x,y)) return boardHint(x,y); const bool syn=h_->synth(); const Layer& d=layers[1];
  if(x>=d.x&&x<d.x+d.w&&y>=d.y&&y<d.y+d.h){ const float X=x-d.x,Y=y-d.y; if(page_!=Main) return ""; if(const int t=turnAt(X,Y); t>=0) return t?"Redo: brings back what you just took back.":"Undo: takes back the last change you made, a preset or RANDOM too."; if(Y<30){ if(X<48) return "Previous or next preset."; if(X<NX1) return "Opens the preset list. A star means you changed something."; if(X>=SX0&&X<SX1) return "SAVE. Keeps this sound under your own name.";
      if(!syn&&X>=GX0&&X<GX1&&touched_<0&&msg_.empty()) return "AUTO GAIN. Keeps the effect about as loud as your dry sound. The number shows the correction."; if(X>=BX0&&X<BX1) return h_->bull()?"BULL. Click for a plain picture of the overtones. The sound stays the same.":"BULL. Click to bring the bull back. The sound stays the same."; return ""; }
    if(!syn&&Y>=d.h-24&&X>=MX0&&X<MX1) return "MIDI. HIT: notes tune it and strike it. TUNE: notes only tune it, your sound does the striking."; if(h_->bull()&&Bull::onRing(X,Y)) return "His nose ring. Click it to strike once."; return ""; }
  if(x>=880&&x<920&&y>=130&&y<312) return "Output level, left and right. Pink means 0 dB or more.";
  if(fabsf(y-FY)<=17){ if(x>=40&&x<92) return "SIZE. Click for the standard size, 90 %."; if(fabsf(x-SM)<=16) return "Smaller window."; if(fabsf(x-SP)<=16) return "Bigger window."; for(int i=0;i<3;i++) if(x>=LX-16+i*LP&&x<LX+16+i*LP) return i==0?"Metal.":i==1?"Wood.":"Cowhide."; }
  if(x>=824&&x<936&&fabsf(y-FY)<=24) return "MOD. Opens MILK-SHAKE, eight modulators that move the knobs."; const Layer& m=layers[LS]; if(h_->modOpen()&&x>=m.x&&x<m.x+m.w&&y>=m.y&&y<m.y+m.h) return modHint(x,y);
  int k; const int id=hit(x,y,&k); return id<0?"":knobHint(id,syn,stepOf(pMode,h_->get(pMode))); }
void Editor::hideHint(){ hint_.clear(); hintT_=0; layers[LH].hidden=true; }
void Editor::point(float x,float y,bool inside){ overBadge_=inside&&onBadge(x,y); over_=inside?turnAt(x-layers[1].x,y-layers[1].y):-1; if(!inside||drag_>=0){ hideHint(); hintOff_=false; return; } string s=hintAt(x,y); if(s!=hint_){ hideHint(); hintOff_=false; hint_=s; } mx_=x; my_=y; }
void Editor::showHint(const string& s,float x,float y){ Layer& l=layers[LH]; vector<string> row(1); const float Z=36; Layer none; none.w=none.h=0; for(size_t i=0;i<s.size();){ size_t e=s.find(' ',i); if(e==string::npos) e=s.size(); const string w=s.substr(i,e-i), t=row.back().empty()?w:row.back()+" "+w; if(text(none,t.c_str(),0,0,Z,cyan,1,false)>560) row.push_back(w); else row.back()=t; i=e+1; }
  float wd=0; for(auto& r:row) wd=max(wd,text(none,r.c_str(),0,0,Z,cyan,1,false)); l.w=(int)ceilf((wd+32)/2); l.h=(int)(row.size()*34+22)/2; const int H2=H; l.x=(int)min((float)((h_->modOpen()?WO:W)-l.w-6),max(6.f,x-l.w/2.f)); l.y=(int)y+20; if(onBadge(x,y)) l.y=layers[LB].y+layers[LB].h+6; if(l.y+l.h>H2-6) l.y=(int)y-l.h-12;
  l.px.assign((size_t)l.w*l.h*4,0xff1a0608u); const C c{0x7f,0xfb,0xe0}; const int w=l.w*2,h=l.h*2; rect(l,0,0,w,3,c,1); rect(l,0,h-3,w,h,c,1); rect(l,0,0,3,h,c,1); rect(l,w-3,0,w,h,c,1); for(size_t i=0;i<row.size();i++) text(l,row[i].c_str(),16,36+i*34.f,Z,c,1); l.hidden=false; l.dirty=l.moved=true; }
